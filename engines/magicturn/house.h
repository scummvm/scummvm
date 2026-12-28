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

#ifndef MAGICTURN_HOUSE_H
#define MAGICTURN_HOUSE_H

#include "common/array.h"
#include "common/str.h"

#include "math/matrix4.h"
#include "math/plane.h"
#include "math/vector3d.h"

#include "magicturn/model.h"

namespace MagicTurn {

/**
 * The rooms of the house, used for the collisions and for the visibility
 *
 * A room is a closed volume, bounded by its walls and by the portals to the other rooms. The garden is
 * the room of everything that is outside, and it has no collisions.
 */
class House {
public:
	/**
	 * An axis-aligned bounding box, slightly larger than its contents
	 *
	 * The coordinates have 16 bits as in the original, where they overflow in one of the air ducts. With Math::AABB
	 * the player would collide with walls that the original ignores.
	 */
	struct BoundingBox {
		int16 min[3];
		int16 max[3];

		BoundingBox();
		void expand(const Math::Vector3d &point);
		bool collides(const BoundingBox &other) const;
	};

	struct Triangle {
		Math::Vector3d vertices[3];
		Math::Plane plane;
		BoundingBox boundingBox;

		explicit Triangle(const Math::Vector3d *v);

		/** Check if a line parallel to an axis passes through the triangle */
		bool intersectsLine(const Math::Vector3d &point, int axis) const;

		/** @param halfSize	half the length of an edge of the cube */
		bool intersectsCube(const Math::Vector3d &center, float halfSize) const;
	};

	typedef Common::Array<Triangle> TriangleArray;

	/** A piece of furniture */
	struct Part {
		int node; // Of the house model
		TriangleArray triangles;
		BoundingBox boundingBox;
	};

	/** An opening between two rooms, made of two triangles */
	struct Portal {
		int room; // On the other side
		TriangleArray triangles;
	};

	/** A convex volume of a room with its own lights */
	struct Zone {
		Common::String name;
		TriangleArray triangles;
	};

	struct Room {
		Common::String name;
		int node; // Of the house model
		TriangleArray triangles;
		Common::Array<Part> parts;
		Common::Array<Portal> portals;
		Common::Array<Zone> zones;
	};

	explicit House(const Model &model);

	uint getRoomCount() const { return _rooms.size(); }
	const Room &getRoom(int number) const { return _rooms[number]; }
	int getGarden() const { return _garden; }

	bool isInsideRoom(int room, const Math::Vector3d &point) const;

	/**
	 * Find the room of a point
	 *
	 * @param lastRoom	first room to check, or -1
	 */
	int findRoom(const Math::Vector3d &point, int lastRoom) const;

	/**
	 * Find the zone of a point, or return nullptr
	 *
	 * @param depth	set to the distance from the border of the zone
	 */
	const Zone *findZone(int room, const Math::Vector3d &point, float &depth) const;

	/**
	 * Check the collision of a cube with the walls and with the furniture
	 *
	 * @param normal	set to the normal of the first triangle that intersects the cube
	 */
	bool checkCollision(int room, const Math::Vector3d &center, float halfSize, Math::Vector3d &normal) const;

private:
	void addRoom(const Model &model, int node, const Math::Matrix4 &matrix);
	void addRoomNode(const Model &model, int node, const Math::Matrix4 &matrix);

	static void addTriangles(const Model &model, const Model::Batch &batch, const Math::Matrix4 &matrix, TriangleArray &triangles);
	static bool countIntersections(const TriangleArray &triangles, const Math::Vector3d &point, int axis, int &before, int &after);
	static bool checkCollision(const TriangleArray &triangles, const BoundingBox &boundingBox, const Math::Vector3d &center,
			float halfSize, Math::Vector3d &normal);
	static bool checkCollision(const Common::Array<Part> &parts, const BoundingBox &boundingBox, const Math::Vector3d &center,
			float halfSize, Math::Vector3d &normal);

	Common::Array<Room> _rooms;
	Common::Array<int> _nodeRooms; // For each node of the model, -1 if it is not a room
	int _garden;
};

} // End of namespace MagicTurn

#endif // MAGICTURN_HOUSE_H
