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

#include "common/algorithm.h"

#include "director/w3d/w3d.h"

namespace Director {

namespace {

struct OutlinePoint {
	Math::Vector2d position;
	bool isSmooth;	// Otherwise it is a corner
};

typedef Common::Array<OutlinePoint> Contour;

float cross(const Math::Vector2d &a, const Math::Vector2d &b, const Math::Vector2d &c) {
	return (b.getX() - a.getX()) * (c.getY() - a.getY()) - (b.getY() - a.getY()) * (c.getX() - a.getX());
}

// Outside of the glyph if the glyph is to the left of the line
Math::Vector2d getNormal(const Math::Vector2d &a, const Math::Vector2d &b) {
	Math::Vector2d normal(b.getY() - a.getY(), a.getX() - b.getX());
	normal.normalize();
	return normal;
}

Math::Vector2d mix(const Math::Vector2d &a, const Math::Vector2d &b, float amount) {
	return a * (1 - amount) + b * amount;
}

// The point of a curve from a to b, for 0 < t < 1
Math::Vector2d getCurvePoint(const Math::Vector2d &a, const Math::Vector2d &b, const Common::Array<Math::Vector2d> &controls, bool isCubic, float t) {
	if (isCubic && controls.size() == 2) {
		const Math::Vector2d middle = mix(controls[0], controls[1], t);
		return mix(mix(mix(a, controls[0], t), middle, t), mix(middle, mix(controls[1], b, t), t), t);
	}

	// Several of them are one curve for Director
	const float position = t * controls.size();
	const uint i = MIN<uint>((uint)position, controls.size() - 1);
	const Math::Vector2d start = i == 0 ? a : mix(controls[i - 1], controls[i], 0.5f);
	const Math::Vector2d end = i + 1 == controls.size() ? b : mix(controls[i], controls[i + 1], 0.5f);
	return mix(mix(start, controls[i], position - i), mix(controls[i], end, position - i), position - i);
}

Contour makeLines(Graphics::GlyphContour source, uint lines) {
	Contour result;
	if (source.empty())
		return result;

	// Start with a point which is on the curve
	uint first = 0;
	while (first < source.size() && source[first].type != Graphics::GlyphPoint::kOnCurve)
		first++;
	if (first == source.size()) {
		source.push_back({ (source[0].x + source.back().x) / 2, (source[0].y + source.back().y) / 2, Graphics::GlyphPoint::kOnCurve });
		first = source.size() - 1;
	}

	const uint count = source.size();
	auto get = [&](uint i) { return Math::Vector2d(source[(first + i) % count].x, source[(first + i) % count].y); };
	auto isOnCurve = [&](uint i) { return source[(first + i) % count].type == Graphics::GlyphPoint::kOnCurve; };

	for (uint i = 0; i < count;) {
		OutlinePoint point;
		point.position = get(i);
		const Math::Vector2d before = getNormal(get(i + count - 1), get(i)), after = getNormal(get(i), get(i + 1));
		point.isSmooth = (!isOnCurve(i + count - 1) || !isOnCurve(i + 1)) && before.dotProduct(after) > 0.9f;
		result.push_back(point);

		Common::Array<Math::Vector2d> controls;
		const bool isCubic = source[(first + i + 1) % count].type == Graphics::GlyphPoint::kCubic;
		for (i++; i < count && !isOnCurve(i); i++)
			controls.push_back(get(i));
		for (uint j = 1; j < lines && !controls.empty(); j++)
			result.push_back({ getCurvePoint(point.position, get(i), controls, isCubic, (float)j / lines), true });
	}

	for (uint i = 0; i < result.size();) {
		if (result[i].position.getDistanceTo(result[(i + 1) % result.size()].position) < 1e-3f)
			result.remove_at(i);
		else
			i++;
	}

	if (result.size() < 3)
		result.clear();

	return result;
}

float getArea(const Contour &contour) {
	float area = 0;
	for (uint i = 1; i + 1 < contour.size(); i++)
		area += cross(contour[0].position, contour[i].position, contour[i + 1].position);
	return area / 2;
}

bool isInside(const Math::Vector2d &point, const Contour &contour) {
	bool result = false;
	for (uint i = 0; i < contour.size(); i++) {
		const Math::Vector2d &a = contour[i].position, &b = contour[(i + 1) % contour.size()].position;
		if ((a.getY() > point.getY()) != (b.getY() > point.getY()) &&
				point.getX() < (b.getX() - a.getX()) * (point.getY() - a.getY()) / (b.getY() - a.getY()) + a.getX())
			result = !result;
	}

	return result;
}

// Divides an area with holes into triangles
class Tessellator {
public:
	Tessellator(const Common::Array<Contour> &contours) : _contours(contours) {
		for (auto &contour : contours) {
			_starts.push_back(_points.size());
			for (auto &point : contour)
				_points.push_back(point.position);
		}
	}

	Common::Array<W3DFace> run() {
		for (uint i = 0; i < _contours.size(); i++) {
			const uint depth = getDepth(i);
			if (depth & 1)
				continue;

			Common::Array<uint> holes;
			for (uint j = 0; j < _contours.size(); j++)
				if (getDepth(j) == depth + 1 && isInside(_contours[j][0].position, _contours[i]))
					holes.push_back(j);

			// From the right, so that the next one is always visible
			Common::sort(holes.begin(), holes.end(), [this](uint a, uint b) {
				return _points[getRightmost(a)].getX() > _points[getRightmost(b)].getX();
			});

			Common::Array<uint> polygon;
			for (uint j = 0; j < _contours[i].size(); j++)
				polygon.push_back(_starts[i] + j);
			for (uint hole : holes)
				addHole(polygon, hole);
			clip(polygon);
		}

		return _faces;
	}

	// In how many others it is, holes have odd numbers
	uint getDepth(uint contour) const {
		uint depth = 0;
		for (uint i = 0; i < _contours.size(); i++)
			if (i != contour && isInside(_contours[contour][0].position, _contours[i]))
				depth++;
		return depth;
	}

private:
	uint getRightmost(uint contour) const {
		uint result = _starts[contour];
		for (uint i = 0; i < _contours[contour].size(); i++)
			if (_points[_starts[contour] + i].getX() > _points[result].getX())
				result = _starts[contour] + i;
		return result;
	}

	bool isVisible(const Math::Vector2d &a, const Math::Vector2d &b) const {
		for (uint i = 0; i < _contours.size(); i++) {
			const uint size = _contours[i].size();
			for (uint j = 0; j < size; j++) {
				const Math::Vector2d &c = _points[_starts[i] + j], &d = _points[_starts[i] + (j + 1) % size];
				if (cross(a, b, c) * cross(a, b, d) < 0 && cross(c, d, a) * cross(c, d, b) < 0)
					return false;
			}
		}

		return true;
	}

	// Whether the way to the target starts inside of the polygon
	bool isInCorner(const Common::Array<uint> &polygon, uint i, const Math::Vector2d &target) const {
		const Math::Vector2d &before = _points[polygon[(i + polygon.size() - 1) % polygon.size()]], &corner = _points[polygon[i]];
		const Math::Vector2d &after = _points[polygon[(i + 1) % polygon.size()]];
		if (cross(before, corner, after) >= 0)
			return cross(before, corner, target) >= 0 && cross(corner, after, target) >= 0;
		return cross(before, corner, target) >= 0 || cross(corner, after, target) >= 0;
	}

	// Connects a hole with the nearest visible corner
	void addHole(Common::Array<uint> &polygon, uint hole) {
		const uint rightmost = getRightmost(hole), size = _contours[hole].size();
		int best = -1;
		float bestDistance = 0;
		for (uint i = 0; i < polygon.size(); i++) {
			const float distance = _points[polygon[i]].getDistanceTo(_points[rightmost]);
			if ((best < 0 || distance < bestDistance) && isInCorner(polygon, i, _points[rightmost]) && isVisible(_points[polygon[i]], _points[rightmost])) {
				best = i;
				bestDistance = distance;
			}
		}

		if (best < 0)
			return;

		Common::Array<uint> added;
		for (uint i = 0; i <= size; i++)
			added.push_back(_starts[hole] + (rightmost - _starts[hole] + i) % size);
		added.push_back(polygon[best]);
		polygon.insert_at(best + 1, added);
	}

	bool isEar(const Common::Array<uint> &polygon, uint i) const {
		const uint size = polygon.size();
		const Math::Vector2d &a = _points[polygon[(i + size - 1) % size]], &b = _points[polygon[i]], &c = _points[polygon[(i + 1) % size]];
		if (cross(a, b, c) <= 0)
			return false;

		for (uint index : polygon) {
			const Math::Vector2d &p = _points[index];
			if (p != a && p != b && p != c && cross(a, b, p) >= 0 && cross(b, c, p) >= 0 && cross(c, a, p) >= 0)
				return false;
		}

		return true;
	}

	void clip(Common::Array<uint> &polygon) {
		uint i = 0, tries = 0;
		while (polygon.size() >= 3) {
			const uint size = polygon.size();
			i %= size;
			const uint32 a = polygon[(i + size - 1) % size], b = polygon[i], c = polygon[(i + 1) % size];
			const bool isFlat = fabsf(cross(_points[a], _points[b], _points[c])) < 1e-4f;

			// Damaged outlines may have no ear
			if (isFlat || isEar(polygon, i) || tries > size) {
				if (!isFlat && cross(_points[a], _points[b], _points[c]) > 0)
					_faces.push_back(W3DFace{ { a, b, c } });
				polygon.remove_at(i);
				tries = 0;
			} else {
				i++;
				tries++;
			}
		}
	}

	const Common::Array<Contour> &_contours;
	Common::Array<uint> _starts;	// Of the contours, in _points
	Common::Array<Math::Vector2d> _points;
	Common::Array<W3DFace> _faces;
};

struct GlyphBuilder {
	W3DMesh mesh;
	Math::Vector2d position, low, high;	// The bounds of the outline

	uint32 add(const Math::Vector2d &point, float z, const Math::Vector3d &normal) {
		mesh.positions.push_back(Math::Vector3d(position.getX() + point.getX(), position.getY() + point.getY(), z));
		mesh.normals.push_back(normal);
		Math::Vector2d coords;
		for (int i = 0; i < 2; i++) {
			const float size = high.getValue(i) - low.getValue(i);
			coords.setValue(i, CLIP(size > 0 ? (point.getValue(i) - low.getValue(i)) / size : 0, 0.0f, 1.0f) * 0.998f + 0.001f);
		}

		mesh.texCoords[0].push_back(coords);
		return mesh.positions.size() - 1;
	}

	void addFace(const Common::Array<Contour> &contours, const Common::Array<W3DFace> &faces, float z, bool isBack) {
		const uint32 first = mesh.positions.size();
		for (auto &contour : contours)
			for (auto &point : contour)
				add(point.position, z, Math::Vector3d(0, 0, isBack ? -1 : 1));

		for (W3DFace face : faces) {
			if (isBack)
				SWAP(face.vertices[1], face.vertices[2]);
			for (auto &vertex : face.vertices)
				vertex += first;
			mesh.faces.push_back(face);
		}
	}

	// The line around the glyph from one depth to another, moved outside. The
	// normals point outside, or as much to the front as given.
	void addWall(const Contour &contour, float frontZ, float frontOffset, float frontNormal, float backZ, float backOffset, float backNormal) {
		const uint count = contour.size();
		auto getEdge = [&](uint i) { return getNormal(contour[i % count].position, contour[(i + 1) % count].position); };
		auto addPoint = [&](uint i, const Math::Vector2d &edge) {
			const Math::Vector2d before = getEdge(i + count - 1), after = getEdge(i);
			const OutlinePoint &point = contour[i % count];
			const Math::Vector2d both = before + after;

			// The lines keep their distance, but there is no end to sharp corners
			const Math::Vector2d offset = both / MAX(1 + before.dotProduct(after), 0.1f);
			Math::Vector2d normal = edge;
			if (point.isSmooth && both.getMagnitude() > 0)
				normal = both / both.getMagnitude();

			auto tilt = [&](float amount) {
				const float side = sqrtf(1 - amount * amount);
				return Math::Vector3d(normal.getX() * side, normal.getY() * side, amount);
			};

			add(point.position + offset * frontOffset, frontZ, tilt(frontNormal));
			add(point.position + offset * backOffset, backZ, tilt(backNormal));
		};

		for (uint i = 0; i < count; i++) {
			const uint32 first = mesh.positions.size();
			addPoint(i, getEdge(i));
			addPoint(i + 1, getEdge(i));
			mesh.faces.push_back(W3DFace{ { first, first + 1, first + 2 } });
			mesh.faces.push_back(W3DFace{ { first + 2, first + 1, first + 3 } });
		}
	}
};

} // End of anonymous namespace

void W3DModelResource::buildGlyphs() {
	for (auto &glyph : glyphs) {
		Common::Array<Contour> contours;
		for (auto &it : glyph.outline) {
			const Contour contour = makeLines(it, (uint)smoothness);
			if (!contour.empty())
				contours.push_back(contour);
		}

		if (contours.empty())
			continue;	// A space

		// The glyph has to be to the left of all lines
		Tessellator tessellator(contours);
		Common::Array<bool> isWrong;
		for (uint i = 0; i < contours.size(); i++)
			isWrong.push_back((getArea(contours[i]) < 0) != ((tessellator.getDepth(i) & 1) != 0));
		for (uint i = 0; i < contours.size(); i++)
			if (isWrong[i])
				Common::reverse(contours[i].begin(), contours[i].end());

		GlyphBuilder builder;
		builder.mesh.texCoords.resize(1);
		builder.position = glyph.position;
		builder.low = builder.high = contours[0][0].position;

		for (auto &contour : contours) {
			for (auto &point : contour) {
				for (int i = 0; i < 2; i++) {
					builder.low.setValue(i, MIN(builder.low.getValue(i), point.position.getValue(i)));
					builder.high.setValue(i, MAX(builder.high.getValue(i), point.position.getValue(i)));
				}
			}
		}

		const float end = tunnelDepth == 0 ? -0.0001f : -tunnelDepth;
		const bool hasFront = (faces & kW3DExtruderFront) != 0, hasBack = (faces & kW3DExtruderBack) != 0;
		if (hasFront || hasBack) {
			// One of them alone can be seen from both sides
			const Common::Array<W3DFace> triangles = Tessellator(contours).run();
			builder.addFace(contours, triangles, hasFront ? 0 : end, false);
			builder.addFace(contours, triangles, hasBack ? end : 0, true);
		}

		if (faces & kW3DExtruderTunnel) {
			const float depth = bevelType == kW3DBevelNone ? 0 : bevelDepth, diagonal = sqrtf(0.5f), inner = bevelType == kW3DBevelRound ? 0 : diagonal;
			if (depth > 0)
				for (auto &contour : contours)
					builder.addWall(contour, end + depth, depth, -inner, end, 0, -diagonal);
			for (auto &contour : contours)
				builder.addWall(contour, -depth, depth, 0, end + depth, depth, 0);
			if (depth > 0)
				for (auto &contour : contours)
					builder.addWall(contour, 0, 0, diagonal, -depth, depth, inner);
		}

		meshes.push_back(builder.mesh);
	}
}

} // End of namespace Director
