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

#include "common/util.h"

#include "magicturn/flight.h"
#include "magicturn/input.h"
#include "magicturn/object.h"

namespace MagicTurn {

Flight::Controls::Controls(const Input &input, bool invertY) :
		moveForward(input.keys[kActionMoveForward] || (input.mouseButtons & Input::kLeftButton)),
		moveBackward(input.keys[kActionMoveBackward] || (input.mouseButtons & Input::kRightButton)),
		strafeLeft(input.keys[kActionStrafeLeft]), strafeRight(input.keys[kActionStrafeRight]),
		turnLeft(input.keys[kActionTurnLeft]), turnRight(input.keys[kActionTurnRight]),
		lookUp(input.keys[kActionLookUp]), lookDown(input.keys[kActionLookDown]),
		mouseX(input.mouseX), mouseY(invertY ? -input.mouseY : input.mouseY) {
}

void Flight::stop() {
	_velocity.set(0.0f, 0.0f, 0.0f);
	_angularVelocity.set(0.0f, 0.0f, 0.0f);
}

float Flight::accelerate(float speed, bool increase, float acceleration, float braking) {
	const float kInitialSpeed = 0.5f;
	if (ABS(speed) < kInitialSpeed)
		speed = increase ? kInitialSpeed : -kInitialSpeed;
	return speed * ((speed < 0.0f) != increase ? acceleration : braking);
}

bool Flight::tryMove(Object &player, const Math::Vector3d &movement) {
	const Math::Vector3d start = player.position;
	player.position += movement;
	const Collision collision = checkCollision(player);
	if (collision.type == Collision::kNone)
		return true;
	_collision = collision;
	player.position = start;
	return false;
}

void Flight::approachObstacle(Object &player, const Math::Vector3d &firstStep, int maxSteps) {
	const int kIterations = 3;
	Math::Vector3d step = firstStep;
	for (int i = 0; i < kIterations; i++) {
		int count = 0;
		while (count < maxSteps && tryMove(player, step))
			count++;
		if (count == maxSteps)
			return;
		step *= 0.2f;
	}
}

Math::Vector3d Flight::slideAlongWall(Object &player, const Math::Vector3d &movement) {
	const float kMinSquareLength = 0.001f;
	const float kMinLength = 0.001f;
	const float kWallDistance = 0.01f;

	Math::Vector3d normal = _collision.normal;
	if (Math::Vector3d::dotProduct(normal, movement) < 0.0f)
		normal = -normal;
	const Math::Vector3d side = Math::Vector3d::crossProduct(movement, normal);
	const Math::Vector3d slide = Math::Vector3d::crossProduct(normal, side) * 0.1f - normal * kWallDistance;
	if (slide.getSquareMagnitude() < kMinSquareLength || tryMove(player, slide) || _collision.type != Collision::kWall)
		return normal;

	// There is a second wall, so slide along the edge between them
	Math::Vector3d edge = Math::Vector3d::crossProduct(normal, _collision.normal);
	if (edge.getMagnitude() < kMinLength)
		return normal;
	edge.normalize();
	const Math::Vector3d edgeSlide = edge * Math::Vector3d::dotProduct(edge, slide);
	Math::Vector3d edgeSide = Math::Vector3d::crossProduct(movement, edgeSlide);
	if (edgeSide.getMagnitude() < kMinLength)
		return normal;
	edgeSide.normalize();
	tryMove(player, edgeSlide + Math::Vector3d::crossProduct(edgeSide, edgeSlide) * kWallDistance);
	return normal;
}

void Flight::levelHead(Object &player, const Math::Vector3d &down, float speed, float minRotation) {
	const float kMaxSlope = 0.985f;
	const float slope = ABS(Math::Vector3d::dotProduct(down, player.forward));
	if (slope > kMaxSlope)
		return;

	const Math::Vector3d up = Math::Vector3d::crossProduct(player.forward, Math::Vector3d::crossProduct(player.forward, down));
	const Math::Vector3d rotation = Object::getShortestRotation(player.angles, Object::getAnglesFromAxes(player.forward, up));
	if (ABS(rotation.x()) > minRotation || ABS(rotation.y()) > minRotation || ABS(rotation.z()) > minRotation)
		player.setAngles(player.angles + rotation * ((1.1f - slope) * speed));
}

} // End of namespace MagicTurn
