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

#ifndef MAGICTURN_FLIGHT_H
#define MAGICTURN_FLIGHT_H

#include "math/vector3d.h"

#include "magicturn/collision.h"

namespace MagicTurn {

struct Input;
struct Object;

/**
 * The flight of the player, with inertia and collisions
 *
 * It contains what the games of the series do in the same way. All the speeds are per game step.
 */
class Flight {
public:
	struct Controls {
		bool moveForward;
		bool moveBackward;
		bool strafeLeft;
		bool strafeRight;
		bool turnLeft;
		bool turnRight;
		bool lookUp;
		bool lookDown;
		int mouseX;
		int mouseY;

		Controls(const Input &input, bool invertY);
	};

	virtual ~Flight() {}

	void stop();

protected:
	virtual Collision checkCollision(Object &player) const = 0;

	static float accelerate(float speed, bool increase, float acceleration, float braking);

	/** Move the player, unless there is a collision */
	bool tryMove(Object &player, const Math::Vector3d &movement);

	/** Get as close as possible to the obstacle, with smaller and smaller steps */
	void approachObstacle(Object &player, const Math::Vector3d &firstStep, int maxSteps);

	/** Returns the normal of the wall, which points to the other side of it */
	Math::Vector3d slideAlongWall(Object &player, const Math::Vector3d &movement);

	/** Slowly remove the roll, unless the player is looking straight up or down. Nothing moves up to minRotation. */
	static void levelHead(Object &player, const Math::Vector3d &down, float speed, float minRotation);

	Math::Vector3d _velocity;        // In the space of the player
	Math::Vector3d _angularVelocity; // Heading, pitch and roll
	Collision _collision; // The last one
};

} // End of namespace MagicTurn

#endif // MAGICTURN_FLIGHT_H
