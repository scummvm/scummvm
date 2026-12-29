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

#include "director/w3d/w3dcontacts.h"

namespace Director {

typedef Math::Vector3d Vec;

static const float kTouching = 0.00001f;

static double dot(const Vec &a, const Vec &b) {
	return (double)a.x() * b.x() + (double)a.y() * b.y() + (double)a.z() * b.z();
}

// Returns the length, the rounding is the one of the Xtra
static float normalize(Vec &v) {
	const double length = sqrt(dot(v, v)), scale = length > 0 ? 1 / length : 0;
	v = Vec(v.x() * scale, v.y() * scale, v.z() * scale);
	return length;
}

static bool canMove(const PhysicsBody &body) {
	return !body.isFixed && !body.isPinned;
}

// The method of Gilbert, Johnson and Keerthi: the closest points of two convex shapes belong to
// the point of their difference which is the closest one to the origin
namespace {

struct Simplex {
	struct Corner {
		Vec difference;
		Vec points[2];	// In the spaces of the bodies, the ones of a sphere in the world
		uint ids[2];
		uint place;		// Where the point of a sphere is stored
		float weight;
	};
	Corner corners[4];
	uint count = 0;

	// Keeps the part which is the closest one to the origin. Returns false if it is inside.
	bool reduce();
	Vec getClosest() const;

private:
	bool isInside() const;
	void keep(uint set, uint placesSet, const double *weights);
};

struct Side {
	const PhysicsBody &body;
	const PhysicsShape &shape;
	uint last;

	Side(const PhysicsBody &b, const PhysicsShape &s) : body(b), shape(s), last(s.firstSupport) {}
	// The point which is the farthest one along the direction. Returns where it is in the world.
	Vec getFarthest(const Vec &direction, Simplex::Corner &corner, int side);
};

} // End of anonymous namespace

// Where the corners are if the ones of the set come first
static void getPlaces(uint set, uint size, uint *places) {
	for (uint i = 0; i < 4; i++)
		places[i] = i;

	for (uint i = 0, next = size; i < size; i++) {
		if (set & (1 << i))
			continue;
		while (!(set & (1 << next)))
			next++;
		SWAP(places[i], places[next++]);
	}
}

void Simplex::keep(uint set, uint placesSet, const double *weights) {
	const Corner old[4] = { corners[0], corners[1], corners[2], corners[3] };
	uint size = 0, places[4], setPlaces[4];
	for (uint i = 0; i < 4; i++)
		size += (set >> i) & 1;
	getPlaces(set, size, setPlaces);
	uint placesSize = 0;
	for (uint i = 0; i < 4; i++)
		placesSize += (placesSet >> i) & 1;

	getPlaces(placesSet, placesSize, places);
	for (uint i = 0; i < 4; i++)
		corners[i] = old[places[i]];
	for (uint i = 0; i < size; i++)
		corners[i].weight = weights[setPlaces[i]];
	count = size;
}

bool Simplex::isInside() const {
	static const byte faces[4][4] = { { 1, 2, 0, 0 }, { 2, 3, 0, 0 }, { 3, 1, 0, 0 }, { 3, 2, 1, 2 } };
	uint positive = 0;
	for (int i = 0; i < 4; i++) {
		double edges[2][3];
		for (int j = 0; j < 2; j++)
			for (int k = 0; k < 3; k++)
				edges[j][k] = (double)corners[faces[i][j]].difference.getValue(k) - corners[faces[i][2]].difference.getValue(k);

		const float x = edges[0][1] * edges[1][2] - edges[0][2] * edges[1][1];
		const float y = edges[0][2] * edges[1][0] - edges[0][0] * edges[1][2];
		double z = edges[0][0] * edges[1][1] - edges[0][1] * edges[1][0];
		if (i > 0)
			z = (float)z;

		const Vec &corner = corners[faces[i][3]].difference;
		if ((double)x * corner.x() + (double)y * corner.y() + z * corner.z() > 0)
			positive++;
	}

	return positive == 0 || positive == 4;
}

// If two sides are parallel, only the rounding decides which corners are used. So everything here
// is stored as a float where the Xtra does it, and calculated as a double in between.
bool Simplex::reduce() {
	static const byte sets[] = { 1, 2, 4, 8, 3, 5, 9, 6, 10, 12, 7, 11, 13, 14 };
	static const float kOutside = 0.00001f;
	if (count == 1) {
		corners[0].weight = 1;
		return true;
	}

	if (count == 2) {
		const Vec &a = corners[0].difference, &b = corners[1].difference;
		const float second = dot(a - b, a);
		const double first = dot(b - a, b);
		if (second <= kOutside || first <= kOutside) {
			static const double whole[4] = { 1, 1, 0, 0 };
			const uint set = second <= kOutside ? 1 : 2;
			keep(set, set, whole);
		} else {
			corners[0].weight = first / (second + first);
			corners[1].weight = second / (second + first);
		}

		return true;
	}

	// The weights of the corners for each set of them
	float weights[16][4] = {};
	for (uint i = 0; i < count; i++)
		weights[1 << i][i] = 1;

	for (uint set = 1; set < (1u << count); set++) {
		uint members[4], size = 0;
		for (uint i = 0; i < count; i++)
			if (set & (1 << i))
				members[size++] = i;

		const uint lowest = members[0];
		for (uint j = 0; j < count; j++) {
			if (set & (1 << j))
				continue;

			const Vec edge = corners[lowest].difference - corners[j].difference;
			double sum = size == 1 ? dot(edge, corners[lowest].difference) : (double)weights[set][lowest] * weights[(1 << lowest) | (1 << j)][j];
			if (size == 2)
				sum = (float)sum;

			for (uint i = 1; i < size; i++) {
				double product = dot(edge, corners[members[i]].difference);
				if (size == 3)
					product = (float)product;
				sum += product * weights[set][members[i]];
			}

			weights[set | (1 << j)][j] = sum;
		}
	}

	// Because of the rounding there can be no closest set, then the best one of the others is used.
	// The Xtra forgets to put the corners 0 and 1 back to their places for it.
	uint best = count == 3 ? 4 : 0, places = best;
	double bestWeights[4] = { 0, 0, 1, 0 };
	float shortest = std::numeric_limits<float>::max();
	for (byte set : sets) {
		if (set >= (1 << count))
			continue;

		bool isValid = true, isClosest = true;
		uint members[3], size = 0;
		double sum = 0;
		for (uint i = 0; i < count; i++) {
			if (set & (1 << i)) {
				members[size++] = i;
				isValid &= weights[set][i] > 0;
				sum += weights[set][i];
				if (count == 4)
					sum = (float)sum;
			} else {
				isClosest &= weights[set | (1 << i)][i] <= kOutside;
			}
		}

		if (!isValid)
			continue;
		if (size == 2)
			sum = (float)sum;

		double parts[4] = {};
		for (uint i = 0; i < size; i++)
			parts[members[i]] = weights[set][members[i]] / sum;
		if (isClosest) {
			keep(set, set, parts);
			return true;
		}

		if (count == 3 && size == 1)
			continue;

		if (count == 4) {
			double length;
			const Vec &a = corners[members[0]].difference;
			if (size == 1) {
				length = dot(a, a);
			} else {
				const uint second = members[1], third = members[2];
				const Vec &b = corners[second].difference;
				const double first = parts[members[0]], part = parts[second];
				const float stored = part;
				double x, y, z;
				if (size == 2) {
					const double other = set == 6 || set == 10 ? part : stored;
					x = part * b.x() + first * a.x();
					y = (double)(float)(first * a.y()) + (float)(other * b.y());
					z = (double)(float)(first * a.z()) + (float)(other * b.z());
				} else {
					const Vec &c = corners[third].difference;
					const float last = parts[third];
					x = parts[third] * c.x() + (double)stored * b.x() + first * a.x();
					const float sumY = (double)(float)(first * a.y()) + stored * b.y(), sumZ = (double)(float)(first * a.z()) + stored * b.z();
					y = (double)sumY + last * c.y();
					z = (double)sumZ + last * c.z();
				}

				length = x * x + y * y + z * z;
			}

			if (!(length < shortest))
				continue;

			shortest = length;
		}

		best = set;
		if (set != 3)
			places = set;
		for (uint i = 0; i < 4; i++)
			bestWeights[i] = parts[i];
	}

	if (count == 4 && isInside())
		return false;

	keep(best, places, bestWeights);

	return true;
}

Vec Simplex::getClosest() const {
	Vec result;
	for (int i = count - 1; i >= 0; i--)
		result += corners[i].difference * corners[i].weight;
	return result;
}

Vec Side::getFarthest(const Vec &direction, Simplex::Corner &corner, int side) {
	if (shape.type == PhysicsShape::kSphere) {
		const Vec center = body.toWorld(shape.center);
		const double x = direction.x(), y = direction.y(), z = direction.z();
		const double squares = z * z + y * y, length = sqrt(squares + x * x), part = length > 0 ? 1 / length : 1;
		const float middle = y * part;
		const Vec offset(x * part * shape.radius, (double)middle * shape.radius, z * part * shape.radius);
		const Vec result = center + offset;
		corner.points[side] = result;
		corner.ids[side] = last++;
		return result;
	}

	if (shape.type == PhysicsShape::kConcave) {
		// The corners of one triangle, or all of a mesh above a plane
		const Vec local = body.turnToLocal(direction);
		last = shape.supports.size() - 1;

		float height = dot(local, shape.supports[last].point);
		for (int i = last - 1; i >= 0; i--) {
			const double nextHeight = dot(local, shape.supports[i].point);
			if (nextHeight > height) {
				height = nextHeight;
				last = i;
			}
		}

		corner.points[side] = shape.supports[last].point;
		corner.ids[side] = last;
		return body.toWorld(corner.points[side]);
	}

	const Vec local = body.turnToLocal(direction);
	float height = dot(local, shape.supports[last].point);
	for (bool isBetter = true; isBetter;) {
		isBetter = false;

		// The list stays the one of the corner where it has started
		for (uint next : shape.supports[last].neighbors) {
			const float nextHeight = dot(local, shape.supports[next].point);
			if (nextHeight > height) {
				height = nextHeight;
				last = next;
				isBetter = true;
			}
		}
	}

	corner.points[side] = shape.supports[last].point;
	corner.ids[side] = last;

	return body.toWorld(shape.supports[last].point);
}

ContactFinder::Closest ContactFinder::findClosest(const PhysicsBody &a, const PhysicsShape &shapeA, uint &first, const PhysicsBody &b, const PhysicsShape &shapeB) const {
	static const float kSame = 0.000001f;
	const bool isSphere = shapeA.type == PhysicsShape::kSphere;
	Closest result;
	result.isOverlapped = false;
	result.isCorner = false;

	if (shapeB.type == PhysicsShape::kPlane) {
		result.normal = b.turnToWorld(shapeB.planeNormal);
		Simplex::Corner corner;
		Side side(a, shapeA);
		const Vec point = side.getFarthest(-result.normal, corner, 0);
		result.points[0] = isSphere ? a.toLocal(point) : corner.points[0];
		result.gap = dot(b.toLocal(point), shapeB.planeNormal) - shapeB.planeDistance;
		result.isOverlapped = result.gap < 0;
		result.middle = point - result.normal * (result.gap * 0.5f);
		return result;
	}

	if (isSphere && shapeB.type == PhysicsShape::kSphere) {
		const Vec center = b.toWorld(shapeB.center), offset = a.toWorld(shapeA.center) - center;
		const float distance = sqrt(dot(offset, offset));
		const double scale = distance > 0 ? 1.0 / distance : 0;
		result.normal = Vec(offset.x() * scale, offset.y() * scale, offset.z() * scale);
		result.gap = distance - (shapeA.radius + shapeB.radius);
		result.isOverlapped = result.gap < 0;

		const double part = result.gap * 0.5 + shapeB.radius;
		result.middle = center + Vec(result.normal.x() * part, result.normal.y() * part, 0);
		const double height = result.normal.z() * part;	// Not rounded in between
		result.middle.z() = height + center.z();
		return result;
	}

	Side sides[2] = { Side(a, shapeA), Side(b, shapeB) };
	sides[0].last = first;
	Simplex simplex;

	// The Xtra does not look whether a corner which is still used has its point in this place.
	// It gets the new one then, which is more exact.
	Vec spherePoints[4];
	auto add = [&](const Vec &direction) {
		Simplex::Corner &corner = simplex.corners[simplex.count];
		const Vec point = sides[0].getFarthest(-direction, corner, 0);
		corner.difference = point - sides[1].getFarthest(direction, corner, 1);
		corner.place = simplex.count;
		spherePoints[corner.place] = corner.points[0];
		simplex.count++;
	};

	Vec closest;
	add(a.toWorld(shapeA.searchOrigin) - b.toWorld(shapeB.searchOrigin));

	for (float distance = std::numeric_limits<float>::max(); ; ) {
		if (!simplex.reduce()) {
			result.isOverlapped = true;
			return result;
		}

		closest = simplex.getClosest();
		const Vec turned(closest.z(), closest.y(), closest.x());	// The order of the sum decides about the last bit
		const float length = sqrt(dot(turned, turned));
		result.gap = distance;
		if (length >= distance)
			break;

		if (!(length >= kTouching)) {	// Also if it is NAN
			result.isOverlapped = true;
			return result;
		}

		distance = length;
		add(closest);

		if (isSphere) {
			bool isKnown = false;
			for (uint i = 0; i + 1 < simplex.count; i++) {
				const Vec offset = simplex.corners[simplex.count - 1].difference - simplex.corners[i].difference;
				isKnown |= dot(offset, offset) < kSame;
			}

			if (isKnown) {
				simplex.count--;	// The gap stays the one before
				break;
			}
		}
	}

	first = sides[0].last;
	const double scale = 1.0 / (float)sqrt(dot(closest, closest));
	result.normal = Vec(closest.x() * scale, closest.y() * scale, closest.z() * scale);

	for (int side = 0; side < 2; side++) {
		result.points[side] = Vec();
		for (int i = simplex.count - 1; i >= 0; i--) {
			const Simplex::Corner &corner = simplex.corners[i];
			result.points[side] += (isSphere && side == 0 ? spherePoints[corner.place] : corner.points[side]) * corner.weight;
		}
	}

	result.middle = (isSphere ? result.points[0] : a.toWorld(result.points[0])) - result.normal * (result.gap * 0.5f);

	for (uint i = 0; i < simplex.count; i++)
		if (Common::find(result.corners.begin(), result.corners.end(), simplex.corners[i].ids[1]) == result.corners.end())
			result.corners.push_back(simplex.corners[i].ids[1]);

	// Whether it is not between a corner and a side, or two edges. Such ones are not kept.
	bool isSame[2], isDifferent[2];
	for (int side = 0; side < 2; side++) {
		const uint i = simplex.corners[0].ids[side], j = simplex.corners[1].ids[side], k = simplex.corners[2].ids[side];
		isSame[side] = i == j && (simplex.count < 3 || i == k);
		isDifferent[side] = i != j && i != k && j != k;
	}

	if (simplex.count == 2)
		result.isCorner = isSame[0] && isSame[1];
	else if (simplex.count == 3)
		result.isCorner = !isSame[0] && !isSame[1] && (isDifferent[0] || isDifferent[1]);
	else
		result.isCorner = true;

	return result;
}

// The triangles of a mesh

// The volume of the box around the points, along the main axes of the area between them
static double getBoxSize(const Common::Array<Vec> &corners) {
	double spread[3][3] = {}, mean[3] = {}, sum = 0;
	for (uint i = 0; i + 2 < corners.size(); i += 3) {
		const Vec *points = &corners[i];
		const double area = Vec::crossProduct(points[1] - points[0], points[2] - points[0]).length() * 0.5;
		sum += area;

		for (int j = 0; j < 3; j++) {
			const double middle = (points[0].getValue(j) + points[1].getValue(j) + points[2].getValue(j)) / 3;
			mean[j] += middle * area;

			for (int k = 0; k < 3; k++) {
				double products = (points[0].getValue(j) + points[1].getValue(j) + points[2].getValue(j)) * (points[0].getValue(k) + points[1].getValue(k) + points[2].getValue(k));
				for (int corner = 0; corner < 3; corner++)
					products += points[corner].getValue(j) * points[corner].getValue(k);
				spread[j][k] += products * area / 12;
			}
		}
	}

	if (sum <= 0)
		return 0;
	for (int j = 0; j < 3; j++)
		for (int k = 0; k < 3; k++)
			spread[j][k] -= mean[j] * mean[k] / sum;

	// The method of Jacobi: turn the axes until each one is a main axis
	double axes[3][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
	const double enough = (spread[0][0] + spread[1][1] + spread[2][2]) * 1e-9;

	for (int round = 0; round < 60; round++) {
		int p = 0, q = 1;
		if (fabs(spread[0][2]) > fabs(spread[p][q]))
			q = 2;
		if (fabs(spread[1][2]) > fabs(spread[p][q])) {
			p = 1;
			q = 2;
		}

		if (fabs(spread[p][q]) <= enough)
			break;

		const double angle = 0.5 * atan2(2 * spread[p][q], spread[q][q] - spread[p][p]);
		const double c = cos(angle), s = sin(angle);
		for (int i = 0; i < 3; i++) {
			const double a = spread[i][p], b = spread[i][q];
			spread[i][p] = c * a - s * b;
			spread[i][q] = s * a + c * b;
		}

		for (int i = 0; i < 3; i++) {
			const double a = spread[p][i], b = spread[q][i];
			spread[p][i] = c * a - s * b;
			spread[q][i] = s * a + c * b;
			const double x = axes[p][i], y = axes[q][i];
			axes[p][i] = c * x - s * y;
			axes[q][i] = s * x + c * y;
		}
	}

	double size = 1;
	for (auto &axis : axes) {
		double low = 0, high = 0;
		for (uint i = 0; i < corners.size(); i++) {
			const double place = axis[0] * corners[i].x() + axis[1] * corners[i].y() + axis[2] * corners[i].z();
			low = i == 0 ? place : MIN(low, place);
			high = i == 0 ? place : MAX(high, place);
		}

		size *= high - low;
	}

	return size;
}

int ContactFinder::Tree::add(const PhysicsShape &shape, const Common::Array<Vec> &centers, const Common::Array<uint> &triangles, bool isWorld) {
	Node node;
	Common::Array<Vec> corners;
	PhysicsBody::Bounds bounds;
	for (uint triangle : triangles) {
		for (int i = 0; i < 3; i++) {
			const Vec &point = shape.supports[shape.supportTriangles[triangle * 3 + i]].point;
			corners.push_back(point);

			for (int j = 0; j < 3; j++) {
				const float value = point.getValue(j);
				if (corners.size() == 1 || value < bounds.low.getValue(j))
					bounds.low.setValue(j, value);
				if (corners.size() == 1 || value > bounds.high.getValue(j))
					bounds.high.setValue(j, value);
			}
		}
	}

	node.center = (bounds.low + bounds.high) * 0.5f;
	for (auto &it : corners)
		node.reach = MAX(node.reach, (it - node.center).length());

	const uint index = nodes.size();
	if (triangles.size() == 1) {
		node.triangle = triangles[0];
		nodes.push_back(node);
		return index;
	}

	node.size = getBoxSize(corners);
	nodes.push_back(node);

	// A box with a square side has the same spread along two axes. Only the rounding decides then,
	// so it has to be the one of the Xtra, which is not the same for both trees.
	float mean[3] = {}, squares[3] = {}, spread[3];
	auto getSquare = [isWorld](float value, int i) {
		const double square = (double)value * value;
		return i == 0 && !isWorld ? square : (double)(float)square;
	};

	for (uint triangle : triangles) {
		for (int i = 0; i < 3; i++) {
			const float value = centers[triangle].getValue(i);
			mean[i] += value;
			squares[i] = squares[i] + getSquare(value, i);
		}
	}

	const double share = 1.0 / triangles.size();
	for (int i = 0; i < 3; i++) {
		mean[i] = share * mean[i];
		const double square = share * squares[i];
		spread[i] = (i == 2 && !isWorld ? square : (double)(float)square) - getSquare(mean[i], i);
	}

	int axis = 2;
	if (spread[1] < spread[0] && spread[2] < spread[0])
		axis = 0;
	else if (spread[0] < spread[1] && spread[2] < spread[1])
		axis = 1;

	Common::Array<uint> parts[2];
	for (uint triangle : triangles)
		parts[centers[triangle].getValue(axis) >= mean[axis] ? 1 : 0].push_back(triangle);

	for (int i = 0; i < 2; i++) {
		if (parts[i].empty()) {
			parts[i].push_back(parts[1 - i].back());
			parts[1 - i].pop_back();
		}
	}

	for (int i = 0; i < 2; i++) {
		const int child = add(shape, centers, parts[i], isWorld);
		nodes[index].children[i] = child;
	}

	return index;
}

void ContactFinder::Tree::find(const Vec &center, float reach, Common::Array<uint> &triangles, int node) const {
	if (nodes.empty() || (nodes[node].center - center).length() > nodes[node].reach + reach)
		return;

	if (nodes[node].children[0] < 0) {
		triangles.push_back(nodes[node].triangle);
		return;
	}

	for (int child : nodes[node].children)
		find(center, reach, triangles, child);
}

void ContactFinder::addTrees(Primitive &primitive) {
	const PhysicsShape &shape = *primitive.part->shape;
	Common::Array<Vec> centers, worldCenters;
	Common::Array<uint> all;
	for (uint i = 0; i + 2 < shape.supportTriangles.size(); i += 3) {
		Vec sum;
		for (int j = 0; j < 3; j++)
			sum += shape.supports[shape.supportTriangles[i + j]].point;
		centers.push_back(sum * (1 / 3.0f));
		worldCenters.push_back(primitive.part->toWorld(centers.back()));
		all.push_back(i / 3);
	}

	if (all.empty())
		return;

	primitive.tree.add(shape, centers, all, false);
	if (primitive.body->isFixed)
		primitive.worldTree.add(shape, worldCenters, all, true);
}

// The part of a difference along a direction, the difference is not rounded
static double getAlong(const Vec &to, const Vec &from, const Vec &direction) {
	return ((double)to.z() - from.z()) * direction.z() + ((double)to.y() - from.y()) * direction.y() + ((double)to.x() - from.x()) * direction.x();
}

// The square of the length, the last coordinate is only half rounded
static double getSquare(double x, double y, double z, Vec &rounded) {
	rounded = Vec(x, y, z);
	return z * rounded.z() + (double)rounded.y() * rounded.y() + (double)rounded.x() * rounded.x();
}

static double getDistance(const Vec &a, const Vec &b) {
	const double x = (double)a.x() - b.x(), y = (double)a.y() - b.y(), z = (double)a.z() - b.z();
	return sqrt(x * x + y * y + z * z);
}

static Vec addPart(const Vec &from, const Vec &edge, double part) {
	return Vec(part * edge.x() + from.x(), part * edge.y() + from.y(), part * edge.z() + from.z());
}

static double getNormal(const Vec &a, const Vec &b, Vec &normal) {
	return getSquare((double)b.z() * a.y() - (double)b.y() * a.z(), (double)b.x() * a.z() - (double)b.z() * a.x(), (double)b.y() * a.x() - (double)b.x() * a.y(), normal);
}

// Returns the gap, 0 if they overlap. Nearly parallel triangles depend on the rounding, so
// what Director stores as a float is one here as well.
static double getClosestOfTriangles(const Vec *a, const Vec *b, Vec &pointA, Vec &pointB) {
	static const float kFlat = 1e-10f;
	double shortest = std::numeric_limits<double>::max();
	bool isApart = false;
	Vec edgesA[3], edgesB[3];
	for (int i = 0; i < 3; i++) {
		edgesA[i] = a[(i + 1) % 3] - a[i];
		edgesB[i] = b[(i + 1) % 3] - b[i];
	}

	// Two edges, unless the other corners are between them
	for (int i = 0; i < 3; i++) {
		const Vec &edgeA = edgesA[i];
		for (int j = 0; j < 3; j++) {
			const Vec &edgeB = edgesB[j];
			const float squareA = dot(edgeA, edgeA), squareB = dot(edgeB, edgeB), both = dot(edgeA, edgeB);
			const float alongA = getAlong(b[j], a[i], edgeA), alongB = getAlong(b[j], a[i], edgeB);
			const double slope = (double)squareB * squareA - (double)both * both;
			double partA = slope != 0 ? CLIP(((double)squareB * alongA - (double)alongB * both) / (float)slope, 0.0, 1.0) : 0;
			const double part = squareB != 0 ? (partA * both - alongB) / squareB : -1;
			float partB = part;
			if (part < 0 || partB > 1) {
				partB = part < 0 ? 0 : 1;
				partA = squareA != 0 ? CLIP(((double)partB * both + alongA) / squareA, 0.0, 1.0) : 0;
			}

			const Vec onA = addPart(a[i], edgeA, partA), onB = addPart(b[j], edgeB, partB);
			Vec gap;
			const double square = getSquare((double)onB.x() - onA.x(), (double)onB.y() - onA.y(), (double)onB.z() - onA.z(), gap);
			if (square >= shortest)
				continue;

			shortest = (float)square;
			pointA = onA;
			pointB = onB;

			const double beyondA = getAlong(a[(i + 2) % 3], onA, gap);
			const float beyondB = -getAlong(b[(j + 2) % 3], onB, gap);
			if (beyondA <= 0 && beyondB <= 0)
				return sqrt(shortest);
			if (MAX<double>(beyondA, 0) + MAX<double>(beyondB, 0) < shortest)
				isApart = true;
		}
	}

	// A corner over the other triangle
	for (int side = 0; side < 2; side++) {
		const Vec *face = side ? b : a, *other = side ? a : b, *edges = side ? edgesB : edgesA;
		Vec normal;
		const double square = getNormal(edges[0], edges[1], normal);
		if (square <= kFlat)
			continue;

		float heights[3];
		for (int i = 0; i < 3; i++)
			heights[i] = getAlong(face[0], other[i], normal);

		int nearest = -1;
		if (heights[0] < 0 && heights[1] < 0 && heights[2] < 0) {
			nearest = heights[0] > heights[1] ? 0 : 1;
			if (heights[2] > heights[nearest])
				nearest = 2;
		} else if (heights[0] > 0 && heights[1] > 0 && heights[2] > 0) {
			nearest = heights[0] < heights[1] ? 0 : 1;
			if (heights[2] < heights[nearest])
				nearest = 2;
		}

		if (nearest < 0)
			continue;

		isApart = true;
		const Vec &corner = other[nearest];
		bool isOver = true;
		for (int i = 0; i < 3; i++) {
			const Vec &edge = edges[i];
			const double x = (double)normal.y() * edge.z() - (double)normal.z() * edge.y(), y = (double)normal.z() * edge.x() - (double)normal.x() * edge.z(), z = (double)normal.x() * edge.y() - (double)normal.y() * edge.x();
			isOver = isOver && ((double)corner.x() - face[i].x()) * x + ((double)corner.y() - face[i].y()) * y + ((double)corner.z() - face[i].z()) * z > 0;
		}

		if (!isOver)
			continue;

		const double height = heights[nearest], part = 1.0 / (float)square;
		(side ? pointA : pointB) = corner;
		(side ? pointB : pointA) = Vec((float)((float)(height * normal.x()) * part) + (double)corner.x(), (float)((float)(height * normal.y()) * part) + (double)corner.y(), height * normal.z() * part + corner.z());
		return getDistance(pointA, pointB);
	}

	return isApart ? getDistance(pointA, pointB) : 0;
}

// Returns the distance of the point. The corners are the ones the closest place is between.
static double getClosestOnTriangle(const Vec &point, const Vec *triangle, Vec &closest, Common::Array<uint> &corners) {
	static const double kFlat = 1e-10;
	double shortest = std::numeric_limits<double>::max();
	bool isApart = false;

	for (uint i = 0; i < 3; i++) {
		const uint next = (i + 1) % 3;
		const Vec edge = triangle[next] - triangle[i], start = triangle[i] - point;
		const float square = getAlong(edge, Vec(), edge);
		const double part = square != 0 ? -getAlong(start, Vec(), edge) / square : 0;
		const Vec place = addPart(triangle[i], edge, CLIP(part, 0.0, 1.0));
		Vec gap;
		const double distance = getSquare((double)place.x() - point.x(), (double)place.y() - point.y(), (double)place.z() - point.z(), gap);
		if (distance >= shortest)
			continue;

		const float rounded = distance;
		shortest = rounded;
		closest = place;

		const double beyond = -getAlong(triangle[(i + 2) % 3], place, gap);
		if (beyond < 0) {
			corners.clear();
			if (part <= 1)
				corners.push_back(i);
			if (part >= 0 && square != 0)
				corners.push_back(next);
			return sqrt(shortest);
		}

		if (beyond < shortest)
			isApart = true;
	}

	corners = { 0, 1, 2 };
	Vec normal;
	const double exactSquare = getNormal(triangle[1] - triangle[0], triangle[2] - triangle[1], normal);
	const float square = exactSquare;
	if (exactSquare <= kFlat)
		return isApart ? getDistance(point, closest) : 0;

	bool isOver = true;
	for (int i = 0; i < 3; i++)
		isOver = isOver && getAlong(point, triangle[i], Vec::crossProduct(normal, triangle[(i + 1) % 3] - triangle[i])) > 0;

	if (isOver) {
		const float height = getAlong(triangle[0], point, normal), scale = 1.0 / square;
		const float partY = (double)height * normal.y(), partZ = (double)height * normal.z();
		const float stepY = (double)partY * scale, stepZ = (double)partZ * scale;
		closest = Vec((double)height * normal.x() * scale + point.x(), stepY + point.y(), stepZ + point.z());
	}

	return getDistance(point, closest);
}

// The bodies

int ContactFinder::Primitive::getRank() const {
	switch (part->shape->type) {
	case PhysicsShape::kPlane:
		return 0;
	case PhysicsShape::kConcave:
		return 1;
	case PhysicsShape::kSphere:
		return 3;
	default:
		return 2;
	}
}

void ContactFinder::Primitive::setBounds(float tolerance) {
	static const float kMax = std::numeric_limits<float>::max();
	const PhysicsShape &shape = *part->shape;
	const float margin = tolerance * 0.5f;
	if (shape.type == PhysicsShape::kPlane) {
		bounds.low = Vec(-kMax, -kMax, -kMax);
		bounds.high = Vec(kMax, kMax, kMax);

		const Vec normal = part->turnToWorld(shape.planeNormal);
		const Vec point = part->toWorld(shape.planeNormal * shape.planeDistance);
		for (int i = 0; i < 3; i++) {
			if (normal.getValue(i) == 1)
				bounds.high.setValue(i, point.getValue(i) + margin);
			else if (normal.getValue(i) == -1)
				bounds.low.setValue(i, point.getValue(i) - margin);
		}

		return;
	}

	if (body->isFixed && shape.type != PhysicsShape::kSphere) {
		bounds.low = part->bounds.low - Vec(margin, margin, margin);
		bounds.high = part->bounds.high + Vec(margin, margin, margin);
	} else if (shape.type != PhysicsShape::kSphere) {
		// Not rounded everywhere
		const Vec middle = part->toWorld(center);
		const double exact = (double)margin + reach;
		const float size = exact;
		bounds.low = Vec(middle.x() - size, middle.y() - size, middle.z() - exact);
		bounds.high = Vec(middle.x() + exact, middle.y() + size, middle.z() + size);
	} else {
		const float size = (float)((double)reach + reach + margin) * 0.5f;
		const Vec middle = part->toWorld(center);
		bounds.low = middle - Vec(size, size, size);
		bounds.high = middle + Vec(size, size, size);
	}

	boundsMiddle = (bounds.low + bounds.high) * 0.5f;
	boundsCenter = part->toLocal(boundsMiddle);
	hasBounds = true;
}

void ContactFinder::Primitive::updateBounds(float tolerance) {
	if (part != body)
		part->follow(*body);
	part->updateWorld();
	if (!hasBounds) {
		setBounds(tolerance);
		return;
	}

	// They are only moved, also if the body turns. The size is taken from the last ones, its
	// rounding can decide whether two bodies touch in this step or in the next one.
	const Vec middle = part->toWorld(boundsCenter);
	if (!(fabs(middle.x()) <= std::numeric_limits<float>::max())) {	// Also if it is no number
		body->isActive = false;
		return;
	}

	if (!body->isActive && middle == boundsMiddle)
		return;

	boundsMiddle = middle;
	const double sizeX = ((double)bounds.high.x() - bounds.low.x()) * 0.5;	// Not rounded in between
	const Vec size = (bounds.high - bounds.low) * 0.5f;
	bounds.low = Vec(middle.x() - sizeX, middle.y() - size.y(), middle.z() - size.z());
	bounds.high = Vec(middle.x() + sizeX, middle.y() + size.y(), middle.z() + size.z());
}

void ContactFinder::addPrimitives(PhysicsBody &body) {
	auto add = [&](PhysicsBody &part) {
		const Common::SharedPtr<Primitive> primitive(new Primitive());
		PhysicsShape &shape = *part.shape;
		primitive->body = &body;
		primitive->part = &part;
		primitive->id = _nextId++;
		primitive->center = shape.center;
		primitive->reach = shape.radius;

		if (shape.supports.empty())
			shape.setSupports();
		if (shape.type != PhysicsShape::kSphere)
			shape.getSphere(primitive->center, primitive->reach);
		if (&part != &body)
			part.follow(body);
		if (shape.type == PhysicsShape::kConcave)
			addTrees(*primitive);

		primitive->updateBounds(_space._tolerance);
		_primitives.push_back(primitive);
		(body.isFixed ? _fixed : _active).push_back(primitive.get());
	};

	if (body.parts.empty())
		add(body);
	for (auto &part : body.parts)
		add(*part);
}

template<class T>
static void addNew(Common::Array<T> &list, const T &item) {
	if (Common::find(list.begin(), list.end(), item) == list.end())
		list.push_back(item);
}

template<class T, class F>
static void removeIf(Common::Array<T> &list, F isWanted) {
	for (uint i = 0; i < list.size();) {
		if (isWanted(list[i]))
			list.remove_at(i);
		else
			i++;
	}
}

// In no special order, the last one takes the place
template<class T>
static void replaceWithLast(Common::Array<T> &list, uint index) {
	list[index] = list.back();
	list.pop_back();
}

void ContactFinder::remove(const PhysicsBody &body) {
	for (PrimitiveList *list : { &_active, &_inactive, &_fixed })
		removeIf(*list, [&](const Primitive *it) { return it->body == &body; });
	for (BodyPairs *list : { &_asleep, &_ignored })
		removeIf(*list, [&](const BodyPair &it) { return it.has(&body); });
	removeIf(_fellAsleep, [&](const PhysicsBody *it) { return it == &body; });
	removeIf(_caches, [&](const Cache &it) { return it.pair.a->body == &body || it.pair.b->body == &body; });
	_pairs.clear();
	removeIf(_primitives, [&](const Common::SharedPtr<Primitive> &it) { return it->body == &body; });
}

PhysicsBody::Bounds ContactFinder::getBounds(const PhysicsBody &body) const {
	PhysicsBody::Bounds result;
	bool isFirst = true;
	for (auto &it : _primitives) {
		if (it->body != &body)
			continue;

		for (int i = 0; i < 3; i++) {
			const float low = it->bounds.low.getValue(i), high = it->bounds.high.getValue(i);
			result.low.setValue(i, isFirst ? low : MIN(result.low.getValue(i), low));
			result.high.setValue(i, isFirst ? high : MAX(result.high.getValue(i), high));
		}

		isFirst = false;
	}

	return result;
}

void ContactFinder::updateActivity() {
	bool isAwoken = false;
	for (auto &it : _space._bodies) {
		PhysicsBody &body = *it;
		if (!body.isKnown) {
			body.isKnown = true;

			// One which slept in its file is not here, it stays with the active ones until another falls asleep
			if (body.wasActive && !body.isActive && !body.isFixed)
				_fellAsleep.push_back(&body);
			body.wasActive = body.isActive && !body.isFixed;
			addPrimitives(body);
		} else if (!body.isFixed && body.isActive != body.wasActive) {
			if (body.isActive) {
				wake(body);
				isAwoken = true;
			} else {
				sleep(body);
			}
		}
	}

	if (isAwoken)
		sortLists(true, false);
}

// All which have come to rest on it move as well
void ContactFinder::wake(PhysicsBody &body) {
	body.activate();
	body.wasActive = true;
	Common::Array<PhysicsBody *> others;
	for (uint i = 0; i < _asleep.size();) {
		if (!_asleep[i].has(&body)) {
			i++;
			continue;
		}

		const BodyPair pair = _asleep[i];
		for (auto &a : _primitives)
			if (a->body == pair.a)
				for (auto &b : _primitives)
					if (b->body == pair.b)
						addPair(_pairs, a.get(), b.get());

		PhysicsBody *other = pair.a == &body ? pair.b : pair.a;
		if (canMove(*other) && !other->wasActive)
			others.push_back(other);
		replaceWithLast(_asleep, i);
	}

	for (auto &it : others)
		wake(*it);
}

void ContactFinder::sleep(PhysicsBody &body) {
	body.wasActive = false;
	addNew(_fellAsleep, &body);
	BodyPairs known;
	for (auto &contact : _space._contacts) {
		const BodyPair pair = { contact.bodies[0], contact.bodies[1] };
		if (!pair.has(&body) || Common::find(known.begin(), known.end(), pair) != known.end())
			continue;

		if (!(pair.a == &body ? pair.b : pair.a)->wasActive) {
			_asleep.push_back(pair);
			known.push_back(pair);
		}
	}
}

void ContactFinder::sortLists(bool isAwoken, bool isAsleep) {
	auto move = [](PrimitiveList &from, PrimitiveList &to, bool isActive) {
		for (uint i = 0; i < from.size();) {
			if (from[i]->body->wasActive == isActive) {
				to.push_back(from[i]);
				replaceWithLast(from, i);
			} else {
				i++;
			}
		}
	};

	if (isAwoken)
		move(_inactive, _active, true);
	if (isAsleep)
		move(_active, _inactive, false);
}

void ContactFinder::updateBounds(PhysicsBody &body) {
	for (auto &it : _primitives)
		if (it->body == &body)
			it->updateBounds(_space._tolerance);
}

// Pairs which can touch

static bool overlaps(const PhysicsBody::Bounds &a, const PhysicsBody::Bounds &b) {
	for (int i = 0; i < 3; i++)
		if (a.low.getValue(i) > b.high.getValue(i) || b.low.getValue(i) > a.high.getValue(i))
			return false;
	return true;
}

void ContactFinder::addPair(Common::Array<Pair> &pairs, Primitive *a, Primitive *b) {
	const int rankA = a->getRank(), rankB = b->getRank();
	if (rankA < rankB || (rankA == rankB && a->id < b->id))
		SWAP(a, b);
	pairs.push_back({ a, b });
}

// Along the x axis, equal ones stay in their order
template<class T>
static T sortedByPlace(T list) {
	for (uint i = 1; i < list.size(); i++)
		for (uint j = i; j > 0 && list[j]->bounds.low.x() < list[j - 1]->bounds.low.x(); j--)
			SWAP(list[j], list[j - 1]);
	return list;
}

// Of these bodies, or of all
void ContactFinder::findPairs(const Common::Array<PhysicsBody *> *bodies) {
	PrimitiveList moved;
	for (auto &body : bodies ? *bodies : Common::Array<PhysicsBody *>())
		for (auto &it : _primitives)
			if (it->body == body)
				moved.push_back(it.get());

	const PrimitiveList first = sortedByPlace(bodies ? moved : _active);

	// Later searches use the ones which were active at the first one
	const PrimitiveList active = bodies ? _searched : PrimitiveList();
	if (!bodies)
		_searched = first;
	const PrimitiveList inactive = sortedByPlace(_inactive), fixed = sortedByPlace(_fixed);

	auto test = [&](Primitive *a, Primitive *b) {
		if (a->body != b->body && (a->body->wasActive || b->body->wasActive) && overlaps(a->bounds, b->bounds) && _space.canCollide(*a->body, *b->body))
			addPair(_pairs, a, b);
	};

	_pairs.clear();

	for (uint i = 0; i < first.size(); i++) {
		const float end = first[i]->bounds.high.x();
		for (uint j = i + 1; j < first.size() && first[j]->bounds.low.x() <= end; j++)
			test(first[i], first[j]);
		for (auto &it : active)
			if (Common::find(first.begin(), first.end(), it) == first.end())
				test(first[i], it);
		for (auto &it : inactive)
			test(first[i], it);
		for (auto &it : fixed)
			test(first[i], it);
	}
}

// Contacts

Common::Array<ContactFinder::Kept> &ContactFinder::getKept(const Pair &pair) {
	static const uint kMaxCaches = 128;
	Cache cache = { pair, {} };
	for (uint i = 0; i < _caches.size(); i++) {
		if (_caches[i].pair.a == pair.a && _caches[i].pair.b == pair.b) {
			cache = _caches[i];
			_caches.remove_at(i);
			break;
		}
	}

	if (_caches.size() == kMaxCaches)
		_caches.remove_at(0);
	_caches.push_back(cache);

	return _caches.back().contacts;
}

bool ContactFinder::collide(const Pair &pair, Common::Array<PhysicsContact> &contacts) {
	for (Primitive *it : { pair.a, pair.b })
		if (it->part != it->body)
			it->part->follow(*it->body);

	const PhysicsBody &a = *pair.a->part, &b = *pair.b->part;
	const PhysicsShape::Type typeA = pair.a->part->shape->type, typeB = pair.b->part->shape->type;
	const float tolerance = _space._tolerance;
	if (typeB == PhysicsShape::kConcave)
		return collideMesh(pair, contacts);

	uint first = pair.a->part->shape->firstSupport;
	const Closest closest = findClosest(a, *pair.a->part->shape, first, b, *pair.b->part->shape);
	if (closest.isOverlapped)
		return false;
	if (closest.gap >= tolerance)
		return true;

	PhysicsContact contact;

	// A mesh and a plane are reported the other way around
	const bool isMesh = typeA == PhysicsShape::kConcave;
	contact.bodies[0] = (isMesh ? pair.b : pair.a)->body;
	contact.bodies[1] = (isMesh ? pair.a : pair.b)->body;
	contact.friction = MAX(MIN(a.friction, b.friction), 0.0f);
	contact.normal = isMesh ? -closest.normal : closest.normal;
	contact.gap = closest.gap;
	contact.point = closest.middle;

	contacts.push_back(contact);
	if (typeA == PhysicsShape::kSphere)
		return true;

	// The new one replaces no old one, but is only kept if there is none near it
	const bool isPlane = typeB == PhysicsShape::kPlane;
	Common::Array<Kept> &kept = getKept(pair);
	bool isNew = !closest.isCorner;

	for (int i = kept.size() - 1; i >= 0; i--) {
		const Vec pointA = a.toWorld(kept[i].points[0]);
		if (isPlane) {
			const PhysicsShape &plane = *pair.b->part->shape;
			contact.gap = dot(b.toLocal(pointA), plane.planeNormal) - plane.planeDistance;
			contact.point = pointA - closest.normal * (contact.gap * 0.5f);
		} else {
			const Vec pointB = b.toWorld(kept[i].points[1]);
			contact.gap = sqrt((float)dot(pointA - pointB, pointA - pointB));
			contact.point = (pointA + pointB) * 0.5f;
		}

		if (contact.gap >= tolerance) {
			replaceWithLast(kept, i);
			continue;
		}

		const Vec offset = contact.point - closest.middle;
		const bool isFar = dot(offset, offset) >= 16 * tolerance * tolerance;
		if (isFar || isPlane)
			contacts.push_back(contact);
		if (!isFar)
			isNew = false;
	}

	const Kept points = { { closest.points[0], closest.points[1] } };
	if (isNew)
		kept.push_back(points);

	return true;
}

bool ContactFinder::isHidden(const Primitive &mesh, const Common::Array<uint> &triangles, uint triangle, const Closest &closest) const {
	static const float kSlope = 0.00001f;
	if (closest.corners.size() == 3)
		return false;

	const PhysicsShape &shape = *mesh.part->shape;
	uint corners[2];
	for (uint i = 0; i < closest.corners.size(); i++)
		corners[i] = shape.supportTriangles[triangle * 3 + closest.corners[i]];
	auto isAhead = [&](const Vec &offset) {
		return dot(mesh.part->turnToWorld(offset), closest.normal) > kSlope;
	};

	for (uint other : triangles) {
		if (other == triangle)
			continue;

		const uint *ids = &shape.supportTriangles[other * 3];
		uint count = 0;
		for (uint i = 0; i < closest.corners.size(); i++)
			if (Common::find(ids, ids + 3, corners[i]) != ids + 3)
				count++;
		if (count < closest.corners.size())
			continue;

		const Vec from = count == 1 ? shape.supports[corners[0]].point : closest.points[1];
		for (int i = 0; i < 3; i++)
			if (ids[i] != corners[0] && (count == 1 || ids[i] != corners[1]) && isAhead(shape.supports[ids[i]].point - from))
				return true;
	}

	return false;
}

void ContactFinder::findTriangles(const Primitive &a, int nodeA, const Primitive &b, int nodeB, Common::Array<uint> &triangles) const {
	const Tree::Node &first = a.tree.nodes[nodeA], &second = b.tree.nodes[nodeB];
	if ((a.part->toWorld(first.center) - b.part->toWorld(second.center)).length() > first.reach + second.reach + _space._tolerance)
		return;

	const bool isLeafA = first.children[0] < 0, isLeafB = second.children[0] < 0;
	if (isLeafA && isLeafB) {
		triangles.push_back(first.triangle);
		triangles.push_back(second.triangle);
	} else if (isLeafB || (!isLeafA && first.size > second.size)) {
		for (int child : first.children)
			findTriangles(a, child, b, nodeB, triangles);
	} else {
		for (int child : second.children)
			findTriangles(a, nodeA, b, child, triangles);
	}
}

bool ContactFinder::collideMeshes(const Pair &pair, Common::Array<PhysicsContact> &contacts) {
	Primitive &a = *pair.a, &b = *pair.b;
	if (a.tree.nodes.empty())
		addTrees(a);	// Of a convex shape, which seldom needs them
	if (a.tree.nodes.empty() || b.tree.nodes.empty())
		return true;

	Common::Array<uint> triangles;
	findTriangles(a, 0, b, 0, triangles);
	const float tolerance = _space._tolerance;

	for (uint i = 0; i < triangles.size(); i += 2) {
		Vec corners[2][3];
		for (int side = 0; side < 2; side++) {
			const Primitive &primitive = side ? b : a;
			const PhysicsShape &shape = *primitive.part->shape;
			for (int j = 0; j < 3; j++)
				corners[side][j] = primitive.part->toWorld(shape.supports[shape.supportTriangles[triangles[i + side] * 3 + j]].point);
		}

		Vec pointB;
		PhysicsContact contact;
		contact.gap = getClosestOfTriangles(corners[0], corners[1], contact.point, pointB);
		if (contact.gap < kTouching)
			return false;
		if (contact.gap >= tolerance)
			continue;

		bool isNew = true;
		for (auto &it : contacts)
			isNew = isNew && dot(it.point - contact.point, it.point - contact.point) >= 0.001 * tolerance * tolerance;
		if (!isNew)
			continue;

		contact.bodies[0] = a.body;
		contact.bodies[1] = b.body;
		contact.friction = MAX(MIN(a.body->friction, b.body->friction), 0.0f);
		contact.normal = contact.point - pointB;
		normalize(contact.normal);
		contacts.push_back(contact);
	}

	return true;
}

bool ContactFinder::collideMesh(const Pair &pair, Common::Array<PhysicsContact> &contacts) {
	const PhysicsBody &a = *pair.a->part, &b = *pair.b->part;
	const PhysicsShape &shapeA = *pair.a->part->shape, &mesh = *pair.b->part->shape;
	const float tolerance = _space._tolerance;
	const bool isSphere = shapeA.type == PhysicsShape::kSphere;
	if (!isSphere && (!pair.b->body->isFixed || shapeA.type == PhysicsShape::kConcave))
		return collideMeshes(pair, contacts);

	Common::Array<uint> triangles;
	(pair.b->body->isFixed ? pair.b->worldTree : pair.b->tree).find(b.toLocal(a.toWorld(pair.a->center)), (pair.a->reach + tolerance) * 1.001f, triangles);
	if (triangles.empty())
		return true;

	PhysicsContact contact;
	contact.bodies[0] = pair.a->body;
	contact.bodies[1] = pair.b->body;
	contact.friction = MAX(MIN(a.friction, b.friction), 0.0f);

	Common::Array<Kept> *kept = nullptr;
	Common::Array<PhysicsContact> old;
	if (!isSphere) {
		kept = &getKept(pair);
		old.resize(kept->size());

		for (int i = kept->size() - 1; i >= 0; i--) {
			// The points of the mesh stay in the world, it does not move
			const Vec pointA = a.toWorld((*kept)[i].points[0]), &pointB = (*kept)[i].points[1];
			contact.normal = pointA - pointB;
			contact.gap = normalize(contact.normal);
			contact.point = (pointA + pointB) * 0.5f;
			old[i] = contact;

			if (contact.gap >= tolerance) {
				replaceWithLast(*kept, i);
				replaceWithLast(old, i);
			}
		}
	}

	const PhysicsBody world = PhysicsBody();
	uint first = shapeA.firstSupport;
	PhysicsShape shape(PhysicsShape::kConcave, Common::Array<Vec>());
	shape.supports.resize(3);

	for (uint triangle : triangles) {
		Vec corners[3];
		for (int i = 0; i < 3; i++)
			shape.supports[i].point = corners[i] = b.toWorld(mesh.supports[mesh.supportTriangles[triangle * 3 + i]].point);

		Closest closest;
		if (isSphere) {
			const Vec center = a.toWorld(shapeA.center);
			const double gap = getClosestOnTriangle(center, corners, closest.points[1], closest.corners) - shapeA.radius;
			closest.gap = gap;
			closest.isOverlapped = gap < kTouching;

			const Vec &place = closest.points[1];
			closest.normal = center - place;
			const double length = sqrt(getAlong(closest.normal, Vec(), closest.normal));
			if (length != 0)
				closest.normal = addPart(Vec(), closest.normal, 1.0 / length);

			const float armY = (double)closest.normal.y() * shapeA.radius, armZ = (double)closest.normal.z() * shapeA.radius;
			const Vec surface(center.x() - (double)closest.normal.x() * shapeA.radius, center.y() - armY, center.z() - armZ);
			closest.middle = Vec(((double)surface.x() + place.x()) * 0.5, (surface.y() + place.y()) * 0.5f, (surface.z() + place.z()) * 0.5f);
		} else {
			for (int i = 0; i < 3; i++)
				shape.searchOrigin.setValue(i, ((double)corners[0].getValue(i) + corners[1].getValue(i) + corners[2].getValue(i)) * (1 / 3.0f));
			closest = findClosest(a, shapeA, first, world, shape);

		}
		if (closest.isOverlapped)
			return false;
		if (closest.gap >= tolerance)
			continue;

		const Kept points = { { closest.points[0], closest.points[1] } };
		closest.points[1] = b.toLocal(closest.points[1]);
		if (isHidden(*pair.b, triangles, triangle, closest))
			continue;

		contact.normal = closest.normal;
		contact.gap = closest.gap;
		contact.point = closest.middle;
		if (isSphere || closest.isCorner) {
			contacts.push_back(contact);
			continue;
		}

		uint place = 0;
		while (place < old.size() && !(dot(old[place].point - contact.point, old[place].point - contact.point) < tolerance * tolerance && dot(old[place].normal, contact.normal) > 0.8f))
			place++;

		if (place == old.size()) {
			old.push_back(contact);
			kept->push_back(points);
		} else {
			old[place] = contact;
			(*kept)[place] = points;
		}
	}

	contacts.push_back(old);

	return true;
}

// The bodies which are not completely at the end of the step have to be closer
bool ContactFinder::areTooClose(const PhysicsContact &contact) const {
	return contact.gap < MAX(contact.bodies[0]->moved, contact.bodies[1]->moved) * (_space._tolerance * 0.5f);
}

void ContactFinder::testPairs(const Common::Array<Pair> &pairs, BodyPairs &overlapped, Common::Array<PhysicsContact> &contacts) {
	for (auto &pair : pairs) {
		const BodyPair bodies = { pair.a->body, pair.b->body };
		const uint first = contacts.size();

		if (!collide(pair, contacts)) {
			if (Common::find(_ignored.begin(), _ignored.end(), bodies) == _ignored.end())
				overlapped.push_back(bodies);
			else
				_overlapping.push_back(bodies);
		}

		for (uint i = first; i < contacts.size(); i++)
			if (areTooClose(contacts[i]))
				addNew(overlapped, bodies);
	}
}

bool ContactFinder::isOverlapped(const BodyPair &pair, Common::Array<PhysicsContact> &contacts) {
	Common::Array<Pair> pairs;
	for (auto &a : _primitives)
		if (a->body == pair.a)
			for (auto &b : _primitives)
				if (b->body == pair.b && overlaps(a->bounds, b->bounds))
					addPair(pairs, a.get(), b.get());

	bool result = false;
	for (auto &it : pairs) {
		const uint first = contacts.size();
		result |= !collide(it, contacts);
		for (uint i = first; i < contacts.size(); i++)
			result |= areTooClose(contacts[i]);
	}

	return result;
}

// Looks for the time at which the bodies have been at the right distance, and lets them there
void ContactFinder::goBack(const BodyPair &pair) {
	static const float kSmallest = 0.0001f;
	PhysicsBody &a = *pair.a, &b = *pair.b;
	const float movedA = a.moved, movedB = b.moved, start = MIN(movedA, movedB);
	auto move = [&](PhysicsBody &body, float part) {
		if (!canMove(body) || body.moved == part)
			return;

		body.moveTo(part);
		updateBounds(body);
	};

	// It is the first contact of all tries which decides, as in Director
	Common::Array<PhysicsContact> contacts;
	auto areTouching = [&]() { return !contacts.empty() && contacts[0].gap < _space._tolerance; };

	if (movedA != movedB) {
		// One of them was already moved back
		PhysicsBody &later = movedA > movedB ? a : b;
		if (!isOverlapped(pair, contacts))
			return;

		contacts.clear();
		move(later, start);

		if (!isOverlapped(pair, contacts)) {
			if (areTouching())
				return;

			bool isTooFar = false;
			float step = fabsf(movedA - movedB) * 0.5f, part = start + step;
			while (step > kSmallest) {
				move(later, part);
				isTooFar = isOverlapped(pair, contacts);
				if (!isTooFar && areTouching())
					return;

				step *= 0.5f;
				part += isTooFar ? -step : step;
			}

			if (!isTooFar) {
				move(later, start);
				return;
			}
		}

		contacts.clear();
	}

	bool isTooFar = true;
	float step = MIN(a.moved, b.moved) * 0.5f, part = step;
	while (step > kSmallest) {
		move(a, part);
		move(b, part);
		isTooFar = isOverlapped(pair, contacts);
		if (!isTooFar && areTouching())
			return;

		step *= 0.5f;
		part += isTooFar ? -step : step;
	}

	if (isTooFar) {
		_ignored.push_back(pair);
		move(a, movedA);
		move(b, movedB);
	}
}

void ContactFinder::goBack(BodyPairs &overlapped, Common::Array<PhysicsContact> &contacts) {
	// shortcut: the original has no limit, raise it if a movie has more bodies on each other
	static const int kMaxPasses = 1000;
	auto addMovable = [](Common::Array<PhysicsBody *> &bodies, const BodyPairs &pairs) {
		for (auto &pair : pairs)
			for (PhysicsBody *body : { pair.a, pair.b })
				if (canMove(*body))
					addNew(bodies, body);
	};

	Common::Array<PhysicsBody *> moved, all;
	addMovable(moved, overlapped);
	all = moved;

	Common::Array<PhysicsContact> found;
	int passes = 0;
	for (; !overlapped.empty() && passes < kMaxPasses; passes++) {
		for (auto &it : overlapped)
			goBack(it);

		found.clear();
		overlapped.clear();
		findPairs(&moved);
		testPairs(_pairs, overlapped, found);

		for (uint i = 0; i < overlapped.size();) {
			if (Common::find(_ignored.begin(), _ignored.end(), overlapped[i]) != _ignored.end())
				replaceWithLast(overlapped, i);
			else
				i++;
		}

		if (!overlapped.empty()) {
			moved.clear();
			addMovable(moved, overlapped);
			for (auto &it : moved)
				addNew(all, it);
		}
	}

	if (passes > 1) {
		found.clear();
		findPairs(&all);
		testPairs(_pairs, overlapped, found);
	}

	for (uint i = 0; i < contacts.size();) {
		bool isOld = false;
		for (auto &it : contacts[i].bodies)
			isOld |= Common::find(all.begin(), all.end(), it) != all.end();
		if (isOld)
			replaceWithLast(contacts, i);
		else
			i++;
	}

	contacts.push_back(found);
}

void ContactFinder::find(Common::Array<PhysicsContact> &contacts) {
	contacts.clear();
	if (_active.empty())
		return;
	for (auto &it : _primitives)
		it->updateBounds(_space._tolerance);

	BodyPairs overlapped;
	_overlapping.clear();
	findPairs(nullptr);
	testPairs(_pairs, overlapped, contacts);
	_pairs.clear();

	// What is touched wakes up
	for (auto &contact : contacts) {
		for (PhysicsBody *body : contact.bodies) {
			if (!body->wasActive && canMove(*body)) {
				wake(*body);
				break;
			}
		}
	}

	bool isAsleep = false;
	for (auto &it : _fellAsleep)
		isAsleep |= !it->wasActive;
	_fellAsleep.clear();
	sortLists(true, isAsleep);
	testPairs(_pairs, overlapped, contacts);

	if (overlapped.empty())
		removeIf(_ignored, [&](const BodyPair &it) { return Common::find(_overlapping.begin(), _overlapping.end(), it) == _overlapping.end(); });
	else
		goBack(overlapped, contacts);
}

} // End of namespace Director
