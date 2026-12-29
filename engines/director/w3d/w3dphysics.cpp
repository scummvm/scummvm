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

#include "director/director.h"
#include "director/lingo/lingo-values.h"
#include "director/w3d/w3dcontacts.h"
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

static Vec scaled(const Vec &v, double scale) {
	return Vec(v.x() * scale, v.y() * scale, v.z() * scale);
}

static Vec scaled(const Vec &v, const Vec &scale) {
	return Vec(v.x() * scale.x(), v.y() * scale.y(), v.z() * scale.z());
}

// The scale is the one which Lingo sees as well
static W3DPose getPose(const W3DWorld &world, const W3DNode &node) {
	W3DPose pose = W3DPose::fromMatrix(world.getWorldTransform(node));
	for (int i = 0; i < 3; i++)
		if (fabsf(pose.scale.getValue(i) - 1) < 0.0001f)
			pose.scale.setValue(i, 1);
	return pose;
}

// Havok gets them in the way Lingo does
static W3DPose getHavokPose(const W3DWorld &world, const W3DNode &node) {
	const Math::Matrix4 transform = world.getWorldTransform(node);
	W3DPose pose;
	pose.position = transform.getPosition();
	pose.scale = LingoValues::getMatrixScale(transform);

	Vec axis;
	const float angle = (double)LingoValues::getAxisAngle(transform, axis) * (float)M_PI * (1 / 180.0f);
	const double part = sin(angle * 0.5);
	const float w = cos(angle * 0.5), x = part * axis.x(), y = part * axis.y(), z = part * axis.z();
	const double length = sqrt((double)z * z + (double)y * y + (double)x * x + (double)w * w);
	pose.rotation = Math::Quaternion(1 / length * x, 1 / length * y, 1 / length * z, w / length);

	return pose;
}

static Vec product(const Math::Matrix3 &m, const Vec &v) {
	return Vec(m(0, 0) * v.x() + m(0, 1) * v.y() + m(0, 2) * v.z(),
			m(1, 0) * v.x() + m(1, 1) * v.y() + m(1, 2) * v.z(),
			m(2, 0) * v.x() + m(2, 1) * v.y() + m(2, 2) * v.z());
}

// The result is 0 if there is none. Havok stores some of the numbers in between if it is for a contact.
static Math::Matrix3 inverted(const Math::Matrix3 &m, bool isRounded = false) {
	double cofactors[3][3];
	for (int i = 0; i < 3; i++) {
		for (int j = 0; j < 3; j++) {
			const int row = (i + 1) % 3, otherRow = (i + 2) % 3, column = (j + 1) % 3, otherColumn = (j + 2) % 3;
			cofactors[i][j] = (double)m(row, column) * m(otherRow, otherColumn) - (double)m(row, otherColumn) * m(otherRow, column);
		}
	}

	if (isRounded) {
		cofactors[1][0] = (float)cofactors[1][0];
		cofactors[2][0] = (float)cofactors[2][0];
	}

	const double determinant = m(0, 0) * cofactors[0][0] + m(1, 0) * cofactors[1][0] + m(2, 0) * cofactors[2][0];
	double scale = determinant != 0 ? 1 / determinant : 0;
	if (isRounded)
		scale = (float)scale;
	Math::Matrix3 result;
	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++)
			result(i, j) = cofactors[j][i] * scale;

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

// The products are made with more bits, what is stored has the ones of a float
static double sumProducts(double a, double b, double c, double d, double e, double f) {
	return a * b + c * d + e * f;
}

static double exactDot(const Vec &a, const Vec &b) {
	return sumProducts(a.x(), b.x(), a.y(), b.y(), a.z(), b.z());
}

// Has more bits than Vec::crossProduct() in between
static Vec exactCross(const Vec &a, const Vec &b) {
	return Vec((double)a.y() * b.z() - (double)a.z() * b.y(), (double)a.z() * b.x() - (double)a.x() * b.z(), (double)a.x() * b.y() - (double)a.y() * b.x());
}

static Vec exactProduct(const Math::Matrix3 &m, const Vec &v) {
	return Vec(sumProducts(m(0, 1), v.y(), m(0, 2), v.z(), m(0, 0), v.x()),
			sumProducts(m(1, 1), v.y(), m(1, 2), v.z(), m(1, 0), v.x()),
			sumProducts(m(2, 1), v.y(), m(2, 2), v.z(), m(2, 0), v.x()));
}

static Math::Matrix3 exactProduct(const Math::Matrix3 &a, const Math::Matrix3 &b) {
	Math::Matrix3 result;
	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++)
			result(i, j) = sumProducts(a(i, 0), b(0, j), a(i, 1), b(1, j), a(i, 2), b(2, j));
	return result;
}

static Math::Matrix3 transposed(const Math::Matrix3 &m) {
	Math::Matrix3 result;
	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++)
			result(i, j) = m(j, i);
	return result;
}

static Math::Matrix3 getAxes(const Math::Quaternion &rotation) {
	const double x = rotation.x(), y = rotation.y(), z = rotation.z(), w = rotation.w();
	const float xx = x * (x + x), yy = y * (y + y), zz = z * (z + z), xy = x * (y + y), xz = x * (z + z), yz = y * (z + z);
	const double wx = (x + x) * w, wy = (y + y) * w, wz = (z + z) * w;
	Math::Matrix3 m;
	m(0, 0) = 1.0 - ((double)zz + yy);
	m(0, 1) = xy - wz;
	m(0, 2) = wy + xz;
	m(1, 0) = wz + xy;
	m(1, 1) = 1.0 - ((double)zz + xx);
	m(1, 2) = yz - wx;
	m(2, 0) = xz - wy;
	m(2, 1) = wx + yz;
	m(2, 2) = 1.0 - ((double)yy + xx);

	return m;
}

// Of the inverted transform
static Vec getInverseOrigin(const Math::Matrix3 &axes, const Vec &origin) {
	Vec result;
	for (int i = 0; i < 3; i++)
		result.setValue(i, -sumProducts(axes(1, i), origin.y(), axes(2, i), origin.z(), axes(0, i), origin.x()));
	return result;
}

// The last number is either rounded twice or only once
static Vec exactRotated(const Math::Quaternion &q, const Vec &v, bool roundsZ) {
	const Vec axis(q.x(), q.y(), q.z()), turn = exactCross(axis, v);
	const double w = q.w(), part = w * w + w * w - 1.0, along = sumProducts(q.z(), v.z(), q.y(), v.y(), q.x(), v.x());
	const Vec rest(part * v.x(), part * v.y(), part * v.z());
	const float turnX = w * turn.x(), turnY = w * turn.y(), alongX = along * q.x(), alongY = along * q.y();
	const float x = alongX + turnX, y = alongY + turnY;
	const double alongZ = along * q.z(), turnZ = w * turn.z();
	const double z = roundsZ ? (float)((double)(float)alongZ + (float)turnZ) : alongZ + turnZ;
	const Vec twice(x + x, y + y, z + z);
	return twice + rest;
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
		isFlat = true;

		// fall through
	case kBox:
		setBox(bounds.low, bounds.high);
		isFlat = isFlat || MIN(size.x(), MIN(size.y(), size.z())) <= 0;
		addEdges();
		break;

	default:
		break;
	}
}

void PhysicsShape::setSphere(const Common::Array<Vec> &points, const Vec &mean) {
	type = kSphere;
	center = Vec();
	float squares = 0;
	for (auto &it : points) {
		const double x = (double)it.x() - mean.x(), y = (double)it.y() - mean.y(), z = (double)it.z() - mean.z();
		const double squareX = x * x, squareY = y * y, squareZ = z * z;
		squares = MAX(squares, (float)(squareX + squareZ + squareY));
	}

	radius = sqrt(squares);
}

void PhysicsShape::setSupports(const Common::Array<Vec> &points, const Common::Array<uint> &triangles) {
	supports.clear();
	supports.resize(points.size());
	firstSupport = triangles.empty() ? 0 : triangles[0];
	supportTriangles = triangles;
	for (uint i = 0; i < points.size(); i++)
		supports[i].point = points[i];

	for (uint i = 0; i < triangles.size(); i++) {
		const uint start = i - i % 3;
		Common::Array<uint> &neighbors = supports[triangles[i]].neighbors;
		for (uint step = 2; step > 0; step--) {
			const uint next = triangles[start + (i + step) % 3];
			if (Common::find(neighbors.begin(), neighbors.end(), next) == neighbors.end())
				neighbors.push_back(next);
		}
	}
}

void PhysicsShape::setSupports() {
	Common::Array<uint> triangles;
	for (auto &face : faces)
		for (uint i = 1; i + 1 < face.vertices.size(); i++)
			for (uint corner : { 0u, i, i + 1 })
				triangles.push_back(face.vertices[corner]);
	setSupports(vertices, triangles);
}

// The triangles of the convex shape around the points, by the method of Watson: each new point
// replaces the tetrahedra which have it in their sphere. The first one is around all points, and
// only those which still have a corner of it are kept. All points of a box are on one sphere, so
// they are moved a little at random. The order of the triangles must be the one of the Xtra,
// that is why the kind of the numbers and the order of the calculations matter here.
static Common::Array<uint> getHullTriangles(const Common::Array<Vec> &points) {
	struct Tetrahedron {
		int corners[4];	// The first one is -1 if it is unused
		float center[3];
		float square;	// Of the radius
	};
	struct Face {
		int corners[3];
		bool operator==(const Face &other) const { return corners[0] == other.corners[0] && corners[1] == other.corners[1] && corners[2] == other.corners[2]; }
	};

	const int count = points.size();
	Common::Array<uint> result;
	if (count < 4)
		return result;

	PhysicsBody::Bounds bounds;
	Vec middle;
	for (int i = 0; i < count; i++) {
		middle += points[i];
		extend(bounds, points[i], i == 0);
	}

	middle *= 1.0f / count;
	double size[3], largest = 0;
	for (int axis = 0; axis < 3; axis++) {
		size[axis] = (double)bounds.high.getValue(axis) - bounds.low.getValue(axis);
		largest = MAX(largest, size[axis]);
	}

	Common::Array<Vec> moved(points);
	uint32 random = 4572341;
	for (auto &it : moved) {
		for (int axis = 0; axis < 3; axis++) {
			random = random * 1664525 + 1013904223;
			it.setValue(axis, (float)((0.5 - (random & 0x7fff) * (double)(1 / 32767.0f)) * (largest * 0.00001f) + it.getValue(axis)));
		}
	}

	for (int i = 0; i < 4; i++) {
		Vec corner;
		for (int axis = 0; axis < 3; axis++)
			corner.setValue(axis, (float)(size[axis] * (i == axis ? 80 : -10) + bounds.low.getValue(axis)));
		moved.push_back(corner);
	}

	Common::Array<Tetrahedron> all;
	Common::Array<uint> slots;	// The first ones are used, but may have changed their order
	all.push_back({ { count, count + 1, count + 2, count + 3 }, { 0, 0, 0 }, std::numeric_limits<float>::max() });
	slots.push_back(0);

	uint used = 1;
	for (int point = 0; point < count; point++) {
		const Vec &p = moved[point];
		Common::Array<Face> faces;
		for (uint slot = 0; slot < all.size(); slot++) {
			Tetrahedron &it = all[slot];
			if (it.corners[0] < 0)
				continue;

			double left = it.square;
			for (int axis = 0; axis < 3 && left >= 0; axis++) {
				const double offset = (double)p.getValue(axis) - it.center[axis];
				left -= offset * offset;
			}

			if (!(left >= 0))
				continue;

			slots[--used] = slot;

			for (int without = 0; without < 4; without++) {
				Face face;
				for (int i = 0; i < 3; i++)
					face.corners[i] = it.corners[i < without ? i : i + 1];

				auto same = Common::find(faces.begin(), faces.end(), face);
				if (same == faces.end()) {
					faces.push_back(face);
				} else {
					*same = faces.back();
					faces.pop_back();
				}
			}

			it.corners[0] = -1;
		}

		for (auto &face : faces) {
			if (face.corners[0] < count)
				continue;

			// The center has the same distance from all four
			float m[3][3], sums[3];
			for (int i = 0; i < 3; i++) {
				sums[i] = 0;

				for (int axis = 0; axis < 3; axis++) {
					const double from = p.getValue(axis), to = moved[face.corners[i]].getValue(axis), offset = to - from;
					m[i][axis] = (float)offset;
					sums[i] = (float)((to + from) * offset * 0.5 + sums[i]);
				}
			}

			const float a = (float)((double)m[2][2] * m[1][1] - (double)m[2][1] * m[1][2]);
			const double b = (double)m[2][2] * m[1][0] - (double)m[2][0] * m[1][2];
			const double c = (double)m[2][1] * m[1][0] - (double)m[2][0] * m[1][1];
			const double whole = (double)a * m[0][0] - b * m[0][1] + c * m[0][2];
			const double d = (double)m[2][2] * sums[1] - (double)sums[2] * m[1][2];
			const float e = (float)((double)m[2][1] * sums[1]), f = (float)((double)sums[2] * m[1][1]);
			const float g = (float)((double)sums[2] * m[1][0] - (double)m[2][0] * sums[1]);
			Tetrahedron next;
			next.center[0] = (float)(((double)a * sums[0] - d * m[0][1] + ((double)e - f) * m[0][2]) / whole);
			next.center[1] = (float)((d * m[0][0] - b * sums[0] + (double)g * m[0][2]) / whole);
			next.center[2] = (float)((((double)f - e) * m[0][0] - (double)g * m[0][1] + c * sums[0]) / whole);
			next.square = 0;

			for (int axis = 0; axis < 3; axis++) {
				const double offset = (double)p.getValue(axis) - next.center[axis];
				next.square = (float)(offset * offset + next.square);
				next.corners[axis] = face.corners[axis];
			}

			next.corners[3] = point;
			if (used == slots.size()) {
				slots.push_back(used);
				all.push_back(next);
			}

			all[slots[used++]] = next;
		}
	}

	for (auto &it : all) {
		if (it.corners[0] < 0 || it.corners[1] >= count)
			continue;

		uint a = it.corners[1], b = it.corners[2];
		const uint c = it.corners[3];
		if (dot(cross(points[c] - points[b], points[a] - points[b]), points[c] - middle) <= 0)
			SWAP(a, b);
		result.push_back(a);
		result.push_back(b);
		result.push_back(c);
	}

	return result;
}

void PhysicsShape::setHavokSupports(const Common::Array<Vec> &points) {
	Common::Array<Vec> corners;
	if (type == kBox) {
		PhysicsBody::Bounds bounds;
		for (uint i = 0; i < points.size(); i++)
			extend(bounds, points[i], i == 0);
		const Vec &low = bounds.low, &high = bounds.high;
		for (int i = 0; i < 8; i++)
			corners.push_back(Vec(i & 4 ? low.x() : high.x(), i & 2 ? low.y() : high.y(), i & 1 ? low.z() : high.z()));
	} else {
		corners = points;
	}

	Common::Array<Vec> merged;
	auto isSame = [](float a, float b) { return fabs((double)a - b) < 0.01f; };
	for (auto &it : corners) {
		bool isNew = true;
		for (auto &other : merged)
			isNew = isNew && !(isSame(it.x(), other.x()) && isSame(it.y(), other.y()) && isSame(it.z(), other.z()));
		if (isNew)
			merged.push_back(it);
	}

	const Common::Array<uint> triangles = getHullTriangles(merged);
	if (!triangles.empty())
		setSupports(merged, triangles);
}

// The smallest ball around points. The bodies are sorted by its bounds, and many of them are nearly
// at the same place, so the rounding has to be the one of Havok.
static double getSum(double a, double b, double c = 0) {	// Of products, no compiler fuses them here
	return a + b + c;
}

struct Ball {
	Vec center;
	float radius;

	bool has(const Vec &point) const {
		const double x = (double)point.x() - center.x(), y = (double)point.y() - center.y(), z = (double)point.z() - center.z();
		return (double)radius * radius >= getSum(z * z, y * y, x * x);
	}
	void use(const Ball &other, const Vec &last) {
		if (other.has(last) && other.radius < radius)
			*this = other;
	}
};

static Ball getBall(const Vec &a, const Vec &b) {
	const double x = (double)b.x() - a.x(), y = (double)b.y() - a.y(), z = (double)b.z() - a.z();
	return { Vec(((double)a.x() + b.x()) * 0.5, ((double)a.y() + b.y()) * 0.5, ((double)a.z() + b.z()) * 0.5), (float)(sqrt(getSum(z * z, y * y, x * x)) * 0.5) };
}

static Ball getBall(const Vec &a, const Vec &b, const Vec &c) {
	static const float kFlat = 0.0001f, kMax = std::numeric_limits<float>::max();
	const double x = (double)a.x() - c.x(), y = (double)a.y() - c.y(), z = (double)a.z() - c.z();
	const Vec toA(x, y, z), toB = b - c;
	const float squareA = getSum(x * x, y * y, z * z);
	const float squareB = (double)toB.x() * toB.x() + (double)toB.y() * toB.y() + (double)toB.z() * toB.z();
	const double both = getSum(z * toB.z(), y * toB.y(), x * toB.x()), square = both * both;
	const float rounded = both, area = (double)squareB * squareA - square;
	Ball result = { Vec(kMax, kMax, kMax), kMax };
	if (fabsf(area) > kFlat) {
		const float scale = 0.5 / area;
		const double partA = ((double)squareA - rounded) * scale * squareB, partB = ((double)squareB - rounded) * scale * squareA, partC = 1 - partA - partB;
		const float armX = getSum(toB.x() * partB, toA.x() * partA), armY = getSum(toB.y() * partB, toA.y() * partA), armZ = getSum(toB.z() * partB, toA.z() * partA);
		result.center = Vec(getSum(a.x() * partA, b.x() * partB, c.x() * partC), getSum(c.y() * partC, a.y() * partA, b.y() * partB),
				getSum(b.z() * partB, c.z() * partC, a.z() * partA));
		result.radius = sqrt((double)armX * armX + (double)armZ * armZ + (double)armY * armY);
	}

	result.use(getBall(a, b), c);
	result.use(getBall(a, c), b);
	result.use(getBall(b, c), a);

	return result;
}

static Ball getBall(const Vec &a, const Vec &b, const Vec &c, const Vec &d) {
	static const float kFlat = 0.0001f;
	double to[2][3];
	float last[3], halves[3];
	for (int i = 0; i < 3; i++) {
		to[0][i] = (double)b.getValue(i) - a.getValue(i);
		to[1][i] = (double)c.getValue(i) - a.getValue(i);
		last[i] = d.getValue(i) - a.getValue(i);
	}

	for (int i = 0; i < 2; i++) {
		const float x = to[i][0], y = to[i][1], z = to[i][2];
		halves[i] = getSum(to[i][0] * x, (double)z * z, (double)y * y) * 0.5;
	}

	halves[2] = ((double)last[0] * last[0] + (double)last[2] * last[2] + (double)last[1] * last[1]) * 0.5;

	const double *p = to[0], *q = to[1];
	float inverse[3][3];
	for (int i = 0; i < 3; i++) {
		const int j = (i + 1) % 3, k = (i + 2) % 3;
		inverse[i][0] = getSum(q[j] * last[k], -q[k] * last[j]);
		inverse[i][1] = getSum(p[k] * last[j], -p[j] * last[k]);
		inverse[i][2] = getSum(p[j] * q[k], -p[k] * q[j]);
	}

	const float volume = getSum(p[2] * inverse[2][0], p[1] * inverse[1][0], p[0] * inverse[0][0]);
	Ball result;
	if (fabsf(volume) > kFlat) {
		const double scale = 1.0 / volume;
		float arm[3];
		for (int i = 0; i < 3; i++) {
			double sum = 0;
			for (int j = 0; j < 3; j++)
				sum += (double)halves[j] * (float)(scale * inverse[i][j]);
			arm[i] = sum;
			result.center.setValue(i, (double)a.getValue(i) + arm[i]);
		}

		result.radius = sqrt((double)arm[2] * arm[2] + (double)arm[1] * arm[1] + (double)arm[0] * arm[0]);
	} else {
		const double x = (double)a.x() + b.x() + c.x() + d.x();
		const Vec sum = a + b + c + d;
		result.center = Vec(x * 0.25, sum.y() * 0.25f, sum.z() * 0.25f);
		result.radius = 0;

		for (const Vec *it : { &a, &b, &c, &d }) {
			const Vec arm = *it - result.center;
			const double length = sqrt((double)arm.x() * arm.x() + (double)arm.y() * arm.y() + (double)arm.z() * arm.z());
			if (length > result.radius)
				result.radius = length;
		}
	}

	result.use(getBall(a, b, c), d);
	result.use(getBall(a, b, d), c);
	result.use(getBall(a, c, d), b);
	result.use(getBall(b, c, d), a);

	return result;
}

void PhysicsShape::getSphere(Vec &middle, float &reach) const {
	Common::Array<Vec> points;
	for (auto &it : supports)
		points.push_back(it.point);

	const int count = points.size();
	Ball ball = { Vec(), 0 };
	if (count == 3) {
		ball = getBall(points[0], points[1], points[2]);
	} else if (count == 2) {
		ball = getBall(points[0], points[1]);
	} else if (count == 1) {
		ball.center = points[0];
	} else if (count > 3) {
		uint32 random = 237123;
		for (int i = count - 1; i > 0; i--) {
			random = random * 1664525 + 1013904223;
			SWAP(points[i], points[(random & 0x7fff) % (i + 1)]);
		}

		// Each point which is outside is on the surface of the ball around those before it
		ball = getBall(points[0], points[1], points[2], points[3]);

		for (int i = 4; i < count; i++) {
			if (ball.has(points[i]))
				continue;

			ball = getBall(points[0], points[1], points[2], points[i]);

			for (int j = 3; j < i; j++) {
				if (ball.has(points[j]))
					continue;

				ball = getBall(points[0], points[1], points[j], points[i]);

				for (int k = 2; k < j; k++) {
					if (ball.has(points[k]))
						continue;

					ball = getBall(points[0], points[k], points[j], points[i]);
					for (int l = 1; l < k; l++)
						if (!ball.has(points[l]))
							ball = getBall(points[l], points[k], points[j], points[i]);
				}
			}
		}
	}

	middle = ball.center;
	reach = ball.radius;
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

	Common::Array<HullTriangle> hull;
	const Common::Array<uint> triangles = getHullTriangles(points);
	for (uint i = 0; i < triangles.size(); i += 3) {
		const HullTriangle triangle(points, triangles[i], triangles[i + 1], triangles[i + 2]);
		if (triangle.normal.length() < 0.5f)
			continue;

		float lowest = 0, highest = 0;
		for (auto &it : points) {
			const float height = dot(triangle.normal, it) - triangle.distance;
			lowest = MIN(lowest, height);
			highest = MAX(highest, height);
		}

		if (MAX(-lowest, highest) <= epsilon)
			return false;

		// Three points in a line can have any normal
		if (highest <= epsilon * 2)
			hull.push_back(triangle);
	}

	if (hull.empty())
		return false;

	// Triangles in the same plane are one face
	Common::Array<int> indexes(points.size(), -1);
	for (auto &triangle : hull) {
		bool isKnown = false;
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

bool PhysicsShape::getMassProperties(Vec &centerOfMass, Math::Matrix3 &inertia) const {
	inertia = Math::Matrix3();
	centerOfMass = center;
	if (type == kConcave)
		return false;

	if (type == kSphere) {
		for (int i = 0; i < 3; i++)
			inertia(i, i) = 0.4f * radius * radius;
		return true;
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

	return true;
}

// The integrals over a solid between triangles, by the method of Mirtich: they are turned into
// integrals over the triangles, and those into integrals along the edges of their projections.
// The order of the calculations is the one of Havok, see PhysicsBody::Frame.
struct SolidIntegrals {
	float volume = 0;
	float first[3] = {}, second[3] = {}, mixed[3] = {};	// Of x, x * x, x * y

	void add(const Vec corners[3]);
	void finish();
};

void SolidIntegrals::add(const Vec corners[3]) {
	double from[3], to[3];
	for (int i = 0; i < 3; i++) {
		from[i] = (double)corners[1].getValue(i) - corners[0].getValue(i);
		to[i] = (double)corners[2].getValue(i) - corners[1].getValue(i);
	}

	const float toX = to[0], toY = to[1];
	float normal[3] = {
		(float)(to[2] * from[1] - toY * from[2]),
		(float)(toX * from[2] - to[2] * from[0]),
		(float)(toY * from[0] - toX * from[1])
	};

	const float length = sqrt((double)normal[2] * normal[2] + (double)normal[1] * normal[1] + (double)normal[0] * normal[0]);
	if (length == 0)
		return;

	double exact[3];
	for (int i = 0; i < 3; i++)
		normal[i] = exact[i] = (double)normal[i] / length;
	const float offset = -(exact[0] * corners[0].x()) - exact[1] * corners[0].y() - exact[2] * corners[0].z();

	// The projection along the largest part of the normal
	const float sizes[3] = { fabsf(normal[0]), fabsf(normal[1]), fabsf(normal[2]) };
	const int c = sizes[0] > sizes[1] && sizes[0] > sizes[2] ? 0 : sizes[1] > sizes[2] ? 1 : 2;
	const int a = (c + 1) % 3, b = (a + 1) % 3;
	float p = 0, pa = 0, pb = 0, paa = 0, pab = 0, pbb = 0, paaa = 0, paab = 0, pabb = 0, pbbb = 0;

	for (int i = 0; i < 3; i++) {
		const float a1 = corners[(i + 1) % 3].getValue(a), b1 = corners[(i + 1) % 3].getValue(b);
		const double a0 = corners[i].getValue(a), b0 = corners[i].getValue(b);
		const float stepA = a1 - a0;
		const double stepB = b1 - b0;
		const double a0a0 = a0 * a0, b0b0 = b0 * b0, b1b1 = (double)b1 * b1;
		const float a0Cube = a0a0 * a0, b0Square = b0b0, b0Cube = b0b0 * b0;
		const float a1Square = (double)a1 * a1, b1Square = b1b1, b1Cube = b1b1 * b1;
		const double a2 = a1 + a0, a3 = a2 * a1 + a0a0, b3 = (b1 + b0) * b1 + b0Square;
		const float sumA = a2, sumAA = a3, sumAAA = a3 * a1 + a0Cube;
		const float sumBB = b3, sumBBB = b3 * b1 + b0Cube;
		const double twice = a0 * a1 + a0 * a1;
		const float last = a1Square * 3.0 + twice + a0a0;
		const double start = a0a0 * 3.0 + twice + a1Square;

		p = sumA * stepB + p;
		pa = sumAA * stepB + pa;
		paa = sumAAA * stepB + paa;
		paaa = (a0Cube * a0 + (double)sumAAA * a1) * stepB + paaa;

		pb = (double)sumBB * stepA + pb;
		pbb = (double)sumBBB * stepA + pbb;
		pbbb = (b0Cube * b0 + (double)sumBBB * b1) * stepA + pbbb;
		pab = ((double)last * b1 + start * b0) * stepB + pab;
		paab = (((double)a1Square * a1 * 4.0 + last * a0) * b1 + (start * a1 + a0Cube * 4.0) * b0) * stepB + paab;

		const double b0b0b1 = (double)b0Square * b1, b0b1b1 = b0 * b1Square;
		pabb = ((b0b0b1 * 3.0 + (b0b1b1 + b0b1b1) + b0Cube * 4.0 + b1Cube) * a0
			+ (b0b0b1 + b0b0b1 + b0b1b1 * 3.0 + b1Cube * 4.0 + b0Cube) * a1) * stepA + pabb;
	}

	p *= 0.5f;
	pa *= 1 / 6.0f;
	paa *= 1 / 12.0f;
	paaa *= 1 / 20.0f;
	pb *= -1 / 6.0f;

	pbb *= -1 / 12.0f;
	pbbb *= -1 / 20.0f;
	pab *= 1 / 24.0f;
	paab *= 1 / 60.0f;
	pabb *= -1 / 60.0f;

	const double na = normal[a], nb = normal[b], w = offset;
	const double k = 1.0 / normal[c];
	const float k2 = k * k, k3 = k * k * k;
	const double pw = p * w, linear = pa * na + pb * nb;
	const double nab = na * nb, naa = na * na, nbb = nb * nb;
	const float fa = pa * k, fb = pb * k, fc = -((linear + pw) * k2);
	const float faa = paa * k, fbb = pbb * k;
	const float fcc = ((linear + linear + pw) * w + naa * paa + nbb * pbb + (nab * pab + nab * pab)) * k3;
	const float faaa = paaa * k, fbbb = pbbb * k;
	const float fccc = -((((linear * 3.0 + pw) * w + (nab * pab + nab * pab + naa * paa + nbb * pbb) * 3.0) * w
		+ (nbb * na * pabb + naa * nb * paab) * 3.0 + na * naa * paaa + nb * nbb * pbbb) * (k3 * k));
	const float faab = paab * k, fbbc = -((pabb * na + pbbb * nb + pbb * w) * k2);
	const double mixedLinear = paa * na + pab * nb;
	const float fcca = ((mixedLinear + mixedLinear + pa * w) * w + naa * paaa + nbb * pabb + (nab * paab + nab * paab)) * k3;

	volume = (double)(a == 0 ? fa : b == 0 ? fb : fc) * normal[0] + volume;
	first[a] = faa * na + first[a];
	first[b] = fbb * nb + first[b];
	first[c] = (double)fcc * normal[c] + first[c];

	second[a] = faaa * na + second[a];
	second[b] = fbbb * nb + second[b];
	second[c] = (double)fccc * normal[c] + second[c];
	mixed[a] = faab * na + mixed[a];
	mixed[b] = fbbc * nb + mixed[b];
	mixed[c] = (double)fcca * normal[c] + mixed[c];
}

void SolidIntegrals::finish() {
	for (int i = 0; i < 3; i++) {
		first[i] *= 0.5f;
		second[i] *= 1 / 3.0f;
		mixed[i] *= 0.5f;
	}
}

void PhysicsBody::setHavokMass(const Common::Array<Common::SharedPtr<PhysicsShape>> &shapes, const Common::Array<float> &masses) {
	Common::Array<Vec> centers;
	Common::Array<Math::Matrix3> tensors;
	Vec sum;
	mass = 0;

	for (uint part = 0; part < shapes.size(); part++) {
		const PhysicsShape &it = *shapes[part];
		const float partMass = masses[part];
		Vec middle;
		Math::Matrix3 tensor;
		if (it.type == PhysicsShape::kSphere) {
			const double r = it.radius;
			const float volume = (double)(float)M_PI * 4.0 * r * r * r * (1 / 3.0f);
			const float value = (r * r + r * r) * (float)M_PI * r * r * r * (4 / 15.0f) * (partMass / (double)volume);
			for (int i = 0; i < 3; i++)
				tensor(i, i) = value;
			middle = it.center;
		} else {
			SolidIntegrals solid;
			Vec corners[3];
			for (uint i = 0; i < it.supportTriangles.size(); i++) {
				corners[i % 3] = it.supports[it.supportTriangles[i]].point;
				if (i % 3 == 2)
					solid.add(corners);
			}

			if (it.supportTriangles.empty()) {
				for (auto &face : it.faces) {
					for (uint i = 1; i + 1 < face.vertices.size(); i++) {
						corners[0] = it.vertices[face.vertices[0]];
						corners[1] = it.vertices[face.vertices[i]];
						corners[2] = it.vertices[face.vertices[i + 1]];
						solid.add(corners);
					}
				}
			}

			solid.finish();

			if (solid.volume != 0) {
				const float density = (double)partMass / solid.volume;
				for (int i = 0; i < 3; i++)
					middle.setValue(i, (double)solid.first[i] / solid.volume);

				for (int i = 0; i < 3; i++) {
					const int j = (i + 1) % 3, k = (i + 2) % 3;
					const double x = middle.getValue(i), y = middle.getValue(j), z = middle.getValue(k);
					tensor(i, i) = ((double)solid.second[j] + solid.second[k]) * density;
					tensor(i, i) = tensor(i, i) - (y * y + z * z) * partMass;
					const float product = -((double)solid.mixed[i] * density);
					tensor(i, j) = tensor(j, i) = x * y * partMass + product;
				}
			}
		}

		centers.push_back(middle);
		tensors.push_back(tensor);

		// The last product is not rounded
		const float weightedX = (double)middle.x() * partMass, weightedY = (double)middle.y() * partMass;
		sum = Vec(weightedX + sum.x(), weightedY + sum.y(), (double)middle.z() * partMass + sum.z());
		mass += partMass;
	}

	if (mass == 0)
		return;

	const double inverseMass = 1.0 / mass;
	for (int i = 0; i < 3; i++)
		centerOfMass.setValue(i, inverseMass * sum.getValue(i));

	shapeOrigin = -centerOfMass;
	for (auto &part : parts)
		part->shapeOrigin -= centerOfMass;

	Math::Matrix3 whole;
	for (uint part = 0; part < shapes.size(); part++) {
		const Vec arm = centers[part] - centerOfMass;
		for (int i = 0; i < 3; i++) {
			for (int j = 0; j < 3; j++) {
				double share = (double)arm.getValue(i) * arm.getValue(j);
				if (i == j) {
					const double y = arm.getValue((i + 1) % 3), z = arm.getValue((i + 2) % 3);
					share = -(y * y + z * z);
				}

				const float value = tensors[part](i, j) - share * masses[part];
				whole(i, j) = part ? whole(i, j) + value : value;
			}
		}
	}

	_frame.localInverseInertia = inverted(whole);
	_frame.mass = mass;
	const Math::Matrix3 again = _frame.localInertia = inverted(_frame.localInverseInertia);
	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++)
			inertia(i, j) = inverseMass * again(i, j);

	_hasInertia = true;
	_hasFrame = false;
}

// Bodies

void PhysicsBody::setShape(const Common::SharedPtr<PhysicsShape> &newShape) {
	shape = newShape;
	Math::Matrix3 newInertia;
	shape->getMassProperties(centerOfMass, newInertia);
	setInertia(newInertia);
	_hasWorld = false;
}

void PhysicsBody::setInertia(const Math::Matrix3 &newInertia) {
	inertia = newInertia;
	_hasInertia = _hasFrame = false;
}

void PhysicsBody::shiftCenterOfMass(const Vec &offset) {
	centerOfMass += offset;
	shapeOrigin -= offset;
	for (auto &part : parts)
		part->shapeOrigin -= offset;
	_hasFrame = false;
	keepStart();
}

void PhysicsBody::addPart(const Common::SharedPtr<PhysicsShape> &partShape) {
	PhysicsBodyPtr part(new PhysicsBody());
	part->setShape(partShape);
	parts.push_back(part);
}

void PhysicsBody::addPart(const Common::SharedPtr<PhysicsShape> &partShape, const Math::Quaternion &partRotation, const Vec &partPosition) {
	addPart(partShape);
	PhysicsBody &part = *parts.back();
	part.isPlaced = true;
	part.shapeAxes = getAxes(partRotation);
	part.shapeOrigin = partPosition;
}

bool PhysicsBody::setModel(const W3DWorld &world, const Common::SharedPtr<W3DNode> &node, PhysicsShape::Type type, bool isFlipped, double scale) {
	const int index = W3DWorld::find(world._modelResources, node->resource, node->resourceIndex);
	if (index < 0)
		return false;

	const W3DPose pose = isHavok ? getHavokPose(world, *node) : getPose(world, *node);
	Common::Array<Vec> triangles;
	for (auto &mesh : world._modelResources[index]->meshes) {
		const Common::Array<Vec> positions = node->bonesPlayer.getPositions(mesh);
		for (auto &face : mesh.faces) {
			for (int i = 0; i < 3; i++) {
				const Vec &point = positions[face.vertices[isFlipped ? 2 - i : i]];
				triangles.push_back(scaled(scaled(point, pose.scale), scale));
				triangles.back().z() = (double)point.z() * pose.scale.z() * scale;	// Not rounded in between
			}
		}
	}

	if (triangles.empty())
		return false;

	model = node;
	position = scaled(pose.position, scale);
	rotation = pose.rotation;
	setShape(Common::SharedPtr<PhysicsShape>(new PhysicsShape(type, triangles)));
	return true;
}

void PhysicsBody::setHavokShape(const W3DWorld &world, double scale) {
	const Vec modelScale = getHavokPose(world, *model).scale;
	Common::Array<Vec> points;
	Common::Array<uint> triangles;
	Vec sum;
	for (auto &mesh : world._modelResources[W3DWorld::find(world._modelResources, model->resource, model->resourceIndex)]->meshes) {
		for (auto &face : mesh.faces)
			for (uint vertex : face.vertices)
				triangles.push_back(points.size() + vertex);

		for (auto &it : model->bonesPlayer.getPositions(mesh)) {
			const double z = (double)it.z() * modelScale.z() * scale;	// Not rounded in between
			points.push_back(scaled(scaled(it, modelScale), scale));
			points.back().z() = z;
			sum = Vec(sum.x() + points.back().x(), sum.y() + points.back().y(), sum.z() + z);
		}
	}

	if (shape->type == PhysicsShape::kSphere) {
		const double part = 1.0 / points.size();
		shape->setSphere(points, Vec(part * sum.x(), part * sum.y(), part * sum.z()));
		setShape(shape);
	} else if (parts.empty() && shape->type != PhysicsShape::kConcave) {
		shape->setHavokSupports(points);
	} else {
		(parts.empty() ? shape : parts[0]->shape)->setSupports(points, triangles);
	}
}

void PhysicsBody::updateModel(const W3DWorld &world, double scale) const {
	W3DPose pose = getPose(world, *model);
	pose.position = scaled(position, 1 / scale);
	pose.rotation = rotation;

	Math::Matrix4 toParent;
	if (const W3DNode *parent = world.getParent(*model)) {
		toParent = world.getWorldTransform(*parent);
		if (!toParent.inverse())
			return;
	}

	if (isHavok && toParent == Math::Matrix4()) {
		// In degrees, so there is less left of the angle than in the quaternion
		const double angle = (float)(2 * acos((double)fabsf(rotation.w())));
		const double part = 1 / (sqrt(1 - (double)rotation.w() * rotation.w()) * (rotation.w() < 0 ? -1 : 1));
		Vec axis(0, 0, 1);
		if (angle != 0) {
			axis = Vec(part * rotation.x(), part * rotation.y(), part * rotation.z());
			axis = scaled(axis, 1.0 / (float)sqrt(exactDot(axis, axis)));
		}

		model->transform.setPosition(pose.position);
		LingoValues::setRotation(model->transform, axis, angle * 180.0 / (float)M_PI);
		LingoValues::removeShear(model->transform);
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

void PhysicsBody::keepStart() {
	fromPosition = position;
	fromRotation = rotation;
	fromMassPoint = getMassPoint();
}

void PhysicsBody::moveTo(float part) {
	moved = part;

	if (part == 0) {
		position = fromPosition;
		rotation = fromRotation;
		updateFrame(&fromMassPoint);
	} else {
		const float time = duration * part;
		Vec point;
		for (int i = 0; i < 3; i++)
			point.setValue(i, (double)time * fromLinearVelocity.getValue(i) + fromMassPoint.getValue(i));
		turn(point, fromRotation, fromAngularVelocity, time);
	}

	updateWorld();
}

void PhysicsBody::turn(const Vec &linear, const Vec &angular, float time) {
	turn(getMassPoint() + linear * time, rotation, angular, time);
}

void PhysicsBody::placeMassPoint(const Vec &point) {
	updateFrame(&point);
	if (isHavok)
		position = _frame.position = point - exactRotated(rotation, centerOfMass, true);
	else
		position = exactProduct(_frame.axes, -centerOfMass) + point;	// The frame follows the next time
}

void PhysicsBody::place(const Vec &newPosition, const Math::Quaternion &newRotation) {
	position = newPosition;
	rotation = newRotation;
	_hasFrame = false;	// Also if the position is the same, its center of mass can have another rounding
	placeMassPoint(getMassPoint());	// Which gives the position another rounding
	keepStart();
}

void PhysicsBody::follow(const PhysicsBody &whole) {
	position = whole.position;
	rotation = whole.rotation;
	friction = whole.friction;
	centerOfMass = whole.centerOfMass;
	isHavok = whole.isHavok;

	if (!isPlaced)
		shapeOrigin = whole.shapeOrigin;
	if (!isHavok)
		return;

	_frame = whole.getFrame();
	_frame.mass = mass;
	_hasFrame = true;

	if (isPlaced) {
		const Vec inverse = getInverseOrigin(_frame.axes, _frame.massPoint);
		_frame.origin = exactProduct(_frame.axes, shapeOrigin) + _frame.massPoint;
		_frame.inverseOrigin = exactProduct(transposed(shapeAxes), inverse) + getInverseOrigin(shapeAxes, shapeOrigin);

		const Math::Matrix3 axes = _frame.axes;
		for (int i = 0; i < 3; i++) {
			const Vec axis = exactProduct(axes, Vec(shapeAxes(0, i), shapeAxes(1, i), shapeAxes(2, i)));
			for (int j = 0; j < 3; j++)
				_frame.axes(j, i) = axis.getValue(j);
		}
	}
}

// How a rotation changes, with few multiplications and in the order in which Havok rounds. One of
// its two ways to move bodies rounds once more.
static void getSpin(const Math::Quaternion &rotation, const Vec &angular, bool roundsMore, float *result) {
	const double w = rotation.w(), x = rotation.x(), y = rotation.y(), z = rotation.z();
	const double turnX = angular.x(), turnY = angular.y(), turnZ = angular.z();
	const double a = (turnZ + turnX) * (y + x), c = (z + w) * -turnY;
	const float b = (w - z) * turnY;
	const float sum = c + b + a;
	const float half = ((turnZ - turnX) * (x - y) + sum) * 0.5;
	double second = (z + y) * -turnX;
	if (roundsMore)
		second = (float)second;

	result[0] = half + (x + w) * turnX - sum;
	result[1] = half + second - (float)c;
	result[2] = (w - x) * (turnZ + turnY) + half - b;
	result[3] = (y - z) * (turnZ - turnY) + half - a;
}

void PhysicsBody::turn(const Vec &point, const Math::Quaternion &from, const Vec &angular, float time) {
	float changes[4];
	getSpin(from, angular, false, changes);
	float result[3];
	for (int i = 0; i < 3; i++) {
		const float part = changes[i] * 0.5f;
		result[i] = part * time;
		result[i] += i == 0 ? from.x() : i == 1 ? from.y() : from.z();
	}

	const float resultW = (double)changes[3] * time * 0.5 + from.w();
	const float length = sqrt((double)result[2] * result[2] + (double)result[1] * result[1] + (double)result[0] * result[0] + (double)resultW * resultW);
	const double scale = 1.0 / length;
	rotation = Math::Quaternion(scale * result[0], scale * result[1], scale * result[2], (double)resultW / length);
	placeMassPoint(point);
}

// The operator of the quaternions ignores small differences
static bool isSame(const Math::Quaternion &a, const Math::Quaternion &b) {
	return a.x() == b.x() && a.y() == b.y() && a.z() == b.z() && a.w() == b.w();
}

const PhysicsBody::Frame &PhysicsBody::getFrame() const {
	if (!_hasFrame || !(_frame.position == position) || !isSame(_frame.rotation, rotation) || _frame.mass != mass)
		updateFrame(nullptr);
	return _frame;
}

void PhysicsBody::updateFrame(const Vec *massPoint) const {
	Frame &f = _frame;
	if (!_hasInertia || f.mass != mass) {
		Math::Matrix3 tensor;
		for (int i = 0; i < 3; i++)
			for (int j = 0; j < 3; j++)
				tensor(i, j) = inertia(i, j) * mass;

		f.localInverseInertia = inverted(tensor);
		f.localInertia = tensor;
	}

	_hasInertia = _hasFrame = true;
	f.mass = mass;
	f.position = position;
	f.rotation = rotation;

	const Math::Matrix3 &m = f.axes = getAxes(rotation);
	if (massPoint) {
		f.massPoint = *massPoint;
	} else if (isHavok) {
		const Vec sum = position + centerOfMass, arm = sum - position;
		f.massPoint = sum + (exactRotated(rotation, arm, false) - arm);
	} else {
		f.massPoint = exactProduct(m, centerOfMass) + position;
	}

	f.origin = isHavok ? exactProduct(m, shapeOrigin) + f.massPoint : position;
	const Vec &start = isHavok ? f.massPoint : f.origin;
	f.inverseOrigin = getInverseOrigin(m, start);
	if (isHavok)
		f.inverseOrigin -= shapeOrigin;

	// Which of the products is added last matters if they are nearly 0 together. The first one is
	// not rounded for its own element.
	static const byte last[3][3] = { { 2, 1, 1 }, { 0, 0, 0 }, { 0, 1, 1 } }, lastTurned[3] = { 1, 1, 0 };
	auto sum = [](const double *products, int end) { return products[(end + 1) % 3] + products[(end + 2) % 3] + products[end]; };
	double turned[3][3];
	for (int i = 0; i < 3; i++) {
		for (int j = 0; j < 3; j++) {
			double products[3];
			for (int k = 0; k < 3; k++)
				products[k] = (double)m(i, k) * f.localInverseInertia(k, j);
			turned[i][j] = sum(products, last[i][j]);
		}
	}

	for (int i = 0; i < 3; i++) {
		for (int j = 0; j < 3; j++) {
			double products[3];
			for (int k = 0; k < 3; k++)
				products[k] = (i || j || k ? (float)turned[i][k] : turned[i][k]) * m(j, k);
			f.inverseInertia(i, j) = sum(products, lastTurned[j]);
		}
	}
}

Vec PhysicsBody::turnToWorld(const Vec &vector) const {
	return exactProduct(getFrame().axes, vector);
}

Vec PhysicsBody::turnToLocal(const Vec &vector) const {
	return exactProduct(transposed(getFrame().axes), vector);
}

Vec PhysicsBody::applyLocalInertia(const Vec &vector) const {
	return isFixed || mass == 0 ? Vec() : exactProduct(transposed(getFrame().localInertia), vector);
}

Vec PhysicsBody::applyLocalInverseInertia(const Vec &vector) const {
	return isFixed || mass == 0 ? Vec() : exactProduct(transposed(getFrame().localInverseInertia), vector);
}

Vec PhysicsBody::applyInertia(const Vec &vector, bool isInverse) const {
	if (isFixed || (isInverse && mass == 0))
		return Vec();
	return isInverse ? exactProduct(transposed(getFrame().inverseInertia), vector) : turnToWorld(product(inertia, turnToLocal(vector))) * mass;
}

Vec PhysicsBody::getAngularMomentum() const {
	return applyInertia(angularVelocity, false);
}

void PhysicsBody::setAngularMomentum(const Vec &momentum) {
	// Havok forgets the rotation here
	angularVelocity = isHavok ? applyLocalInverseInertia(momentum) : applyInertia(momentum, true);
}

void PhysicsBody::applyForce(const Vec &push, const Vec &point) {
	force += push;
	torque += exactCross(point - getMassPoint(), push);
}

void PhysicsBody::applyImpulse(const Vec &impulse) {
	if (!isFixed && mass != 0)
		linearVelocity += impulse * (1 / mass);
}

void PhysicsBody::applyImpulse(const Vec &impulse, const Vec &point) {
	applyImpulse(impulse);
	applyAngularImpulse(exactCross(point - getMassPoint(), impulse));
}

void PhysicsBody::applyUnroundedImpulse(const Vec &impulse, const Vec &point) {
	const float inverseMass = 1 / mass;
	const double z = (double)impulse.z() * inverseMass + linearVelocity.z();
	applyImpulse(impulse, point);
	linearVelocity.z() = z;
}

Vec PhysicsBody::getVelocity(const Vec &point) const {
	const Vec middle = getMassPoint(), &w = angularVelocity, &v = linearVelocity;
	const double x = (double)point.x() - middle.x(), y = (double)point.y() - middle.y(), z = (double)point.z() - middle.z();
	const float turnX = z * w.y() - y * w.z(), turnY = x * w.z() - z * w.x();
	return Vec(turnX + v.x(), turnY + v.y(), y * w.x() - x * w.y() + v.z());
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
		normals[i] = turnToWorld(shape->faces[i].normal);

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

PhysicsSpace::PhysicsSpace(PhysicsMethod method) : _method(method) {
	if (method == kPhysicsExplicit)
		_finder.reset(new ContactFinder(*this));
	_areRungeKutta.push_back(false);
}

PhysicsSpace::~PhysicsSpace() {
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
	contact.shapes[0] = a.shape.get();
	contact.shapes[1] = b.shape.get();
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

	const bool isFirst = !a.parts.empty();
	PhysicsBody &whole = isFirst ? a : b, &other = isFirst ? b : a;
	bool needsWhole = whole.parts.empty();
	for (auto &part : whole.parts) {
		// shortcut: if both are concave, the one which moves is convex. Needs a test of two
		// triangles if a movie depends on it.
		if (part->shape->type == PhysicsShape::kConcave && other.shape->type == PhysicsShape::kConcave) {
			needsWhole = true;
			continue;
		}

		part->follow(whole);
		part->updateWorld();
		const uint first = contacts.size();

		if (isFirst)
			collide(*part, other, margin, contacts);
		else
			collide(other, *part, margin, contacts);
		for (uint i = first; i < contacts.size(); i++)
			for (auto &it : contacts[i].bodies)
				if (it == part.get())
					it = &whole;
	}

	if (needsWhole)
		collideShapes(a, b, margin, contacts);
}

void PhysicsSpace::collideShapes(PhysicsBody &a, PhysicsBody &b, float margin, Common::Array<PhysicsContact> &contacts) const {
	const uint first = contacts.size();
	const float fullMargin = margin;

	// Spheres come closer in Havok. Exactly the margin is no contact there.
	if (_method == kPhysicsExplicit)
		margin = (margin - 0.25f * _tolerance * ((a.shape->type == PhysicsShape::kSphere) + (b.shape->type == PhysicsShape::kSphere))) * 0.9999f;

	if (a.shape->type == PhysicsShape::kSphere) {
		collideSphere(a, b, margin, contacts);

		// In Havok a contact is in the middle between the bodies
		if (_method == kPhysicsExplicit)
			for (uint i = first; i < contacts.size(); i++)
				contacts[i].point += contacts[i].normal * (contacts[i].gap * 0.5f);
	} else if (b.shape->type == PhysicsShape::kSphere || a.shape->type == PhysicsShape::kConcave) {
		if (b.shape->type == PhysicsShape::kConcave)
			return;

		collideShapes(b, a, fullMargin, contacts);

		for (uint i = first; i < contacts.size(); i++) {
			SWAP(contacts[i].bodies[0], contacts[i].bodies[1]);
			SWAP(contacts[i].shapes[0], contacts[i].shapes[1]);
			contacts[i].normal = -contacts[i].normal;
		}
	} else if (b.shape->type == PhysicsShape::kConcave) {
		// shortcut: looks at all triangles. Sort them into a tree if a movie has worlds
		// with more than some ten thousand.
		const Polyhedron shape = makePolyhedron(a);
		for (uint i = 0; i < b.faceBounds.size(); i++) {
			const uint start = contacts.size();
			if (overlaps(a.bounds, b.faceBounds[i], margin) && isInFront(b, i, a.getMassPoint()))
				collidePolyhedrons(a, shape, b, makeTriangle(b, i, a.getMassPoint()), margin, _method == kPhysicsExplicit, contacts);
			for (uint j = start; j < contacts.size(); j++)
				contacts[j].triangle = i;
		}
	} else {
		collidePolyhedrons(a, makePolyhedron(a), b, makePolyhedron(b), margin, _method == kPhysicsExplicit, contacts);
	}

	// Director uses the smaller friction in Havok, and the average in Physics, but twice
	// if more than a point touches
	float friction;
	if (_method == kPhysicsExplicit)
		friction = MIN(a.friction, b.friction);
	else
		friction = (a.friction + b.friction) * (contacts.size() == first + 1 ? 0.5f : 1.0f);
	for (uint i = first; i < contacts.size(); i++) {
		contacts[i].friction = MAX(friction, 0.0f);
	}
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

		// In Havok they have to keep their distance, here also spheres the full one
		const int spheres = (body.shape->type == PhysicsShape::kSphere) + (it->shape->type == PhysicsShape::kSphere);
		collide(moved, *it, _method == kPhysicsExplicit ? _tolerance * (1 + 0.25f * spheres) : 0, contacts);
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
		contact.target = -MAX(contact.gap + a.tolerance + b.tolerance, 0.0f) / time;
		const float restitution = (a.restitution + b.restitution) * 0.5f;
		if (restitution > 0 && contact.speed > kBounceSpeed && -contact.speed < contact.target)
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

		const float missing = (-(a.tolerance + b.tolerance) - _contacts[deepest].gap) * kSeparation;
		const float inverseA = a.canMove() && a.mass > 0 ? 1 / a.mass : 0, inverseB = b.canMove() && b.mass > 0 ? 1 / b.mass : 0;
		if (missing <= 0 || inverseA + inverseB == 0)
			continue;

		a.position += _contacts[deepest].normal * (missing * inverseA / (inverseA + inverseB));
		b.position -= _contacts[deepest].normal * (missing * inverseB / (inverseA + inverseB));
	}
}

// Havok calculates an impact with the work which is done while the bodies are pressed
// together and move apart again, and the friction in between. All of this is in the space
// of the contact: the velocities (x and y are along the surface), and the matrix with the
// change of the velocity by an impulse.
namespace {

struct Impact {
	Math::Matrix3 change, inverse;
	float friction;
	float still;		// The speed along the surface from which it may stick
	Vec velocity;
	float work = 0;

	double getSlidingSpeed() const { return sqrt((double)velocity.x() * velocity.x() + (double)velocity.y() * velocity.y()); }
	bool isStuck() const;
	double getChange(int row, double x, double y) const { return change(1, row) * y + change(0, row) * x + change(2, row); }
	void slide(float target, int steps);
	void bounce(float restitution);
};

} // End of anonymous namespace

// Whether the friction is strong enough
bool Impact::isStuck() const {
	const double x = inverse(2, 0), y = inverse(2, 1), limit = (double)friction * inverse(2, 2);
	return limit * limit >= x * x + y * y;
}

// Until the speed along the normal is the target
void Impact::slide(float target, int steps) {
	double normalSpeed = velocity.z();
	const float part = (target - normalSpeed) / steps;
	float stored = normalSpeed;

	for (int i = 0; i < steps; i++) {
		const double speed = getSlidingSpeed();
		if (speed < still) {
			// The rest in one step
			const double energy = (double)target * target - normalSpeed * normalSpeed;
			if (isStuck()) {
				work += energy * inverse(2, 2) * 0.5;
				velocity = Vec();
			} else {
				const float x = -((double)velocity.x() * friction / (speed == 0 ? 1 : speed));
				const double y = -((double)velocity.y() * friction / (speed == 0 ? 1 : speed));
				const float slope = getChange(2, x, y);
				const double missing = target - normalSpeed;
				velocity.x() = getChange(0, x, y) / slope * missing + velocity.x();
				velocity.y() = getChange(1, x, y) / slope * missing + velocity.y();
				work += energy / ((double)slope + slope);
			}

			normalSpeed = target;
			break;
		}

		const float divisor = speed;
		const double x = -((double)velocity.x() * friction / divisor), y = -((double)velocity.y() * friction / divisor);
		const float impulse = part / getChange(2, x, y);
		const float changeX = getChange(0, x, y), changeY = getChange(1, x, y);
		velocity += Vec(changeX, changeY, 0) * impulse;

		work += (float)(impulse * normalSpeed);
		normalSpeed = (double)part + stored;
		stored = normalSpeed;
	}

	velocity.z() = normalSpeed;
}

void Impact::bounce(float restitution) {
	static const int kSteps = 10;
	slide(0, 20);
	const float wanted = -((double)work * restitution * restitution);
	const double square = (change(2, 2) - sqrt((double)change(0, 2) * change(0, 2) + (double)change(1, 2) * change(1, 2)) * friction) * wanted;
	const double target = sqrt(square + square);
	if (!(target > 0.00001f))
		return;

	work = 0;
	slide(target, 5);

	// This was only a guess
	const float part = ((double)wanted - work) * 0.1f;
	for (int i = 0; i < kSteps; i++) {
		const double speed = getSlidingSpeed();
		if (speed < still) {
			const double missing = (double)wanted - work, already = (double)velocity.z() * velocity.z();
			if (isStuck()) {
				velocity = Vec(0, 0, sqrt(missing * (2.0 / inverse(2, 2)) + already));
				return;
			}

			const float x = -((double)velocity.x() * friction / speed), y = -((double)velocity.y() * friction / speed);
			auto along = [&](int column) { return (double)change(0, column) * x + (double)change(1, column) * y + change(2, column); };
			const double slope = along(2);
			const double end = sqrt(slope * missing * 2 + already);
			const float gained = end - velocity.z();
			const float impulse = gained / slope;

			// The Xtra stores what belongs to y in x, and does not change y
			velocity.x() = along(1) * impulse;
			velocity.z() = end;
			return;
		}

		const float x = -((double)velocity.x() * friction / speed), y = -((double)velocity.y() * friction / speed);
		const float impulse = part / velocity.z();
		Math::Matrix3 changes;
		for (int row = 0; row < 3; row++)
			for (int column = 0; column < 3; column++)
				changes(row, column) = change(column, row) * impulse;

		velocity += exactProduct(changes, Vec(x, y, 1));
		work += part;
	}
}

// The speeds of contacts which are as fast as they should be, in meters per second
static const float kNoImpact = 0.001f;
static const float kStillSpeed = 0.1f;

static Vec exactNormalized(const Vec &v) {
	const double length = sqrt(exactDot(v, v));
	return length > 0 ? Vec(v.x() * (1 / length), v.y() * (1 / length), v.z() * (1 / length)) : v;
}

// How the first body moves for the second one
static Vec getContactVelocity(const PhysicsContact &contact) {
	Vec velocity;
	for (int i = 0; i < 2; i++) {
		const PhysicsBody &body = *contact.bodies[i];
		if (body.isFixed)
			continue;

		const Vec speed = body.getVelocity(contact.point);
		velocity = i ? velocity - speed : speed;
	}

	return velocity;
}

// How much an impulse of 1 changes the velocity of a point of the body
static Math::Matrix3 getChange(const PhysicsBody &body, const Vec &point) {
	const Vec arm = point - body.getMassPoint();
	Math::Matrix3 result, across;
	across(0, 1) = -arm.z();
	across(0, 2) = arm.y();
	across(1, 0) = arm.z();
	across(1, 2) = -arm.x();
	across(2, 0) = -arm.y();
	across(2, 1) = arm.x();
	across(0, 0) = across(1, 1) = across(2, 2) = 0;

	const Math::Matrix3 turned = exactProduct(across, exactProduct(body.getInverseInertia(), across));
	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++)
			result(i, j) = (i == j ? 1 / body.mass : 0) - turned(i, j);

	return result;
}

void PhysicsSpace::bounce() {
	static const uint kMaxImpacts = 400, kMaxBounces = 101;
	const double distance = (double)_tolerance * 0.9f;
	uint checked = 0, impacts = 0;
	for (uint index = 0; checked < _contacts.size() && impacts < kMaxImpacts; index = (index + 1) % _contacts.size()) {
		PhysicsContact &contact = _contacts[index];
		PhysicsBody *const *bodies = contact.bodies;

		const Vec &normal = contact.normal;
		const Vec velocity = getContactVelocity(contact);
		const bool isMovable[2] = { !bodies[0]->isFixed && !bodies[0]->isPinned, !bodies[1]->isFixed && !bodies[1]->isPinned };
		if ((!isMovable[0] && !isMovable[1]) || exactDot(velocity, normal) >= -kNoImpact) {
			checked++;
			continue;
		}

		checked = 0;
		impacts++;

		const Vec second = exactNormalized(exactCross(normal, fabsf(normal.x()) < 0.57f ? Vec(1, 0, 0) : Vec(0, 1, 0)));
		const Vec axes[3] = { exactNormalized(exactCross(second, normal)), second, normal };
		Math::Matrix3 toWorld;
		for (int column = 0; column < 3; column++)
			for (int row = 0; row < 3; row++)
				toWorld(row, column) = axes[column].getValue(row);

		const Math::Matrix3 toContact = transposed(toWorld);
		Impact impact;
		bool hasChange = false;
		for (int i = 0; i < 2; i++) {
			if (!isMovable[i])
				continue;

			const Math::Matrix3 change = exactProduct(toContact, exactProduct(getChange(*bodies[i], contact.point), toWorld));
			for (int row = 0; row < 3; row++)
				for (int column = 0; column < 3; column++)
					impact.change(row, column) = hasChange ? impact.change(row, column) + change(row, column) : change(row, column);

			hasChange = true;
		}

		impact.inverse = inverted(impact.change, true);
		impact.friction = contact.friction;
		impact.still = kStillSpeed;
		const Vec before = exactProduct(toContact, velocity);
		impact.velocity = before;

		Vec wanted;
		if (impacts > kMaxBounces) {
			wanted = Vec(-((double)before.x() * contact.friction), -((double)before.y() * contact.friction), -before.z());
		} else {
			impact.bounce(bodies[0]->restitution * bodies[1]->restitution);
			wanted = impact.velocity - before;
		}

		const Vec impulse = exactProduct(transposed(impact.inverse), wanted), sum = exactProduct(toWorld, impulse);
		for (int i = 0; i < 2; i++)
			if (isMovable[i])
				bodies[i]->applyImpulse(i ? -sum : sum, contact.point);

		// If they are too close, they are also pushed apart. Without a restitution the rounding of
		// the speed decides about it, as in Director.
		const float close = distance > 0 ? (distance - contact.gap) / distance : 0;
		if (close > 0 && close < 1 && exactDot(getContactVelocity(contact), normal) > 0) {
			const double speed = (double)_tolerance * 10 * close * close;
			const Vec push(speed * normal.x(), speed * normal.y(), speed * normal.z());
			for (int i = 0; i < 2; i++)
				if (isMovable[i])
					bodies[i]->applyUnroundedImpulse(push * (i ? -bodies[i]->mass : bodies[i]->mass), contact.point);
		}

		contact.impulse += impulse.z();
	}

	for (auto &contact : _contacts)
		contact.speed = fabsf(dot(getContactVelocity(contact), contact.normal));
}

void PhysicsSpace::removeContacts(const PhysicsBody &body) {
	_contacts.clear();
	if (_finder)
		_finder->remove(body);
}

PhysicsBody::Bounds PhysicsSpace::getBounds(const PhysicsBody &body) const {
	return _finder->getBounds(body);
}

void PhysicsSpace::updateActivity() {
	_finder->updateActivity();
}

// The bodies have lost their forces when they moved
void PhysicsSpace::addForces(uint collection, float time) {
	for (auto &body : _bodies)
		if (body->collection == collection && body->isMoving && body->isActive)
			body->force += _gravity * body->mass;
	applyActions(collection, time);
}

void PhysicsSpace::moveBodies(uint collection, float time) {
	for (auto &body : _bodies) {
		if (body->collection != collection || !body->isMoving)
			continue;

		body->turn(body->linearVelocity, body->angularVelocity, time);
		if (body->mass != 0)
			body->linearVelocity += body->force * time * (1 / body->mass);

		// The Xtra does not turn the torque into the space of the body
		body->angularVelocity += body->applyLocalInverseInertia(body->torque) * time;
		body->force = body->torque = Vec();
	}
}

void PhysicsBody::getState(float *state) const {
	const Vec momentum = linearVelocity * mass, turning = applyLocalInertia(angularVelocity);
	for (int i = 0; i < 3; i++) {
		state[i] = _frame.massPoint.getValue(i);
		state[7 + i] = momentum.getValue(i);
		state[10 + i] = turning.getValue(i);
	}

	state[3] = rotation.x();
	state[4] = rotation.y();
	state[5] = rotation.z();
	state[6] = rotation.w();
}

void PhysicsBody::setState(const float *state) {
	const double x = state[3], y = state[4], z = state[5], w = state[6];
	const float length = sqrt(sumProducts(z, z, y, y, x, x) + w * w);
	const double scale = 1.0 / length;
	rotation = Math::Quaternion(scale * x, scale * y, scale * z, w / length);
	placeMassPoint(Vec(state[0], state[1], state[2]));
	linearVelocity = Vec(state[7], state[8], state[9]) * (1 / mass);

	// Havok forgets to rotate the inertia
	angularVelocity = exactProduct(transposed(_frame.localInverseInertia), Vec(state[10], state[11], state[12]));
	force = torque = Vec();
}

void PhysicsBody::getStateChange(float *change) const {
	getSpin(rotation, angularVelocity, true, change + 3);
	for (int i = 0; i < 4; i++)
		change[3 + i] *= 0.5f;
	for (int i = 0; i < 3; i++) {
		change[i] = linearVelocity.getValue(i);
		change[7 + i] = force.getValue(i);
		change[10 + i] = torque.getValue(i);
	}
}

// The method of Runge and Kutta: looks at the forces of four places. Here a pinned body never moves.
void PhysicsSpace::moveBodiesExactly(uint collection, float time) {
	struct Move {
		PhysicsBody *body;
		float start[PhysicsBody::kStateSize], changes[4][PhysicsBody::kStateSize];
	};

	Common::Array<Move> moves;
	bool isAsleep = true;
	for (auto &body : _bodies) {
		if (body->collection != collection || !body->isMoving)
			continue;

		isAsleep = false;
		if (body->isPinned || body->mass == 0)
			continue;

		Move move;
		move.body = body.get();
		body->getState(move.start);
		body->getStateChange(move.changes[0]);
		moves.push_back(move);
	}

	if (isAsleep)
		return;	// Without looking at the forces, the handlers of the steps notice it

	const float times[3] = { time * 0.5f, time * 0.5f, time }, third = time * 0.33333334f;
	float state[PhysicsBody::kStateSize];
	for (int step = 0; step < 3; step++) {
		for (auto &move : moves) {
			for (int i = 0; i < PhysicsBody::kStateSize; i++)
				state[i] = (double)move.changes[step][i] * times[step] + move.start[i];
			move.body->setState(state);
		}

		addForces(collection, times[step]);
		for (auto &move : moves)
			move.body->getStateChange(move.changes[step + 1]);
	}

	for (auto &move : moves) {
		for (int i = 0; i < PhysicsBody::kStateSize; i++) {
			const double outer = ((double)move.changes[3][i] + move.changes[0][i]) * 0.5;
			const double sum = (outer + move.changes[1][i] + move.changes[2][i]) * third;
			state[i] = sum + move.start[i];
		}

		move.body->setState(state);
	}
}

void PhysicsSpace::stepExplicit(float time) {
	_finder->updateActivity();

	for (auto &body : _bodies) {
		body->isMoving = !body->isFixed && body->isActive;

		// One which is asleep keeps its last movement. It goes back along that one if it is woken up
		// by a body which overlaps it.
		if (!body->isMoving)
			continue;

		body->keepStart();
		body->fromLinearVelocity = body->linearVelocity;
		body->fromAngularVelocity = body->angularVelocity;
		body->duration = time;
		body->moved = 1;
	}

	for (uint i = 0; i < _areRungeKutta.size(); i++) {
		if (_areRungeKutta[i])
			moveBodiesExactly(i, time);
		else
			moveBodies(i, time);
	}

	_finder->updateActivity();
	_finder->find(_contacts);

	// The actions see the bodies where they touch
	for (uint i = 0; i < _areRungeKutta.size(); i++)
		addForces(i, time);
	bounce();
}

void PhysicsSpace::step(float time) {
	if (time <= 0)
		return;

	if (_method == kPhysicsExplicit) {
		stepExplicit(time);
		return;
	}

	for (auto &body : _bodies) {
		if (!body->canMove() || !body->isActive)
			continue;

		const Vec acceleration = body->mass != 0 ? _gravity + body->force * (1 / body->mass) : _gravity;
		body->linearVelocity = (body->linearVelocity + acceleration * time) * (1 - time * body->linearDamping);
		body->angularVelocity = (body->angularVelocity + body->applyInertia(body->torque, true) * time) * (1 - time * body->angularDamping);
	}

	_contacts.clear();
	for (auto &body : _bodies)
		body->updateWorld();

	for (uint i = 0; i < _bodies.size(); i++) {
		for (uint j = i + 1; j < _bodies.size(); j++) {
			PhysicsBody &a = *_bodies[i], &b = *_bodies[j];
			const bool isActiveA = a.canMove() && a.isActive, isActiveB = b.canMove() && b.isActive;
			if ((!isActiveA && !isActiveB) || !canCollide(a, b))
				continue;

			const uint first = _contacts.size();
			collide(a, b, 0, _contacts);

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

	for (auto &body : _bodies)
		if (body->canMove() && body->isActive)
			body->turn(body->linearVelocity, body->angularVelocity, time);
	applyForces(time);

	for (auto &body : _bodies) {
		if (body->canMove() && body->isActive && isResting(*body, time)) {
			body->isActive = false;
			body->stop();
		}
	}
}

} // End of namespace Director
