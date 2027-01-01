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

#include "director/w3d/w3d.h"

namespace Director {

// The way of colliding models is divided into so many steps, to find where they do not touch yet
static const int kBackSteps = 5;
static const float kEpsilon = 1e-6f;

typedef Math::Vector3d Vec;

static Vec transformed(const Math::Matrix4 &matrix, Vec v) {
	matrix.transform(&v, true);
	return v;
}

static Vec getPosition(const Math::Matrix4 &matrix) {
	return Vec(matrix(0, 3), matrix(1, 3), matrix(2, 3));
}

static Math::Matrix4 interpolate(const Math::Matrix4 &from, const Math::Matrix4 &to, float amount) {
	return W3DPose::fromMatrix(from).interpolate(W3DPose::fromMatrix(to), amount).toMatrix();
}

namespace {

// One of two models which may touch
struct Body {
	Common::SharedPtr<W3DNode> node;
	const W3DModelResource *resource = nullptr;
	float radius = 0;
	Vec low, high;	// Of the model itself

	void setBounds();
	Vec getCenter(const Math::Matrix4 &matrix) const { return transformed(matrix, resource->boundingCenter); }
	Common::Array<Vec> getTriangles(const Math::Matrix4 &matrix) const;
};

// Two meshes which touch
struct MeshContact {
	Common::Array<Vec> centers;		// Of the faces of the first mesh
	Common::Array<Vec> normals[2];
};

} // End of anonymous namespace

void Body::setBounds() {
	low = Vec(std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::max());
	high = -low;

	for (auto &mesh : resource->meshes) {
		for (auto &position : node->bonesPlayer.getPositions(mesh)) {
			for (int i = 0; i < 3; i++) {
				low.setValue(i, MIN(low.getValue(i), position.getValue(i)));
				high.setValue(i, MAX(high.getValue(i), position.getValue(i)));
			}
		}
	}
}

Common::Array<Vec> Body::getTriangles(const Math::Matrix4 &matrix) const {
	Common::Array<Vec> result;
	for (auto &mesh : resource->meshes) {
		const Common::Array<Vec> positions = node->bonesPlayer.getPositions(mesh);
		for (auto &face : mesh.faces)
			for (uint vertex : face.vertices)
				result.push_back(transformed(matrix, positions[vertex]));
	}

	return result;
}

// A flat box is made thicker for some of the tests
static void addThickness(Vec &low, Vec &high) {
	for (int i = 0; i < 3; i++) {
		if (low.getValue(i) == high.getValue(i)) {
			low.setValue(i, -10);
			high.setValue(i, 10);
		}
	}
}

static bool hitBoxes(const Body &a, const Math::Matrix4 &matrixA, const Body &b, const Math::Matrix4 &matrixB) {
	Math::Matrix4 toA = matrixA;
	if (!toA.inverse())
		return false;
	toA = toA * matrixB;
	const Vec halfA = (a.high - a.low) * 0.5f, halfB = (b.high - b.low) * 0.5f;
	const Vec distance = transformed(toA, (b.high + b.low) * 0.5f) - (a.high + a.low) * 0.5f;

	for (int i = 0; i < 3; i++) {
		float reach = halfA.getValue(i);
		for (int j = 0; j < 3; j++)
			reach += halfB.getValue(j) * (fabsf(toA(i, j)) + kEpsilon);

		// Director does not use the absolute value, and finds more hits on the other side
		if (distance.getValue(i) > reach)
			return false;
	}

	for (int j = 0; j < 3; j++) {
		float along = 0, reach = halfB.getValue(j);
		for (int i = 0; i < 3; i++) {
			along += distance.getValue(i) * toA(i, j);
			reach += halfA.getValue(i) * (fabsf(toA(i, j)) + kEpsilon);
		}

		if (fabsf(along) > reach)
			return false;
	}

	return true;
}

static bool hitBoxSphere(const Body &box, const Math::Matrix4 &boxMatrix, const Body &sphere, const Math::Matrix4 &sphereMatrix) {
	Math::Matrix4 toBox = boxMatrix;
	if (!toBox.inverse())
		return false;

	// Director compares the distance to the center with the sides, which is wrong
	// for boxes with another center, and does not scale the radius
	const Vec center = transformed(toBox, transformed(sphereMatrix, (sphere.low + sphere.high) * 0.5f)) - (box.low + box.high) * 0.5f;
	Vec low = box.low, high = box.high;
	addThickness(low, high);

	float distance = 0;
	for (int i = 0; i < 3; i++) {
		const float outside = center.getValue(i) - CLIP(center.getValue(i), low.getValue(i), high.getValue(i));
		distance += outside * outside;
	}

	return distance <= sphere.radius * sphere.radius;
}

// Where a triangle crosses the plane of another one, along their common line. The
// distances are the ones of its points to the plane.
static bool getInterval(const Vec *points, const float *distances, int axis, float &low, float &high) {
	int single;		// This point is alone on its side
	if (distances[0] * distances[1] > 0)
		single = 2;
	else if (distances[0] * distances[2] > 0)
		single = 1;
	else if (distances[1] * distances[2] > 0 || distances[0] != 0)
		single = 0;
	else if (distances[1] != 0)
		single = 1;
	else if (distances[2] != 0)
		single = 2;
	else
		return false;	// Both are in one plane

	const float from = points[single].getValue(axis);
	float ends[2];
	for (int i = 0; i < 2; i++) {
		const int other = (single + 1 + i) % 3;
		ends[i] = from + (points[other].getValue(axis) - from) * distances[single] / (distances[single] - distances[other]);
	}

	low = MIN(ends[0], ends[1]);
	high = MAX(ends[0], ends[1]);

	return true;
}

// Returns false if all points are on one side of the plane
static bool getDistances(const Vec *plane, const Vec &normal, const Vec *points, float *distances) {
	for (int i = 0; i < 3; i++) {
		distances[i] = Vec::dotProduct(normal, points[i] - plane[0]);
		if (fabsf(distances[i]) < kEpsilon)
			distances[i] = 0;
	}
	return !(distances[0] * distances[1] > 0 && distances[0] * distances[2] > 0);
}

static bool hitTriangles(const Vec *a, const Vec *b, Vec &normalA, Vec &normalB) {
	float distancesA[3], distancesB[3];
	normalA = Vec::crossProduct(a[1] - a[0], a[2] - a[0]);
	if (!getDistances(a, normalA, b, distancesB))
		return false;

	normalB = Vec::crossProduct(b[1] - b[0], b[2] - b[0]);
	if (!getDistances(b, normalB, a, distancesA))
		return false;

	const Vec line = Vec::crossProduct(normalA, normalB);
	int axis = 0;
	for (int i = 1; i < 3; i++)
		if (fabsf(line.getValue(i)) > fabsf(line.getValue(axis)))
			axis = i;

	float lowA, highA, lowB, highB;

	return getInterval(a, distancesA, axis, lowA, highA) && getInterval(b, distancesB, axis, lowB, highB) && highA >= lowB && highB >= lowA;
}

// Only keeps the triangles which touch the box around the other ones
static Common::Array<Vec> getNearTriangles(const Common::Array<Vec> &triangles, const Common::Array<Vec> &others) {
	Vec low(std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::max()), high = -low;
	for (auto &point : others) {
		for (int i = 0; i < 3; i++) {
			low.setValue(i, MIN(low.getValue(i), point.getValue(i)));
			high.setValue(i, MAX(high.getValue(i), point.getValue(i)));
		}
	}

	Common::Array<Vec> result;
	for (uint i = 0; i < triangles.size(); i += 3) {
		const Vec *p = &triangles[i];
		bool isNear = true;
		for (int j = 0; j < 3; j++) {
			const float x = p[0].getValue(j), y = p[1].getValue(j), z = p[2].getValue(j);
			if (MAX(MAX(x, y), z) < low.getValue(j) || MIN(MIN(x, y), z) > high.getValue(j))
				isNear = false;
		}

		for (int j = 0; isNear && j < 3; j++)
			result.push_back(p[j]);
	}

	return result;
}

// shortcut: each face with each face near it, make a tree once there is a movie with
// large meshes
static bool hitMeshes(const Body &a, const Math::Matrix4 &matrixA, const Body &b, const Math::Matrix4 &matrixB, MeshContact &contact) {
	contact = MeshContact();
	Common::Array<Vec> trianglesA = a.getTriangles(matrixA), trianglesB = b.getTriangles(matrixB);
	trianglesA = getNearTriangles(trianglesA, trianglesB);
	trianglesB = getNearTriangles(trianglesB, trianglesA);

	for (uint i = 0; i < trianglesA.size(); i += 3) {
		const Vec *p = &trianglesA[i];
		for (uint j = 0; j < trianglesB.size(); j += 3) {
			Vec normalA, normalB;
			if (!hitTriangles(p, &trianglesB[j], normalA, normalB))
				continue;

			contact.centers.push_back((p[0] + p[1] + p[2]) / 3);
			contact.normals[0].push_back(normalA);
			contact.normals[1].push_back(normalB);
		}
	}

	return !contact.centers.empty();
}

// The corner of the box b which is the closest one to a side of the box a. The
// order and the choice of the sides are the ones of Director, some are there twice.
static Vec getClosestCorner(const Body &a, const Math::Matrix4 &matrixA, const Body &b, const Math::Matrix4 &matrixB) {
	Vec corners[2][8];
	for (int body = 0; body < 2; body++) {
		Vec low = body ? b.low : a.low, high = body ? b.high : a.high;
		addThickness(low, high);

		for (int i = 0; i < 8; i++) {
			const bool isRight = i % 4 == 1 || i % 4 == 2;
			corners[body][i] = transformed(body ? matrixB : matrixA,
				Vec((isRight ? high : low).x(), (i < 4 ? high : low).y(), (i % 4 >= 2 ? high : low).z()));
		}
	}

	static const int sides[6][3] = { { 1, 0, 2 }, { 0, 1, 4 }, { 1, 2, 5 }, { 2, 3, 6 }, { 3, 4, 7 }, { 6, 7, 5 } };
	Vec result;
	float shortest = std::numeric_limits<float>::max();
	for (auto &side : sides) {
		const Vec &from = corners[0][side[0]];
		Vec normal = Vec::crossProduct(corners[0][side[1]] - from, corners[0][side[2]] - from);
		normal.normalize();

		for (auto &corner : corners[1]) {
			const float distance = Vec::dotProduct(normal, corner - from);
			if (distance > 0 && distance < shortest) {
				result = corner;
				shortest = distance;
			}
		}
	}

	return result;
}

static void setMeshContact(W3DContact &contact, const MeshContact &hits, const Math::Matrix4 *previous, const Math::Matrix4 *current) {
	contact.point = Vec();
	for (auto &center : hits.centers)
		contact.point += center / hits.centers.size();

	Vec moved[2];
	for (int i = 0; i < 2; i++)
		moved[i] = getPosition(current[i]) - getPosition(previous[i]);

	if (moved[0] == Vec() && moved[1] == Vec()) {
		// They only turned
		for (int i = 0; i < 2; i++) {
			Math::Matrix4 toModel = current[i];
			if (toModel.inverse())
				moved[i] = contact.point - transformed(previous[i], transformed(toModel, contact.point));
			moved[i].normalize();
		}

		for (int i = 0; i < 2; i++)
			if (moved[i] == Vec())
				moved[i] = -moved[1 - i];
	}

	for (int i = 0; i < 2; i++) {
		// The sides which the other model moved against
		Vec normal;
		for (auto &it : hits.normals[i])
			if (Vec::dotProduct(moved[1 - i], it) < -kEpsilon * it.getMagnitude())
				normal += it;
		if (normal.getSquareMagnitude() < kEpsilon)
			normal = moved[i].getSquareMagnitude() < kEpsilon ? moved[1 - i] : -moved[i];

		normal.normalize();
		contact.normals[i] = normal;
	}
}

// Looks for a place where the two do not touch any more, on the way from the
// previous one. Returns false if they do not even touch at the current one.
static bool findContact(const Body *bodies, const Math::Matrix4 *previous, const Math::Matrix4 *current, const float *moved, W3DContact &contact) {
	const W3DCollision::Mode modes[2] = { bodies[0].node->collision.mode, bodies[1].node->collision.mode };
	const bool isBox = modes[0] == W3DCollision::kBox || modes[1] == W3DCollision::kBox;
	const bool isSphere = modes[0] == W3DCollision::kSphere || modes[1] == W3DCollision::kSphere;
	MeshContact hits;
	auto isHit = [&](const Math::Matrix4 *matrices) {
		if (isSphere && !isBox) {
			const float reach = bodies[0].radius + bodies[1].radius;
			return (bodies[0].getCenter(matrices[0]) - bodies[1].getCenter(matrices[1])).getSquareMagnitude() <= reach * reach;
		}

		if (isSphere) {
			const int box = modes[0] == W3DCollision::kBox ? 0 : 1;
			return hitBoxSphere(bodies[box], matrices[box], bodies[1 - box], matrices[1 - box]);
		}

		if (isBox)
			return hitBoxes(bodies[0], matrices[0], bodies[1], matrices[1]);

		return hitMeshes(bodies[0], matrices[0], bodies[1], matrices[1], hits);
	};

	if (!isHit(current))
		return false;

	for (int i = 0; i < 2; i++) {
		contact.models[i] = bodies[i].node;
		contact.resolve[i] = bodies[i].node->collision.resolve != 0;
		contact.transforms[i] = current[i];
	}

	const bool hasMoved = isSphere && !isBox ? moved[0] >= kEpsilon || moved[1] >= kEpsilon : previous[0] != current[0] || previous[1] != current[1];
	if (!hasMoved) {
		contact.point = (getPosition(current[0]) + getPosition(current[1])) * 0.5f;
		contact.normals[0] = Vec(0, 0, 1);
		contact.normals[1] = Vec(0, 0, -1);
		return true;
	}

	for (int step = kBackSteps - 1; step >= 0; step--) {
		if (!isBox && !isSphere)
			setMeshContact(contact, hits, previous, current);
		for (int i = 0; i < 2; i++)
			contact.transforms[i] = interpolate(previous[i], current[i], (float)step / kBackSteps);
		if (!isHit(contact.transforms))
			break;
	}

	if (isBox && !isSphere) {
		contact.point = getClosestCorner(bodies[0], contact.transforms[0], bodies[1], contact.transforms[1]);
	} else if (isSphere) {
		for (int i = 0; i < 2; i++) {
			const int from = moved[i] > kEpsilon ? i : 1 - i;
			contact.normals[i] = getPosition(current[from]) - getPosition(previous[from]);
			if (from != i)
				contact.normals[i] = -contact.normals[i];
			contact.normals[i].normalize();
		}

		if (isBox) {
			const int sphere = modes[0] == W3DCollision::kBox ? 1 : 0;
			contact.point = bodies[sphere].getCenter(bodies[sphere].node->collision.current) + contact.normals[sphere] * bodies[sphere].radius;
		} else {
			contact.point = Vec();
			for (int i = 0; i < 2; i++)
				contact.point += (getPosition(contact.transforms[i]) + contact.normals[i] * bodies[i].radius) * 0.5f;
		}
	}

	return true;
}

Common::Array<W3DContact> W3DWorld::findContacts() {
	Common::Array<W3DContact> result;
	Common::Array<Body> bodies;
	for (auto &node : _nodes) {
		if (!node->collision.attached || !isInWorld(*node))
			continue;

		node->collision.current = getWorldTransform(*node);
		const int index = find(_modelResources, node->resource, node->resourceIndex);
		if (!node->collision.enabled || !node->collision.hasPrevious || index < 0)
			continue;

		Body body;
		body.node = node;
		body.resource = _modelResources[index].get();
		body.radius = getRadius(*node);
		if (body.radius < std::numeric_limits<float>::min())
			continue;

		body.setBounds();
		bodies.push_back(body);
	}

	for (uint i = 0; i < bodies.size(); i++) {
		for (uint j = i + 1; j < bodies.size(); j++) {
			const Body pair[2] = { bodies[i], bodies[j] };
			if (pair[0].node->collision.immovable && pair[1].node->collision.immovable)
				continue;

			// Models which are fast are tested at several places on their way
			Math::Matrix4 start[2], end[2];
			float moved[2];
			int steps = 1;
			for (int k = 0; k < 2; k++) {
				start[k] = pair[k].node->collision.previous;
				end[k] = pair[k].node->collision.current;
				moved[k] = (getPosition(end[k]) - getPosition(start[k])).getSquareMagnitude();
				steps = MAX(steps, (int)ceilf(MIN(moved[k] / (4 * pair[k].radius * pair[k].radius), 1000.0f)));
			}

			const float reach = pair[0].radius + pair[1].radius;
			Math::Matrix4 previous[2] = { start[0], start[1] };
			for (int step = 0; step < steps; step++) {
				Math::Matrix4 current[2];
				for (int k = 0; k < 2; k++)
					current[k] = steps > 1 ? interpolate(start[k], end[k], (float)step / steps) : end[k];

				W3DContact contact;
				if ((pair[0].getCenter(current[0]) - pair[1].getCenter(current[1])).getSquareMagnitude() < reach * reach &&
						findContact(pair, previous, current, moved, contact)) {
					result.push_back(contact);
					break;
				}

				previous[0] = current[0];
				previous[1] = current[1];
			}
		}
	}

	return result;
}

void W3DWorld::resolveContact(const W3DContact &contact) {
	for (int i = 0; i < 2; i++)
		if (contact.resolve[i] && !contact.models[i]->collision.immovable)
			contact.models[i]->collision.current = contact.transforms[i];
}

void W3DWorld::applyCollisions() {
	for (auto &node : _nodes) {
		W3DCollision &collision = node->collision;
		if (!collision.attached || !isInWorld(*node))
			continue;

		// This also undoes what handlers did, as in Director
		if (collision.current != getWorldTransform(*node)) {
			const W3DNode *parent = getParent(*node);
			Math::Matrix4 toParent = parent ? getWorldTransform(*parent) : Math::Matrix4();
			if (toParent.inverse())
				node->transform = toParent * collision.current;
		}

		collision.previous = collision.current;
		collision.hasPrevious = true;
	}
}

} // End of namespace Director
