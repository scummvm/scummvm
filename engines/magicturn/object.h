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

#ifndef MAGICTURN_OBJECT_H
#define MAGICTURN_OBJECT_H

#include "math/matrix4.h"
#include "math/vector3d.h"

namespace Common {
class Serializer;
}

namespace MagicTurn {

/**
 * Anything with a position in the house: the player, the camera, the characters and the items
 *
 * The y axis of the world points down. In its own space an object looks along the z axis, and the x axis is on its right.
 */
struct Object {
	Math::Vector3d position;
	Math::Vector3d angles; // Heading, pitch and roll in radians
	Math::Vector3d forward;
	Math::Vector3d up;
	Math::Vector3d right;

	int serial;         // Never used again, unlike the object numbers
	int model;          // -1 for the player and the camera
	int animationStart; // First frame of the current animation
	int frame;          // Relative to animationStart
	int room;           // -1 if not known yet
	bool visible;
	bool solid;
	int pathValue; // User value of the last path point

	// Object attached to a node of another one
	int holder;   // -1 for none
	int held;     // -1 for none
	int heldNode;

	// Textures of the materials that depend on the object
	int eyes;
	int mouth;
	int shadow;
	bool metal; // Use environment mapping

	Object();
	void syncGame(Common::Serializer &s);

	void setAngles(const Math::Vector3d &newAngles);

	/** Get the angles needed to look at a point, with a given down direction */
	Math::Vector3d getAnglesTo(const Math::Vector3d &target, const Math::Vector3d &down) const;

	/** Rotate the object around its own axes */
	void rotate(const Math::Vector3d &rotation);

	Math::Vector3d toWorldSpace(const Math::Vector3d &direction) const;
	Math::Vector3d toObjectSpace(const Math::Vector3d &direction) const;
	Math::Matrix4 getMatrix() const;

	static Math::Vector3d getAnglesFromAxes(const Math::Vector3d &forward, const Math::Vector3d &up);

	/** Get the shortest rotation between two sets of angles */
	static Math::Vector3d getShortestRotation(const Math::Vector3d &from, const Math::Vector3d &to);

private:
	static void getAxesFromAngles(const Math::Vector3d &angles, Math::Vector3d &forward, Math::Vector3d &up);
};

} // End of namespace MagicTurn

#endif // MAGICTURN_OBJECT_H
