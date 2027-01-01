/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "common/hashmap.h"

#include "director/w3d/w3d.h"

namespace Director {

namespace {

struct PointHash {
	uint operator()(const Math::Vector3d &p) const {
		uint hash = 0;
		for (int i = 0; i < 3; i++) {
			const float value = p.getValue(i) + 0.0f;	// Without the sign of zero
			uint32 bits;
			memcpy(&bits, &value, 4);
			hash = hash * 0x01000193 ^ bits ^ (bits >> 15);
		}

		return hash;
	}
};

struct Pair {
	uint32 low, high;
	Pair(uint32 a, uint32 b) : low(MIN(a, b)), high(MAX(a, b)) {}
	Pair() : low(0), high(0) {}
	bool operator==(const Pair &other) const { return low == other.low && high == other.high; }
};

struct PairHash {
	uint operator()(const Pair &pair) const { return pair.low * 0x9E3779B1 ^ pair.high; }
};

// Gives the vertices at the same place the same number
class Welder {
public:
	uint32 add(const Math::Vector3d &point) {
		auto it = _numbers.find(point);
		if (it != _numbers.end())
			return it->_value;
		const uint32 number = _points.size();
		_numbers[point] = number;
		_points.push_back(point);
		return number;
	}
	const Common::Array<Math::Vector3d> &getPoints() const { return _points; }

private:
	Common::HashMap<Math::Vector3d, uint32, PointHash> _numbers;
	Common::Array<Math::Vector3d> _points;
};

// An edge of a face, from the vertex with this number to the next one
struct Side {
	int face = -1;
	uint edge = 0;
	Side() {}
	Side(int f, uint e) : face(f), edge(e % 3) {}
	bool exists() const { return face >= 0; }
};

// The meshes of a model while they get more faces with the butterfly scheme
class Subdivider {
public:
	Subdivider(Common::Array<W3DMesh> &meshes, float tension) : _meshes(meshes), _weight(0.2f * (1 - tension)) {}
	void run();

private:
	struct Face {
		uint mesh;
		uint32 vertices[3];
		uint32 points[3];
	};
	struct Edge {
		Side sides[2];
	};

	uint32 getPoint(const Side &side, uint corner) const { return _faces[side.face].points[(side.edge + corner) % 3]; }
	uint32 getVertex(const Side &side, uint corner) const { return _faces[side.face].vertices[(side.edge + corner) % 3]; }
	const Math::Vector3d &getNormal(const Side &side, uint corner) const { return _meshes[_faces[side.face].mesh].normals[getVertex(side, corner)]; }

	// The same edge in the face next to it
	Side cross(const Side &side, bool isNormal) const;
	// The edge of the face next to this one which starts or ends with the point, but is not shared
	Side turn(const Side &side, uint32 point, bool isNormal) const;
	Math::Vector3d getValue(const Side &side, uint corner, bool isNormal) const {
		return isNormal ? getNormal(side, corner) : _points[getPoint(side, corner)];
	}
	Math::Vector3d getMiddle(const Side &side, bool isNormal) const;

	Common::Array<W3DMesh> &_meshes;
	const float _weight;
	Common::Array<Face> _faces;
	Common::Array<Math::Vector3d> _points;
	Common::HashMap<Pair, Edge, PairHash> _edges;
};

Side Subdivider::cross(const Side &side, bool isNormal) const {
	const uint32 start = getPoint(side, 0);
	const Edge &edge = _edges.find(Pair(start, getPoint(side, 1)))->_value;
	const Side &other = edge.sides[edge.sides[0].face == side.face ? 1 : 0];
	if (!isNormal || !other.exists())
		return other;

	// Not over hard edges
	const uint first = getPoint(other, 0) == start ? 0 : 1;
	for (uint i = 0; i < 2; i++)
		if ((getNormal(side, i) - getNormal(other, i ^ first)).getSquareMagnitude() > 1e-6f)
			return Side();

	return other;
}

Side Subdivider::turn(const Side &side, uint32 point, bool isNormal) const {
	const Side other = cross(side, isNormal);
	return other.exists() ? Side(other.face, other.edge + (getPoint(other, 0) == point ? 2 : 1)) : other;
}

Math::Vector3d Subdivider::getMiddle(const Side &side, bool isNormal) const {
	const Math::Vector3d ends = getValue(side, 0, isNormal) + getValue(side, 1, isNormal);
	const uint32 start = getPoint(side, 0), end = getPoint(side, 1);
	const Side other = cross(side, isNormal);
	// The faces around the one or two with this edge
	const Side left = turn(Side(side.face, side.edge + 2), start, isNormal), right = turn(Side(side.face, side.edge + 1), end, isNormal);

	if (!other.exists()) {
		if (!left.exists() || !right.exists())
			return ends * 0.5f;

		const Side farLeft = cross(left, isNormal), farRight = cross(right, isNormal);
		if (!farLeft.exists() || !farRight.exists())
			return ends * 0.5f;

		return ends * 0.5625f - (getValue(farLeft, 2, isNormal) + getValue(farRight, 2, isNormal)) * 0.0625f;
	}

	const Side otherLeft = cross(Side(other.face, other.edge + 1), isNormal), otherRight = cross(Side(other.face, other.edge + 2), isNormal);
	if (!left.exists() || !right.exists() || !otherLeft.exists() || !otherRight.exists())
		return ends * 0.5f;

	const Side nearLeft = cross(Side(side.face, side.edge + 2), isNormal), nearRight = cross(Side(side.face, side.edge + 1), isNormal);

	return ends * 0.5f + (getValue(side, 2, isNormal) + getValue(other, 2, isNormal)) * (2 * _weight)
		- (getValue(nearLeft, 2, isNormal) + getValue(nearRight, 2, isNormal)
		+ getValue(otherLeft, 2, isNormal) + getValue(otherRight, 2, isNormal)) * _weight;
}

void Subdivider::run() {
	Welder welder;
	_faces.clear();
	_edges.clear();

	for (uint i = 0; i < _meshes.size(); i++) {
		for (auto &it : _meshes[i].faces) {
			Face face;
			face.mesh = i;
			for (int j = 0; j < 3; j++) {
				face.vertices[j] = it.vertices[j];
				face.points[j] = welder.add(_meshes[i].positions[it.vertices[j]]);
			}

			_faces.push_back(face);
		}
	}

	_points = welder.getPoints();

	for (uint i = 0; i < _faces.size(); i++) {
		for (uint j = 0; j < 3; j++) {
			Edge &edge = _edges[Pair(_faces[i].points[j], _faces[i].points[(j + 1) % 3])];
			if (!edge.sides[0].exists())
				edge.sides[0] = Side(i, j);
			else if (!edge.sides[1].exists() && edge.sides[0].face != (int)i)
				edge.sides[1] = Side(i, j);
		}
	}

	// Edges with the same ends have the same middle, for the meshes to stay closed
	Common::HashMap<Pair, Math::Vector3d, PairHash> middles;
	Common::Array<Common::HashMap<Pair, uint32, PairHash> > newVertices(_meshes.size());
	Common::Array<W3DMesh> results(_meshes);
	for (auto &it : results)
		it.faces.clear();

	for (uint i = 0; i < _faces.size(); i++) {
		const Face &face = _faces[i];
		W3DMesh &mesh = results[face.mesh];
		uint32 added[3];
		for (uint j = 0; j < 3; j++) {
			const Side side(i, j);
			const uint32 a = getVertex(side, 0), b = getVertex(side, 1);
			const Pair ends(a, b), points(getPoint(side, 0), getPoint(side, 1));
			auto known = newVertices[face.mesh].find(ends);
			if (known != newVertices[face.mesh].end()) {
				added[j] = known->_value;
				continue;
			}

			if (!middles.contains(points))
				middles[points] = getMiddle(side, false);
			added[j] = newVertices[face.mesh][ends] = mesh.positions.size();
			mesh.positions.push_back(middles[points]);
			mesh.normals.push_back(getMiddle(side, true));

			for (auto &layer : mesh.texCoords)
				layer.push_back((layer[a] + layer[b]) * 0.5f);
			if (!mesh.colors.empty())
				mesh.colors.push_back((mesh.colors[a] + mesh.colors[b]) * 0.5f);
		}

		const uint32 *old = face.vertices;
		mesh.faces.push_back(W3DFace{ { old[0], added[0], added[2] } });
		mesh.faces.push_back(W3DFace{ { added[0], old[1], added[1] } });
		mesh.faces.push_back(W3DFace{ { added[2], added[1], old[2] } });
		mesh.faces.push_back(W3DFace{ { added[0], added[1], added[2] } });
	}

	_meshes = results;
}

template<typename T>
bool isSame(const Common::Array<T> &a, const Common::Array<T> &b) {
	return a.size() == b.size() && (a.empty() || !memcmp(a.data(), b.data(), a.size() * sizeof(T)));
}

} // End of anonymous namespace

uint W3DSubdivision::getLevels(uint faces) const {
	if (!attached || !enabled || faces > 5000)	// Director leaves larger models alone
		return 0;

	// shortcut: Director allows up to 600000 faces, TinyGL needs too much memory for them
	uint levels = 0;
	while (levels < 5 && (depth < 0 || levels < (uint)depth) && faces * 4 < 100000) {
		faces *= 4;
		levels++;
	}

	return levels;
}

const Common::Array<W3DMesh> &W3DSubdivision::subdivide(const Common::Array<const W3DMesh *> &meshes) {
	uint faces = 0;
	for (auto &it : meshes)
		faces += it->faces.size();
	const uint levels = getLevels(faces);

	bool isKnown = levels == _levels && tension == _tension && meshes.size() == _source.size();
	for (uint i = 0; isKnown && i < meshes.size(); i++) {
		const W3DMesh &a = *meshes[i], &b = _source[i];
		isKnown = isSame(a.positions, b.positions) && isSame(a.normals, b.normals) && isSame(a.colors, b.colors) &&
			isSame(a.faces, b.faces) && a.texCoords.size() == b.texCoords.size();
		for (uint j = 0; isKnown && j < a.texCoords.size(); j++)
			isKnown = isSame(a.texCoords[j], b.texCoords[j]);
	}

	if (isKnown)
		return _result;

	_source.clear();

	for (auto &it : meshes) {
		W3DMesh mesh;
		mesh.positions = it->positions;
		mesh.normals = it->normals;
		mesh.texCoords = it->texCoords;
		mesh.colors = it->colors;
		mesh.faces = it->faces;
		_source.push_back(mesh);
	}

	_levels = levels;
	_tension = tension;
	_result = _source;

	for (auto &it : _source)
		if (it.normals.size() != it.positions.size())	// Not drawn either
			return _result;

	Subdivider subdivider(_result, CLIP<float>(tension / 100, 0, 1));
	for (uint i = 0; i < levels; i++)
		subdivider.run();

	return _result;
}

void W3DInker::findLines(const W3DMesh &mesh, const Math::Vector3d &eye, bool isDirection, Common::Array<uint32> &lines) const {
	struct Edge {
		uint32 vertices[2]{};
		int faces[2] = { -1, -1 };
	};

	Welder welder;
	Common::Array<uint32> points;
	for (auto &it : mesh.positions)
		points.push_back(welder.add(it));

	Common::HashMap<Pair, uint, PairHash> known;
	Common::Array<Edge> edges;
	Common::Array<Math::Vector3d> normals;
	for (uint i = 0; i < mesh.faces.size(); i++) {
		const uint32 *v = mesh.faces[i].vertices;
		Math::Vector3d normal = Math::Vector3d::crossProduct(mesh.positions[v[1]] - mesh.positions[v[0]], mesh.positions[v[2]] - mesh.positions[v[0]]);
		if (normal.getSquareMagnitude() > 0)
			normal.normalize();
		normals.push_back(normal);

		for (int j = 0; j < 3; j++) {
			const uint32 a = v[j], b = v[(j + 1) % 3];
			const Pair ends(points[a], points[b]);
			if (!known.contains(ends)) {
				known[ends] = edges.size();
				Edge edge;
				edge.vertices[0] = a;
				edge.vertices[1] = b;
				edge.faces[0] = i;
				edges.push_back(edge);
			} else if (edges[known[ends]].faces[1] < 0) {
				edges[known[ends]].faces[1] = i;
			}
		}
	}

	for (auto &edge : edges) {
		bool isDrawn;
		if (edge.faces[1] < 0) {
			isDrawn = boundary;
		} else {
			const Math::Vector3d &a = normals[edge.faces[0]], &b = normals[edge.faces[1]];
			if (Math::Vector3d::dotProduct(a, b) <= creaseAngle) {
				isDrawn = creases;
			} else {
				const Math::Vector3d look = isDirection ? eye : mesh.positions[edge.vertices[0]] - eye;
				isDrawn = silhouettes && Math::Vector3d::dotProduct(look, a) * Math::Vector3d::dotProduct(look, b) <= 0;
			}
		}

		if (isDrawn) {
			lines.push_back(edge.vertices[0]);
			lines.push_back(edge.vertices[1]);
		}
	}
}

} // End of namespace Director
