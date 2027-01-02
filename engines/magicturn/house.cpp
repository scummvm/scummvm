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

#include "common/textconsole.h"
#include "common/util.h"

#include "magicturn/collision.h"
#include "magicturn/house.h"

namespace MagicTurn {

House::BoundingBox::BoundingBox() {
	for (int i = 0; i < 3; i++) {
		min[i] = 0x7FFF;
		max[i] = -0x8000;
	}
}

void House::BoundingBox::expand(const Math::Vector3d &point) {
	for (int i = 0; i < 3; i++) {
		min[i] = MIN<int>(min[i], (int)point.getValue(i) - 1);
		max[i] = MAX<int>(max[i], (int)point.getValue(i) + 1);
	}
}

bool House::BoundingBox::collides(const BoundingBox &other) const {
	for (int i = 0; i < 3; i++) {
		if (min[i] > other.max[i] || max[i] < other.min[i])
			return false;
	}
	return true;
}

House::Triangle::Triangle(const Math::Vector3d *v) {
	for (int i = 0; i < 3; i++) {
		vertices[i] = v[i];
		boundingBox.expand(v[i]);
	}
	Math::Vector3d normal = Math::Vector3d::crossProduct(v[1] - v[0], v[2] - v[0]);
	normal.normalize();
	plane = Math::Plane(normal, -Math::Vector3d::dotProduct(normal, v[0]));
}

bool House::Triangle::intersectsLine(const Math::Vector3d &point, int axis) const {
	// Project everything along the axis
	const int u = axis == 0 ? 1 : 0;
	const int v = axis == 2 ? 1 : 2;
	const float pointU = point.getValue(u);
	const float pointV = point.getValue(v);

	float x[3];
	float y[3];
	for (int i = 0; i < 3; i++) {
		x[i] = vertices[i].getValue(u);
		y[i] = vertices[i].getValue(v);
	}
	if (pointU < MIN(x[0], MIN(x[1], x[2])) || pointU > MAX(x[0], MAX(x[1], x[2])) ||
			pointV < MIN(y[0], MIN(y[1], y[2])) || pointV > MAX(y[0], MAX(y[1], y[2])))
		return false;

	// The point must be on the same side of each edge as the opposite vertex
	for (int i = 0; i < 3; i++) {
		const int j = (i + 1) % 3;
		const int k = (i + 2) % 3;
		const float deltaX = x[j] - x[i];
		const float deltaY = y[j] - y[i];
		if (ABS(deltaX) > ABS(deltaY)) {
			const float slope = deltaY / deltaX;
			const float start = y[i] - slope * x[i];
			if ((slope * x[k] + start < y[k]) != (slope * pointU + start < pointV))
				return false;
		} else {
			const float slope = deltaX / deltaY;
			const float start = x[i] - slope * y[i];
			if ((slope * y[k] + start < x[k]) != (slope * pointV + start < pointU))
				return false;
		}
	}
	return true;
}

bool House::Triangle::intersectsCube(const Math::Vector3d &center, float halfSize) const {
	return MagicTurn::intersectsCube(vertices, 3, center, halfSize);
}

House::House(const Model &model) : _garden(-1) {
	const Common::Array<Model::Node> &nodes = model.getNodes();
	Common::Array<Math::Matrix4> pose;
	model.getPose(0, pose);

	// The children of the root node are the rooms, and their children are the contents of the rooms
	for (const Model::Node &node : nodes) {
		const bool isRoom = node.parent == 0;
		_nodeRooms.push_back(isRoom ? (int)_rooms.size() : -1);
		if (isRoom) {
			_rooms.push_back(Room());
			_rooms.back().name = node.name;
			_rooms.back().node = _nodeRooms.size() - 1;
			if (node.name.hasPrefix("o"))
				_garden = _rooms.size() - 1;
		}
	}
	if (_garden == -1)
		error("Could not find the garden");

	for (uint i = 1; i < nodes.size(); i++) {
		if (_nodeRooms[i] != -1)
			addRoom(model, i, pose[i]);
		else
			addRoomNode(model, i, pose[i]);
	}
}

void House::addTriangles(const Model &model, const Model::Batch &batch, const Math::Matrix4 &matrix, TriangleArray &triangles) {
	Math::Vector3d vertices[3];
	for (uint i = 0; i < batch.indexCount; i++) {
		const uint16 index = model.getIndices()[batch.firstIndex + i];
		vertices[i % 3] = model.getPositions()[batch.firstVertex + index];
		matrix.transform(&vertices[i % 3], true);
		if (i % 3 == 2)
			triangles.push_back(Triangle(vertices));
	}
}

void House::addRoom(const Model &model, int node, const Math::Matrix4 &matrix) {
	Room &room = _rooms[_nodeRooms[node]];
	const uint16 meshNumber = model.getNodes()[node].meshes[0];
	if (meshNumber == Model::kNone)
		return;

	const Model::Mesh &mesh = model.getMeshes()[meshNumber];
	for (int i = 0; i < mesh.batchCount; i++) {
		const Model::Batch &batch = model.getBatches()[mesh.firstBatch + i];
		if (!(batch.flags & Model::kBatchPortal)) {
			addTriangles(model, batch, matrix, room.triangles);
			continue;
		}

		// Each batch has only one of the two triangles
		if (room.portals.empty() || room.portals.back().triangles.size() >= 2) {
			room.portals.push_back(Portal());
			room.portals.back().room = batch.portalNode < _nodeRooms.size() ? _nodeRooms[batch.portalNode] : -1;
		}
		addTriangles(model, batch, matrix, room.portals.back().triangles);
	}
	for (const Portal &portal : room.portals) {
		if (portal.room == -1 || portal.triangles.size() != 2)
			error("Invalid portal in room %s", room.name.c_str());
	}
}

void House::addRoomNode(const Model &model, int nodeNumber, const Math::Matrix4 &matrix) {
	const Model::Node &node = model.getNodes()[nodeNumber];
	const int room = _nodeRooms[node.parent];
	if (room == -1 || node.meshes[0] == Model::kNone)
		return;

	TriangleArray triangles;
	const Model::Mesh &mesh = model.getMeshes()[node.meshes[0]];
	for (int i = 0; i < mesh.batchCount; i++)
		addTriangles(model, model.getBatches()[mesh.firstBatch + i], matrix, triangles);
	if (triangles.empty())
		return;

	if (node.name.hasPrefix("$")) {
		_rooms[room].zones.push_back({node.name, triangles});
		return;
	}
	Part part;
	part.node = nodeNumber;
	part.triangles = triangles;
	for (const Triangle &triangle : triangles) {
		for (const Math::Vector3d &vertex : triangle.vertices)
			part.boundingBox.expand(vertex);
	}
	_rooms[room].parts.push_back(part);
}

// Count the triangles that a line crosses on both sides of a point. Returns false if the line is parallel to one of them.
bool House::countIntersections(const TriangleArray &triangles, const Math::Vector3d &point, int axis, int &before, int &after) {
	const float kEpsilon = 1e-5f;
	for (const Triangle &triangle : triangles) {
		if (!triangle.intersectsLine(point, axis))
			continue;
		const float slope = triangle.plane._normal.getValue(axis);
		if (ABS(slope) < kEpsilon)
			return false;
		if (-triangle.plane.getSignedDistance(point) / slope < 0.0f)
			before++;
		else
			after++;
	}
	return true;
}

bool House::isInsideRoom(int room, const Math::Vector3d &point) const {
	// Both counts must be odd or even. When they are not the line crosses an edge, and another axis is needed.
	for (int axis = 2; axis >= 0; axis--) {
		int before = 0;
		int after = 0;
		bool valid = countIntersections(_rooms[room].triangles, point, axis, before, after);
		for (const Portal &portal : _rooms[room].portals)
			valid = valid && countIntersections(portal.triangles, point, axis, before, after);
		if (valid && before % 2 == after % 2)
			return before % 2 == 1;
	}
	return false;
}

int House::findRoom(const Math::Vector3d &point, int lastRoom) const {
	if (lastRoom != -1 && lastRoom != _garden && isInsideRoom(lastRoom, point))
		return lastRoom;
	for (uint i = 0; i < _rooms.size(); i++) {
		if ((int)i != _garden && isInsideRoom(i, point))
			return i;
	}
	return _garden;
}

const House::Zone *House::findZone(int room, const Math::Vector3d &point, float &depth) const {
	for (const Zone &zone : _rooms[room].zones) {
		depth = zone.triangles[0].plane.getSignedDistance(point);
		for (const Triangle &triangle : zone.triangles)
			depth = MIN(depth, triangle.plane.getSignedDistance(point));
		if (depth > 0.0f)
			return &zone;
	}
	return nullptr;
}

bool House::checkCollision(const TriangleArray &triangles, const BoundingBox &boundingBox, const Math::Vector3d &center,
		float halfSize, Math::Vector3d &normal) {
	for (const Triangle &triangle : triangles) {
		if (triangle.boundingBox.collides(boundingBox) && triangle.intersectsCube(center, halfSize)) {
			normal = triangle.plane._normal;
			return true;
		}
	}
	return false;
}

bool House::checkCollision(const Common::Array<Part> &parts, const BoundingBox &boundingBox, const Math::Vector3d &center,
		float halfSize, Math::Vector3d &normal) {
	for (const Part &part : parts) {
		if (part.boundingBox.collides(boundingBox) && checkCollision(part.triangles, boundingBox, center, halfSize, normal))
			return true;
	}
	return false;
}

bool House::checkCollision(int room, const Math::Vector3d &center, float halfSize, Math::Vector3d &normal) const {
	if (room == _garden)
		return false;

	const Math::Vector3d extent(halfSize, halfSize, halfSize);
	BoundingBox boundingBox;
	boundingBox.expand(center - extent);
	boundingBox.expand(center + extent);
	if (checkCollision(_rooms[room].triangles, boundingBox, center, halfSize, normal) ||
			checkCollision(_rooms[room].parts, boundingBox, center, halfSize, normal))
		return true;

	// The furniture of the next rooms can come through the portals
	for (const Portal &portal : _rooms[room].portals) {
		if (portal.room != _garden && checkCollision(_rooms[portal.room].parts, boundingBox, center, halfSize, normal))
			return true;
	}
	return false;
}

} // End of namespace MagicTurn
