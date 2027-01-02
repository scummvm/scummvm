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

#ifndef MAGICTURN_COLLISION_H
#define MAGICTURN_COLLISION_H

#include "math/vector3d.h"

namespace MagicTurn {

struct Collision {
	enum Type {
		kNone,
		kWall,
		kObject
	};

	Type type;
	Math::Vector3d normal; // Of the wall
	Math::Vector3d center; // Bounding sphere of the object
	float radius;

	Collision() : type(kNone), radius(0.0f) {}
};

/**
 * Check if a convex polygon passes through a cube
 *
 * @param halfSize	half the length of an edge of the cube
 */
bool intersectsCube(const Math::Vector3d *vertices, int vertexCount, const Math::Vector3d &center, float halfSize);

} // End of namespace MagicTurn

#endif // MAGICTURN_COLLISION_H
