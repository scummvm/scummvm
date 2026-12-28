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

#include "director/w3d/w3dphysics.h"

namespace Director {

typedef Math::Vector3d Vec;

static const int kIterations = 20;
// The part of a wrong distance which is corrected in each step
static const float kSeparation = 0.2f;
// Faces are preferred to edges, otherwise a body at rest would change between them
static const float kFacePreference = 0.95f;
// Neighbors with about the same direction form one surface, their common edge is not hit
static const float kFlatEdge = 0.9f;
// The slowest impact which bounces
static const float kBounceSpeed = 2;

static float dot(const Vec &a, const Vec &b) {
	return Vec::dotProduct(a, b);
}

static Vec cross(const Vec &a, const Vec &b) {
	return Vec::crossProduct(a, b);
}

static Vec normalized(Vec v) {
	const float length = v.length();
	return length > 0 ? v * (1 / length) : Vec();
}

static Vec rotated(const Math::Quaternion &rotation, Vec v) {
	rotation.transform(v);
	return v;
}

static Vec product(const Math::Matrix3 &m, const Vec &v) {
	return Vec(m(0, 0) * v.x() + m(0, 1) * v.y() + m(0, 2) * v.z(),
			m(1, 0) * v.x() + m(1, 1) * v.y() + m(1, 2) * v.z(),
			m(2, 0) * v.x() + m(2, 1) * v.y() + m(2, 2) * v.z());
}

// Of a symmetric matrix. The result is 0 if there is none.
static Math::Matrix3 inverted(const Math::Matrix3 &m) {
	const Vec rows[3] = { Vec(m(0, 0), m(0, 1), m(0, 2)), Vec(m(1, 0), m(1, 1), m(1, 2)), Vec(m(2, 0), m(2, 1), m(2, 2)) };
	const float determinant = dot(rows[0], cross(rows[1], rows[2]));
	Math::Matrix3 result;
	for (int i = 0; i < 3; i++) {
		const Vec row = cross(rows[(i + 1) % 3], rows[(i + 2) % 3]);
		for (int j = 0; j < 3; j++)
			result(i, j) = determinant > 0 ? row.getValue(j) / determinant : 0;
	}
	return result;
}

static void extend(PhysicsBody::Bounds &bounds, const Vec &point, bool isFirst) {
	for (int i = 0; i < 3; i++) {
		bounds.low.setValue(i, isFirst ? point.getValue(i) : MIN(bounds.low.getValue(i), point.getValue(i)));
		bounds.high.setValue(i, isFirst ? point.getValue(i) : MAX(bounds.high.getValue(i), point.getValue(i)));
	}
}

static bool overlaps(const PhysicsBody::Bounds &a, const PhysicsBody::Bounds &b, float margin) {
	for (int i = 0; i < 3; i++)
		if (a.low.getValue(i) > b.high.getValue(i) + margin || b.low.getValue(i) > a.high.getValue(i) + margin)
			return false;
	return true;
}

// Shapes

PhysicsShape::PhysicsShape(Type t, const Common::Array<Vec> &triangles) : type(t) {
	PhysicsBody::Bounds bounds;
	for (uint i = 0; i < triangles.size(); i++)
		extend(bounds, triangles[i], i == 0);
	center = (bounds.low + bounds.high) * 0.5f;

	switch (type) {
	case kSphere: {
		// The middle between the two points which are farthest along an axis can be better than
		// the one of the bounds, as the meshes of spheres are not the same on all sides
		Common::Array<Vec> centers;
		centers.push_back(center);
		for (int i = 0; i < 3 && !triangles.empty(); i++) {
			uint low = 0, high = 0;
			for (uint j = 1; j < triangles.size(); j++) {
				if (triangles[j].getValue(i) < triangles[low].getValue(i))
					low = j;
				if (triangles[j].getValue(i) > triangles[high].getValue(i))
					high = j;
			}
			centers.push_back((triangles[low] + triangles[high]) * 0.5f);
		}
		for (uint i = 0; i < centers.size(); i++) {
			float reach = 0;
			for (auto &it : triangles)
				reach = MAX(reach, (it - centers[i]).length());
			if (i == 0 || reach < radius) {
				radius = reach;
				center = centers[i];
			}
		}
		break;
	}
	case kConcave:
		setMesh(triangles);
		break;
	case kConvex:
		if (setHull(triangles)) {
			addEdges();
			break;
		}
		// It is flat, use its box
		// fall through
	case kBox:
		setBox(bounds.low, bounds.high);
		addEdges();
		break;
	default:
		break;
	}
}

void PhysicsShape::setBox(const Vec &low, const Vec &high) {
	static const byte sides[6][4] = { { 0, 4, 6, 2 }, { 1, 3, 7, 5 }, { 0, 1, 5, 4 }, { 2, 6, 7, 3 }, { 0, 2, 3, 1 }, { 4, 5, 7, 6 } };

	size = high - low;
	const float thinnest = MAX(size.length() * 0.001f, 0.0001f);
	Vec half;
	for (int i = 0; i < 3; i++)
		half.setValue(i, MAX(size.getValue(i), thinnest) * 0.5f);

	vertices.clear();
	for (int i = 0; i < 8; i++)
		vertices.push_back(center + Vec(i & 1 ? half.x() : -half.x(), i & 2 ? half.y() : -half.y(), i & 4 ? half.z() : -half.z()));
	faces.resize(6);
	for (int i = 0; i < 6; i++) {
		faces[i].normal = Vec();
		faces[i].normal.setValue(i / 2, i & 1 ? 1 : -1);
		faces[i].vertices.clear();
		for (byte vertex : sides[i])
			faces[i].vertices.push_back(vertex);
	}
}

namespace {

struct HullTriangle {
	uint vertices[3];
	Vec normal;
	float distance;
	bool isVisible = false;

	HullTriangle() {}
	HullTriangle(const Common::Array<Vec> &points, uint a, uint b, uint c) {
		vertices[0] = a;
		vertices[1] = b;
		vertices[2] = c;
		normal = normalized(cross(points[b] - points[a], points[c] - points[a]));
		distance = dot(normal, points[a]);
	}
};

struct CompareAngle {
	const Common::Array<Vec> &points;
	Vec center, x, y;

	bool operator()(uint a, uint b) const { return getAngle(a) < getAngle(b); }
	float getAngle(uint i) const { return atan2f(dot(points[i] - center, y), dot(points[i] - center, x)); }
};

} // End of anonymous namespace

// The smallest convex shape around the points. Returns false if they are in a plane.
bool PhysicsShape::setHull(const Common::Array<Vec> &all) {
	float extent = 0;
	for (auto &it : all)
		extent = MAX(extent, (it - center).length());
	const float epsilon = extent * 0.0005f;

	// shortcut: takes the square of the number of vertices, sort them if a movie
	// makes convex bodies of very fine meshes
	Common::Array<Vec> points;
	for (auto &it : all) {
		bool isKnown = false;
		for (uint i = 0; i < points.size() && !isKnown; i++)
			isKnown = (points[i] - it).length() <= epsilon;
		if (!isKnown)
			points.push_back(it);
	}
	if (points.size() < 4)
		return false;

	// Starts with four points which are far apart
	uint first[4] = {};
	for (int step = 1; step < 4; step++) {
		const Vec origin = points[first[0]];
		const Vec line = normalized(points[first[1]] - origin);
		const Vec normal = normalized(cross(line, points[first[2]] - origin));
		float best = epsilon;
		for (uint i = 0; i < points.size(); i++) {
			const Vec offset = points[i] - origin;
			const float distance = step == 1 ? offset.length() : (step == 2 ? cross(line, offset).length() : fabsf(dot(normal, offset)));
			if (distance > best) {
				best = distance;
				first[step] = i;
			}
		}
		if (first[step] == 0 && best == epsilon)
			return false;
	}

	Common::Array<HullTriangle> hull;
	const Vec inside = (points[first[0]] + points[first[1]] + points[first[2]] + points[first[3]]) * 0.25f;
	for (int i = 0; i < 4; i++) {
		const uint a = first[i], b = first[(i + 1) % 4], c = first[(i + 2) % 4];
		HullTriangle triangle(points, a, b, c);
		hull.push_back(dot(triangle.normal, inside) > triangle.distance ? HullTriangle(points, a, c, b) : triangle);
	}

	for (uint i = 0; i < points.size(); i++) {
		bool isOutside = false;
		for (auto &it : hull) {
			it.isVisible = dot(it.normal, points[i]) > it.distance + epsilon;
			isOutside |= it.isVisible;
		}
		if (!isOutside)
			continue;

		// The edges between what is visible from the point and the rest are connected to it
		Common::Array<HullTriangle> next;
		for (auto &it : hull) {
			if (!it.isVisible) {
				next.push_back(it);
				continue;
			}
			for (int j = 0; j < 3; j++) {
				const uint a = it.vertices[j], b = it.vertices[(j + 1) % 3];
				bool isBorder = true;
				for (auto &other : hull)
					if (other.isVisible)
						for (int k = 0; k < 3; k++)
							if (other.vertices[k] == b && other.vertices[(k + 1) % 3] == a)
								isBorder = false;
				if (isBorder)
					next.push_back(HullTriangle(points, a, b, i));
			}
		}
		hull = next;
	}

	// Triangles in the same plane are one face
	Common::Array<int> indexes(points.size(), -1);
	for (auto &triangle : hull) {
		bool isKnown = triangle.normal.length() < 0.5f;
		for (auto &face : faces)
			isKnown |= dot(face.normal, triangle.normal) > 0.9999f && fabsf(dot(face.normal, points[triangle.vertices[0]]) - dot(face.normal, vertices[face.vertices[0]])) <= epsilon * 2;
		if (isKnown)
			continue;

		Common::Array<uint> corners;
		for (auto &it : hull)
			for (uint vertex : it.vertices)
				if (fabsf(dot(triangle.normal, points[vertex]) - triangle.distance) <= epsilon * 2 && Common::find(corners.begin(), corners.end(), vertex) == corners.end())
					corners.push_back(vertex);
		CompareAngle compare = { points, Vec(), normalized(points[triangle.vertices[1]] - points[triangle.vertices[0]]), Vec() };
		compare.y = cross(triangle.normal, compare.x);
		for (uint vertex : corners)
			compare.center += points[vertex] * (1.0f / corners.size());
		Common::sort(corners.begin(), corners.end(), compare);

		Face face;
		face.normal = triangle.normal;
		for (uint vertex : corners) {
			if (indexes[vertex] < 0) {
				indexes[vertex] = vertices.size();
				vertices.push_back(points[vertex]);
			}
			face.vertices.push_back(indexes[vertex]);
		}
		faces.push_back(face);
	}
	return true;
}

void PhysicsShape::addEdges() {
	Common::Array<Vec> directions;
	for (auto &face : faces) {
		for (uint i = 0; i < face.vertices.size(); i++) {
			Edge edge;
			edge.vertices[0] = face.vertices[i];
			edge.vertices[1] = face.vertices[(i + 1) % face.vertices.size()];
			if (edge.vertices[0] > edge.vertices[1])
				continue;	// The neighbor has it in this direction
			const Vec direction = normalized(vertices[edge.vertices[1]] - vertices[edge.vertices[0]]);
			for (edge.direction = 0; edge.direction < directions.size(); edge.direction++)
				if (fabsf(dot(directions[edge.direction], direction)) > 0.9999f)
					break;
			if (edge.direction == directions.size())
				directions.push_back(direction);
			edges.push_back(edge);
		}
	}
	directionCount = directions.size();
}

namespace {

struct MeshEdge {
	uint low, high, face, opposite;

	bool operator<(const MeshEdge &other) const { return low != other.low ? low < other.low : high < other.high; }
};

struct ComparePoint {
	const Common::Array<Vec> &points;

	bool operator()(uint a, uint b) const {
		for (int i = 0; i < 3; i++)
			if (points[a].getValue(i) != points[b].getValue(i))
				return points[a].getValue(i) < points[b].getValue(i);
		return false;
	}
};

} // End of anonymous namespace

void PhysicsShape::setMesh(const Common::Array<Vec> &triangles) {
	// Points at the same place are one
	Common::Array<uint> order(triangles.size()), indexes(triangles.size());
	for (uint i = 0; i < order.size(); i++)
		order[i] = i;
	ComparePoint compare = { triangles };
	Common::sort(order.begin(), order.end(), compare);
	for (uint i = 0; i < order.size(); i++) {
		if (i == 0 || compare(order[i - 1], order[i]))
			vertices.push_back(triangles[order[i]]);
		indexes[order[i]] = vertices.size() - 1;
	}

	Common::Array<MeshEdge> meshEdges;
	for (uint i = 0; i + 2 < triangles.size(); i += 3) {
		Face face;
		face.normal = normalized(cross(triangles[i + 1] - triangles[i], triangles[i + 2] - triangles[i]));
		if (face.normal.length() < 0.5f)
			continue;
		for (int j = 0; j < 3; j++) {
			const uint a = indexes[i + j], b = indexes[i + (j + 1) % 3];
			meshEdges.push_back({ MIN(a, b), MAX(a, b), faces.size(), indexes[i + (j + 2) % 3] });
			face.vertices.push_back(a);
		}
		faces.push_back(face);
	}

	hasEdges = Common::Array<bool>(faces.size(), false);
	Common::sort(meshEdges.begin(), meshEdges.end());
	for (uint i = 0; i < meshEdges.size();) {
		uint end = i + 1;
		while (end < meshEdges.size() && !(meshEdges[i] < meshEdges[end]))
			end++;
		bool isHit = end - i != 2;
		if (!isHit) {
			const MeshEdge &a = meshEdges[i], &b = meshEdges[i + 1];
			const Vec &normal = faces[a.face].normal;
			isHit = dot(normal, faces[b.face].normal) < kFlatEdge && dot(normal, vertices[b.opposite] - vertices[a.low]) < 0;
		}
		for (; i < end; i++)
			hasEdges[meshEdges[i].face] = hasEdges[meshEdges[i].face] || isHit;
	}
}

void PhysicsShape::getMassProperties(Vec &centerOfMass, Math::Matrix3 &inertia) const {
	inertia = Math::Matrix3();
	centerOfMass = center;
	if (type == kConcave)
		return;	// It does not move
	if (type == kSphere) {
		for (int i = 0; i < 3; i++)
			inertia(i, i) = 0.4f * radius * radius;
		return;
	}

	// The sum over the tetrahedrons between a point and the faces
	double volume = 0;
	double first[3] = {}, second[3][3] = {};
	for (auto &face : faces) {
		for (uint i = 1; i + 1 < face.vertices.size(); i++) {
			const Vec corners[3] = { vertices[face.vertices[0]] - center, vertices[face.vertices[i]] - center, vertices[face.vertices[i + 1]] - center };
			const Vec sum = corners[0] + corners[1] + corners[2];
			const double size6 = dot(corners[0], cross(corners[1], corners[2]));
			volume += size6 / 6;
			for (int j = 0; j < 3; j++) {
				first[j] += size6 / 24 * sum.getValue(j);
				for (int k = 0; k < 3; k++) {
					double products = sum.getValue(j) * sum.getValue(k);
					for (auto &it : corners)
						products += it.getValue(j) * it.getValue(k);
					second[j][k] += size6 / 120 * products;
				}
			}
		}
	}
	const Vec offset = Vec(first[0], first[1], first[2]) * (1 / volume);
	centerOfMass = center + offset;
	double squares[3][3];
	for (int j = 0; j < 3; j++)
		for (int k = 0; k < 3; k++)
			squares[j][k] = second[j][k] / volume - offset.getValue(j) * offset.getValue(k);
	const double trace = squares[0][0] + squares[1][1] + squares[2][2];
	for (int j = 0; j < 3; j++)
		for (int k = 0; k < 3; k++)
			inertia(j, k) = (j == k ? trace : 0) - squares[j][k];
}

// Bodies

void PhysicsBody::setShape(const Common::SharedPtr<PhysicsShape> &newShape) {
	shape = newShape;
	shape->getMassProperties(centerOfMass, inertia);
	_inverseInertia = inverted(inertia);
	_hasWorld = false;
}

bool PhysicsBody::setModel(const W3DWorld &world, const Common::SharedPtr<W3DNode> &node, PhysicsShape::Type type, bool isFlipped) {
	const int index = W3DWorld::find(world._modelResources, node->resource, node->resourceIndex);
	if (index < 0)
		return false;

	const W3DPose pose = W3DPose::fromMatrix(world.getWorldTransform(*node));
	Common::Array<Vec> triangles;
	for (auto &mesh : world._modelResources[index]->meshes) {
		const Common::Array<Vec> positions = node->bonesPlayer.getPositions(mesh);
		for (auto &face : mesh.faces) {
			for (int i = 0; i < 3; i++) {
				const Vec &point = positions[face.vertices[isFlipped ? 2 - i : i]];
				triangles.push_back(Vec(point.x() * pose.scale.x(), point.y() * pose.scale.y(), point.z() * pose.scale.z()));
			}
		}
	}
	if (triangles.empty())
		return false;

	model = node;
	position = pose.position;
	rotation = pose.rotation;
	setShape(Common::SharedPtr<PhysicsShape>(new PhysicsShape(type, triangles)));
	return true;
}

void PhysicsBody::updateModel(const W3DWorld &world) const {
	W3DPose pose = W3DPose::fromMatrix(world.getWorldTransform(*model));
	pose.position = position;
	pose.rotation = rotation;
	Math::Matrix4 toParent;
	if (const W3DNode *parent = world.getParent(*model)) {
		toParent = world.getWorldTransform(*parent);
		if (!toParent.inverse())
			return;
	}
	model->transform = toParent * pose.toMatrix();
}

void PhysicsBody::activate() {
	if (isFixed || isActive)
		return;
	isActive = true;
	restTime = 0;
}

Vec PhysicsBody::toWorld(Vec point) const {
	return rotated(rotation, point) + position;
}

Vec PhysicsBody::applyInertia(Vec vector, bool isInverse) const {
	if (isFixed || (isInverse && mass == 0))
		return Vec();
	return rotated(rotation, product(isInverse ? _inverseInertia : inertia, rotated(rotation.inverse(), vector))) * (isInverse ? 1 / mass : mass);
}

Vec PhysicsBody::getAngularMomentum() const {
	return applyInertia(angularVelocity, false);
}

void PhysicsBody::setAngularMomentum(const Vec &momentum) {
	angularVelocity = applyInertia(momentum, true);
}

void PhysicsBody::applyImpulse(const Vec &impulse) {
	if (!isFixed && mass != 0)
		linearVelocity += impulse * (1 / mass);
}

void PhysicsBody::applyImpulse(const Vec &impulse, const Vec &point) {
	applyImpulse(impulse);
	applyAngularImpulse(cross(point - getMassPoint(), impulse));
}

void PhysicsBody::stop() {
	linearVelocity = angularVelocity = force = torque = Vec();
	restTime = 0;
}

void PhysicsBody::updateWorld() {
	if (_hasWorld && _worldPosition == position && _worldRotation == rotation)
		return;
	_hasWorld = true;
	_worldPosition = position;
	_worldRotation = rotation;

	if (shape->type == PhysicsShape::kSphere) {
		const Vec reach(shape->radius, shape->radius, shape->radius);
		center = toWorld(shape->center);
		bounds.low = center - reach;
		bounds.high = center + reach;
		return;
	}

	vertices.resize(shape->vertices.size());
	for (uint i = 0; i < vertices.size(); i++) {
		vertices[i] = toWorld(shape->vertices[i]);
		extend(bounds, vertices[i], i == 0);
	}
	center = (bounds.low + bounds.high) * 0.5f;
	normals.resize(shape->faces.size());
	for (uint i = 0; i < normals.size(); i++)
		normals[i] = rotated(rotation, shape->faces[i].normal);
	directions.resize(shape->directionCount);
	for (auto &edge : shape->edges)
		directions[edge.direction] = normalized(vertices[edge.vertices[1]] - vertices[edge.vertices[0]]);
	if (shape->type == PhysicsShape::kConcave) {
		faceBounds.resize(shape->faces.size());
		for (uint i = 0; i < faceBounds.size(); i++)
			for (uint j = 0; j < 3; j++)
				extend(faceBounds[i], vertices[shape->faces[i].vertices[j]], j == 0);
	}
}

// Collisions

namespace {

// A convex shape or a triangle, for the test of two of them
struct Polyhedron {
	const Common::Array<Vec> *vertices;
	Common::Array<Vec> normals, directions;
	Vec center;
	const PhysicsShape *shape;
	int triangle = -1;	// The face of the shape

	uint getFaceCount() const { return normals.size(); }
	const Common::Array<uint> &getFace(uint i) const { return shape->faces[triangle < 0 ? i : (uint)triangle].vertices; }
	// The lowest and highest place along a direction
	void project(const Vec &axis, float &low, float &high) const;
	// The edge which is the farthest one along the axis
	void getEdge(uint direction, const Vec &axis, Vec &from, Vec &to) const;
};

} // End of anonymous namespace

void Polyhedron::project(const Vec &axis, float &low, float &high) const {
	const uint count = triangle < 0 ? vertices->size() : 3;
	for (uint i = 0; i < count; i++) {
		const float value = dot(axis, (*vertices)[triangle < 0 ? i : getFace(0)[i]]);
		low = i ? MIN(low, value) : value;
		high = i ? MAX(high, value) : value;
	}
}

void Polyhedron::getEdge(uint direction, const Vec &axis, Vec &from, Vec &to) const {
	if (triangle >= 0) {
		from = (*vertices)[getFace(0)[direction]];
		to = (*vertices)[getFace(0)[(direction + 1) % 3]];
		return;
	}
	float best = -std::numeric_limits<float>::max();
	for (auto &edge : shape->edges) {
		if (edge.direction != direction)
			continue;
		const Vec &a = (*vertices)[edge.vertices[0]], &b = (*vertices)[edge.vertices[1]];
		const float value = dot(axis, a + b);
		if (value > best) {
			best = value;
			from = a;
			to = b;
		}
	}
}

static Polyhedron makePolyhedron(const PhysicsBody &body) {
	Polyhedron result;
	result.vertices = &body.vertices;
	result.normals = body.normals;
	result.directions = body.directions;
	result.center = body.center;
	result.shape = body.shape.get();
	return result;
}

// Both sides of a triangle can be hit, this is the one towards the point
static Polyhedron makeTriangle(const PhysicsBody &body, uint face, const Vec &point) {
	Polyhedron result;
	result.vertices = &body.vertices;
	result.shape = body.shape.get();
	result.triangle = face;
	const Common::Array<uint> &corners = result.getFace(0);
	const Vec &origin = body.vertices[corners[0]];
	const Vec &normal = body.normals[face];
	result.normals.push_back(dot(normal, point - origin) < 0 ? -normal : normal);
	if (body.shape->hasEdges[face])
		for (int i = 0; i < 3; i++)
			result.directions.push_back(normalized(body.vertices[corners[(i + 1) % 3]] - body.vertices[corners[i]]));
	result.center = (origin + body.vertices[corners[1]] + body.vertices[corners[2]]) * (1 / 3.0f);
	return result;
}

static void addContact(Common::Array<PhysicsContact> &contacts, PhysicsBody &a, PhysicsBody &b, const Vec &point, const Vec &normal, float gap) {
	PhysicsContact contact;
	contact.bodies[0] = &a;
	contact.bodies[1] = &b;
	contact.point = point;
	contact.normal = normal;
	contact.gap = gap;
	contact.speed = 0;
	contacts.push_back(contact);
}

// The part of the polygon behind the plane
static Common::Array<Vec> clip(const Common::Array<Vec> &polygon, const Vec &normal, float distance) {
	Common::Array<Vec> result;
	for (uint i = 0; i < polygon.size(); i++) {
		const Vec &from = polygon[i], &to = polygon[(i + 1) % polygon.size()];
		const float a = dot(normal, from) - distance, b = dot(normal, to) - distance;
		if (a <= 0)
			result.push_back(from);
		if ((a < 0 && b > 0) || (a > 0 && b < 0))
			result.push_back(from + (to - from) * (a / (a - b)));
	}
	return result;
}

// Where two lines are closest to each other
static void getClosest(const Vec &a, const Vec &toA, const Vec &b, const Vec &toB, Vec &pointA, Vec &pointB) {
	const Vec u = toA - a, v = toB - b, w = a - b;
	const float uu = dot(u, u), uv = dot(u, v), vv = dot(v, v), uw = dot(u, w), vw = dot(v, w);
	const float area = uu * vv - uv * uv;
	const float s = area > 0 ? CLIP<float>((uv * vw - vv * uw) / area, 0, 1) : 0;
	const float t = vv > 0 ? CLIP<float>((uv * s + vw) / vv, 0, 1) : 0;
	pointA = a + u * s;
	pointB = b + v * t;
}

static void collidePolyhedrons(PhysicsBody &bodyA, const Polyhedron &a, PhysicsBody &bodyB, const Polyhedron &b, float margin, bool isMiddle, Common::Array<PhysicsContact> &contacts) {
	const Polyhedron *shapes[2] = { &a, &b };
	int reference = -1, face = 0;
	float best = -std::numeric_limits<float>::max();

	// The direction in which they are the farthest apart, or have to be moved the least
	for (int i = 1; i >= 0; i--) {
		int bestFace = 0;
		float bestGap = -std::numeric_limits<float>::max();
		for (uint j = 0; j < shapes[i]->getFaceCount(); j++) {
			float low, high;
			shapes[1 - i]->project(shapes[i]->normals[j], low, high);
			const float gap = low - dot(shapes[i]->normals[j], (*shapes[i]->vertices)[shapes[i]->getFace(j)[0]]);
			if (gap > margin)
				return;
			if (gap > bestGap) {
				bestGap = gap;
				bestFace = j;
			}
		}
		// Only the face of a triangle counts if it has no edges which can be hit
		if (reference >= 0 && shapes[reference]->triangle >= 0 && shapes[reference]->directions.empty())
			continue;
		if (reference < 0 || bestGap > (best < 0 ? best * kFacePreference : best) + 0.001f * fabsf(best)) {
			best = bestGap;
			reference = i;
			face = bestFace;
		}
	}

	int edges[2] = { -1, -1 };
	Vec edgeNormal;
	float edgeGap = best < 0 ? best * kFacePreference : best;
	for (uint i = 0; i < a.directions.size(); i++) {
		for (uint j = 0; j < b.directions.size(); j++) {
			Vec axis = cross(a.directions[i], b.directions[j]);
			if (axis.length() < 0.01f)
				continue;
			axis = normalized(axis);
			if (dot(axis, a.center - b.center) < 0)
				axis = -axis;
			float lowA, highA, lowB, highB;
			a.project(axis, lowA, highA);
			b.project(axis, lowB, highB);
			const float gap = lowA - highB;
			if (gap > margin)
				return;
			if (gap > edgeGap + 0.0001f) {
				edgeGap = gap;
				edges[0] = i;
				edges[1] = j;
				edgeNormal = axis;
			}
		}
	}

	if (edges[0] >= 0) {
		Vec from[2], to[2], points[2];
		a.getEdge(edges[0], -edgeNormal, from[0], to[0]);
		b.getEdge(edges[1], edgeNormal, from[1], to[1]);
		getClosest(from[0], to[0], from[1], to[1], points[0], points[1]);
		addContact(contacts, bodyA, bodyB, (points[0] + points[1]) * 0.5f, edgeNormal, edgeGap);
		return;
	}

	// The face of the other shape which looks to this one the most is cut to its size
	const Polyhedron &fixed = *shapes[reference], &other = *shapes[1 - reference];
	const Vec normal = fixed.normals[face];
	uint facing = 0;
	for (uint i = 1; i < other.getFaceCount(); i++)
		if (dot(other.normals[i], normal) < dot(other.normals[facing], normal))
			facing = i;
	Common::Array<Vec> polygon;
	for (uint vertex : other.getFace(facing))
		polygon.push_back((*other.vertices)[vertex]);
	const Common::Array<uint> &border = fixed.getFace(face);
	Vec middle;
	for (uint vertex : border)
		middle += (*fixed.vertices)[vertex] * (1.0f / border.size());
	for (uint i = 0; i < border.size(); i++) {
		const Vec &corner = (*fixed.vertices)[border[i]];
		Vec side = normalized(cross((*fixed.vertices)[border[(i + 1) % border.size()]] - corner, normal));
		if (dot(side, middle - corner) > 0)
			side = -side;
		polygon = clip(polygon, side, dot(side, corner));
	}
	const float distance = dot(normal, (*fixed.vertices)[border[0]]);
	for (auto &it : polygon) {
		const float gap = dot(normal, it) - distance;
		if (gap <= margin)
			addContact(contacts, bodyA, bodyB, isMiddle ? it - normal * (gap * 0.5f) : it, reference == 1 ? normal : -normal, gap);
	}
}

static Vec getClosestOnTriangle(const Vec &p, const Vec &a, const Vec &b, const Vec &c) {
	const Vec normal = cross(b - a, c - a);
	const Vec *corners[3] = { &a, &b, &c };
	bool isInside = true;
	Vec result;
	float best = std::numeric_limits<float>::max();
	for (int i = 0; i < 3; i++) {
		const Vec &from = *corners[i], &to = *corners[(i + 1) % 3];
		if (dot(cross(to - from, p - from), normal) >= 0)
			continue;
		isInside = false;
		const Vec line = to - from;
		const Vec point = from + line * CLIP<float>(dot(p - from, line) / dot(line, line), 0, 1);
		const float distance = (point - p).length();
		if (distance < best) {
			best = distance;
			result = point;
		}
	}
	return isInside ? p - normal * (dot(p - a, normal) / dot(normal, normal)) : result;
}

// In Physics the back of a triangle is not hit
bool PhysicsSpace::isInFront(const PhysicsBody &body, uint face, const Vec &point) const {
	return _method == kPhysicsExplicit || dot(body.normals[face], point - body.vertices[body.shape->faces[face].vertices[0]]) >= 0;
}

void PhysicsSpace::collideSphere(PhysicsBody &a, PhysicsBody &b, float margin, Common::Array<PhysicsContact> &contacts) const {
	const float radius = a.shape->radius;
	if (b.shape->type == PhysicsShape::kSphere) {
		const Vec offset = a.center - b.center;
		const float gap = offset.length() - radius - b.shape->radius;
		if (gap <= margin) {
			const Vec normal = offset.length() > 0 ? normalized(offset) : Vec(0, 0, 1);
			addContact(contacts, a, b, b.center + normal * b.shape->radius, normal, gap);
		}
		return;
	}

	const bool isConcave = b.shape->type == PhysicsShape::kConcave;
	Vec closest, normal;
	float best = std::numeric_limits<float>::max(), inside = -best;
	for (uint i = 0; i < b.shape->faces.size(); i++) {
		if (isConcave && (!overlaps(a.bounds, b.faceBounds[i], margin) || !isInFront(b, i, a.center)))
			continue;
		const Common::Array<uint> &face = b.shape->faces[i].vertices;
		const float height = dot(b.normals[i], a.center - b.vertices[face[0]]);
		if (!isConcave && height > inside) {
			inside = height;
			if (height <= 0)
				normal = b.normals[i];
		}
		if (!isConcave && height < 0)
			continue;
		for (uint j = 1; j + 1 < face.size(); j++) {
			const Vec point = getClosestOnTriangle(a.center, b.vertices[face[0]], b.vertices[face[j]], b.vertices[face[j + 1]]);
			const Vec offset = a.center - point;
			const float distance = offset.length();
			if (distance > radius + margin || distance == 0)
				continue;
			if (isConcave) {
				// The neighbor is hit instead
				if (!b.shape->hasEdges[i] && fabsf(height) < distance * 0.99f)
					continue;
				addContact(contacts, a, b, point, normalized(offset), distance - radius);
			} else if (distance < best) {
				best = distance;
				closest = point;
			}
		}
	}
	if (isConcave)
		return;
	if (inside <= 0)
		addContact(contacts, a, b, a.center - normal * inside, normal, inside - radius);
	else if (best < std::numeric_limits<float>::max())
		addContact(contacts, a, b, closest, normalized(a.center - closest), best - radius);
}

void PhysicsSpace::collide(PhysicsBody &a, PhysicsBody &b, float margin, Common::Array<PhysicsContact> &contacts) const {
	if (!overlaps(a.bounds, b.bounds, margin))
		return;
	const uint first = contacts.size();
	if (a.shape->type == PhysicsShape::kSphere) {
		collideSphere(a, b, margin, contacts);
	} else if (b.shape->type == PhysicsShape::kSphere || a.shape->type == PhysicsShape::kConcave) {
		if (b.shape->type == PhysicsShape::kConcave)
			return;
		collide(b, a, margin, contacts);
		for (uint i = first; i < contacts.size(); i++) {
			SWAP(contacts[i].bodies[0], contacts[i].bodies[1]);
			contacts[i].normal = -contacts[i].normal;
		}
	} else if (b.shape->type == PhysicsShape::kConcave) {
		// shortcut: looks at all triangles. Sort them into a tree if a movie has worlds
		// with more than some ten thousand.
		const Polyhedron shape = makePolyhedron(a);
		for (uint i = 0; i < b.faceBounds.size(); i++)
			if (overlaps(a.bounds, b.faceBounds[i], margin) && isInFront(b, i, a.getMassPoint()))
				collidePolyhedrons(a, shape, b, makeTriangle(b, i, a.getMassPoint()), margin, _method == kPhysicsExplicit, contacts);
	} else {
		collidePolyhedrons(a, makePolyhedron(a), b, makePolyhedron(b), margin, _method == kPhysicsExplicit, contacts);
	}

	// Director uses the smaller friction in Havok, but less of it than there should be,
	// and the average in Physics, but twice if more than a point touches
	const bool isPoint = contacts.size() == first + 1;
	float friction;
	if (_method == kPhysicsExplicit)
		friction = MIN(a.friction, b.friction) * (isPoint ? 0.87f : 0.6f);
	else
		friction = (a.friction + b.friction) * (isPoint ? 0.5f : 1.0f);
	for (uint i = first; i < contacts.size(); i++)
		contacts[i].friction = MAX(friction, 0.0f);
}

bool PhysicsSpace::isBlocked(const PhysicsBody &body, const Vec &position, const Math::Quaternion &rotation) {
	PhysicsBody moved = body;
	moved.position = position;
	moved.rotation = rotation;
	moved.updateWorld();
	Common::Array<PhysicsContact> contacts;
	for (auto &it : _bodies) {
		if (it.get() == &body || !canCollide(body, *it))
			continue;
		it->updateWorld();
		collide(moved, *it, 0, contacts);
		if (!contacts.empty())
			return true;
	}
	return false;
}

Common::Array<PhysicsHit> PhysicsSpace::castRay(const Vec &origin, Vec direction, bool isClosest) {
	Common::Array<PhysicsHit> result;
	direction = normalized(direction);
	if (direction.length() == 0)
		return result;

	for (auto &body : _bodies) {
		body->updateWorld();
		Common::Array<PhysicsHit> hits;
		PhysicsHit hit;
		hit.body = body;
		if (body->shape->type == PhysicsShape::kSphere) {
			const Vec offset = origin - body->center;
			const float along = dot(offset, direction), radius = body->shape->radius;
			const float root = along * along - dot(offset, offset) + radius * radius;
			hit.distance = root >= 0 ? -along - sqrtf(root) : -1;
			hit.point = origin + direction * hit.distance;
			hit.normal = normalized(hit.point - body->center);
			if (hit.distance >= 0)
				hits.push_back(hit);
		} else {
			for (uint i = 0; i < body->shape->faces.size(); i++) {
				const Common::Array<uint> &face = body->shape->faces[i].vertices;
				const Vec &corner = body->vertices[face[0]];
				const float slope = dot(direction, body->normals[i]);
				// Convex shapes are only hit from the outside
				if (slope == 0 || (slope > 0 && body->shape->type != PhysicsShape::kConcave))
					continue;
				hit.distance = dot(corner - origin, body->normals[i]) / slope;
				hit.normal = body->normals[i];
				if (hit.distance < 0)
					continue;
				hit.point = origin + direction * hit.distance;
				bool isInside = true;
				for (uint j = 0; j < face.size() && isInside; j++) {
					const Vec &from = body->vertices[face[j]];
					isInside = dot(cross(body->vertices[face[(j + 1) % face.size()]] - from, hit.point - from), hit.normal) >= 0;
				}
				if (isInside)
					hits.push_back(hit);
			}
		}
		for (auto &it : hits) {
			if (!isClosest || result.empty())
				result.push_back(it);
			else if (it.distance < result[0].distance)
				result[0] = it;
		}
	}
	return result;
}

// Movement

static void turn(PhysicsBody &body, float time) {
	const Vec center = body.getMassPoint() + body.linearVelocity * time;
	const Vec w = body.angularVelocity * (time * 0.5f);
	const Math::Quaternion q = body.rotation;
	const Vec axis(q.x(), q.y(), q.z());
	const Vec change = w * q.w() + cross(w, axis);
	body.rotation = Math::Quaternion(q.x() + change.x(), q.y() + change.y(), q.z() + change.z(), q.w() - dot(w, axis));
	body.rotation.normalize();
	body.position = center - rotated(body.rotation, body.centerOfMass);
}

static Vec getVelocity(const PhysicsBody &body, const Vec &arm) {
	return body.canMove() ? body.linearVelocity + cross(body.angularVelocity, arm) : Vec();
}

// How much the bodies resist to a push at the contact
static float getResistance(const PhysicsContact &contact, const Vec *arms, const Vec &direction) {
	float result = 0;
	for (int i = 0; i < 2; i++) {
		const PhysicsBody &body = *contact.bodies[i];
		if (body.canMove() && body.mass > 0)
			result += 1 / body.mass + dot(cross(body.applyInertia(cross(arms[i], direction), true), arms[i]), direction);
	}
	return result > 0 ? 1 / result : 0;
}

static void push(PhysicsContact &contact, const Vec &impulse) {
	if (contact.bodies[0]->canMove())
		contact.bodies[0]->applyImpulse(impulse, contact.point);
	if (contact.bodies[1]->canMove())
		contact.bodies[1]->applyImpulse(-impulse, contact.point);
}

void PhysicsSpace::solve(float time) {
	const float bounceSpeed = _method == kPhysicsExplicit ? 2 * time * _gravity.length() : kBounceSpeed;
	struct Prepared {
		Vec arms[2];
		float resistance;
	};
	Common::Array<Prepared> prepared(_contacts.size());
	for (uint i = 0; i < _contacts.size(); i++) {
		PhysicsContact &contact = _contacts[i];
		const PhysicsBody &a = *contact.bodies[0], &b = *contact.bodies[1];
		prepared[i].arms[0] = contact.point - a.getMassPoint();
		prepared[i].arms[1] = contact.point - b.getMassPoint();
		prepared[i].resistance = getResistance(contact, prepared[i].arms, contact.normal);
		contact.speed = -dot(getVelocity(a, prepared[i].arms[0]) - getVelocity(b, prepared[i].arms[1]), contact.normal);

		// They may come closer until they have the right distance
		const bool isExplicit = _method == kPhysicsExplicit;
		const float distance = isExplicit ? _tolerance : -(a.tolerance + b.tolerance);
		contact.target = -MAX(contact.gap - distance, 0.0f) / time;
		const float restitution = isExplicit ? a.restitution * b.restitution : (a.restitution + b.restitution) * 0.5f;
		if (restitution > 0 && contact.speed > bounceSpeed && -contact.speed < contact.target)
			contact.target = restitution * contact.speed;
	}

	for (int iteration = 0; iteration < kIterations; iteration++) {
		for (uint i = 0; i < _contacts.size(); i++) {
			PhysicsContact &contact = _contacts[i];
			const Vec *arms = prepared[i].arms;
			const PhysicsBody &a = *contact.bodies[0], &b = *contact.bodies[1];
			Vec velocity = getVelocity(a, arms[0]) - getVelocity(b, arms[1]);
			const float impulse = MAX(contact.impulse + (contact.target - dot(velocity, contact.normal)) * prepared[i].resistance, 0.0f);
			if (impulse != contact.impulse)
				push(contact, contact.normal * (impulse - contact.impulse));
			contact.impulse = impulse;
			if (contact.friction == 0)
				continue;

			velocity = getVelocity(a, arms[0]) - getVelocity(b, arms[1]);
			velocity -= contact.normal * dot(velocity, contact.normal);
			Vec friction = contact.frictionImpulse;
			if (velocity.length() > 0)
				friction -= velocity * getResistance(contact, arms, normalized(velocity));
			const float limit = contact.friction * contact.impulse;
			if (friction.length() > limit)
				friction = normalized(friction) * limit;
			push(contact, friction - contact.frictionImpulse);
			contact.frictionImpulse = friction;
		}
	}
}

// Moves bodies apart which are too close, without giving them a velocity
void PhysicsSpace::separate() {
	for (uint i = 0; i < _contacts.size();) {
		PhysicsBody &a = *_contacts[i].bodies[0], &b = *_contacts[i].bodies[1];
		uint deepest = i;
		for (; i < _contacts.size() && _contacts[i].bodies[0] == &a && _contacts[i].bodies[1] == &b; i++)
			if (_contacts[i].gap < _contacts[deepest].gap)
				deepest = i;
		const float distance = _method == kPhysicsExplicit ? _tolerance * 0.75f : -(a.tolerance + b.tolerance);
		const float missing = (distance - _contacts[deepest].gap) * kSeparation;
		const float inverseA = a.canMove() && a.mass > 0 ? 1 / a.mass : 0, inverseB = b.canMove() && b.mass > 0 ? 1 / b.mass : 0;
		if (missing <= 0 || inverseA + inverseB == 0)
			continue;
		a.position += _contacts[deepest].normal * (missing * inverseA / (inverseA + inverseB));
		b.position -= _contacts[deepest].normal * (missing * inverseB / (inverseA + inverseB));
	}
}

void PhysicsSpace::step(float time) {
	if (time <= 0)
		return;
	for (auto &body : _bodies) {
		if (!body->canMove() || !body->isActive)
			continue;
		if (_method == kPhysicsExplicit) {
			turn(*body, time);
			if (body->mass != 0)
				body->linearVelocity += body->force * (time / body->mass);
			body->angularVelocity += body->applyInertia(body->torque, true) * time;
		} else {
			const Vec acceleration = body->mass != 0 ? _gravity + body->force * (1 / body->mass) : _gravity;
			body->linearVelocity = (body->linearVelocity + acceleration * time) * (1 - time * body->linearDamping);
			body->angularVelocity = (body->angularVelocity + body->applyInertia(body->torque, true) * time) * (1 - time * body->angularDamping);
		}
	}
	applyDashpots(time);

	_contacts.clear();
	for (auto &body : _bodies)
		body->updateWorld();
	for (uint i = 0; i < _bodies.size(); i++) {
		for (uint j = i + 1; j < _bodies.size(); j++) {
			PhysicsBody &a = *_bodies[i], &b = *_bodies[j];
			const bool isActiveA = a.canMove() && a.isActive, isActiveB = b.canMove() && b.isActive;
			if ((!isActiveA && !isActiveB) || !canCollide(a, b))
				continue;
			// Havok goes back to the time of the contact, here the fast ones are found in advance
			float margin = 0;
			if (_method == kPhysicsExplicit) {
				const Vec velocity = (isActiveA ? a.linearVelocity : Vec()) - (isActiveB ? b.linearVelocity : Vec());
				// A corner which turns gets no farther than the size of the body
				const float sizeA = (a.bounds.high - a.bounds.low).length(), sizeB = (b.bounds.high - b.bounds.low).length();
				const float turned = (isActiveA ? MIN(a.angularVelocity.length() * time * 0.5f, 1.0f) * sizeA : 0) +
						(isActiveB ? MIN(b.angularVelocity.length() * time * 0.5f, 1.0f) * sizeB : 0);
				margin = _tolerance + velocity.length() * time + turned;
			}
			const uint first = _contacts.size();
			collide(a, b, margin, _contacts);
			// Something which moves wakes up the other one
			if (_contacts.size() > first && isActiveA != isActiveB) {
				PhysicsBody &active = isActiveA ? a : b, &other = isActiveA ? b : a;
				if (!other.isPinned && active.restTime == 0)
					other.activate();
			}
		}
	}
	solve(time);
	separate();

	for (auto &body : _bodies) {
		if (!body->canMove() || !body->isActive)
			continue;
		if (_method == kPhysicsExplicit) {
			body->force = _gravity * body->mass;
			body->torque = Vec();
		} else {
			turn(*body, time);
		}
	}
	applyForces();

	for (auto &body : _bodies) {
		if (body->canMove() && body->isActive && isResting(*body, time)) {
			body->isActive = false;
			body->stop();
		}
	}
}

} // End of namespace Director
