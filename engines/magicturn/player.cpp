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

#include "magicturn/player.h"
#include "magicturn/serializer.h"

namespace MagicTurn {

static const float kPlayerRadius = 7.0f;

Player::Player(World &world, Common::RandomSource &rnd) : _maxSpeed(7.0f), _mouseSensitivity(1e-4f),
		_world(world), _rnd(rnd), _collisionMode(World::kCollideAll) {
}

void Player::syncGame(Common::Serializer &s) {
	s.syncAsFloatLE(_maxSpeed);
	s.syncAsFloatLE(_mouseSensitivity);
	syncVector(s, _velocity);
	syncVector(s, _angularVelocity);
}

Collision Player::checkCollision(Object &player) const {
	return _world.checkCollision(player, kPlayerRadius, _collisionMode);
}

void Player::update(const Controls &controls) {
	const float kFriction = 0.972f;
	Object &player = *_world.getObject(World::kPlayer);

	applyControls(controls);
	Math::Vector3d movement = _velocity;
	const float speed = movement.getMagnitude();
	if (speed > _maxSpeed)
		movement *= _maxSpeed / speed;
	// The original ignores the roll, which only changes after a strong push
	const Math::Vector3d rotation(_angularVelocity.x(), _angularVelocity.y(), 0.0f);

	// This changes the velocity, so it has an effect from the next step
	_collisionMode = World::kCollideAll;
	_collision = _world.checkCollision(player, kPlayerRadius, World::kCollideObjects);
	if (_collision.type == Collision::kObject)
		escapeFromObject(player);

	move(player, player.toWorldSpace(movement));
	player.rotate(rotation);
	levelHead(player, Math::Vector3d(0.0f, 1.0f, 0.0f), 0.00834f, 0.0096f);
	_velocity *= kFriction;
	_angularVelocity *= kFriction;
}

void Player::applyControls(const Controls &controls) {
	const float kAcceleration = 1.04f;
	const float kBraking = 0.928f;
	const float kKeySensitivity = 3.84e-4f;

	if (controls.strafeLeft)
		_velocity.x() = accelerate(_velocity.x(), false, kAcceleration, kBraking);
	if (controls.strafeRight)
		_velocity.x() = accelerate(_velocity.x(), true, kAcceleration, kBraking);
	if (controls.moveForward)
		_velocity.z() = accelerate(_velocity.z(), true, kAcceleration, kBraking);
	if (controls.moveBackward)
		_velocity.z() = accelerate(_velocity.z(), false, kAcceleration, kBraking);
	for (int i = 0; i < 3; i++)
		_velocity.setValue(i, CLIP(_velocity.getValue(i), -_maxSpeed, _maxSpeed));

	_angularVelocity.x() += (controls.turnLeft - controls.turnRight) * kKeySensitivity - controls.mouseX * _mouseSensitivity;
	_angularVelocity.y() += (controls.lookDown - controls.lookUp) * kKeySensitivity - controls.mouseY * _mouseSensitivity;
}

// Push the player out of an object that has moved over them. A strong push also makes them spin.
void Player::escapeFromObject(Object &player) {
	const float kMaxPush = 7.0f;
	const float kStrongPush = 2.0f;
	const float kMaxSpin = 0.03f;
	const uint kRandomMax = 0x7FFF;

	Math::Vector3d direction = player.position - _collision.center;
	const float distance = direction.getMagnitude();
	const float push = MIN((_collision.radius + kPlayerRadius - distance + 1.0f) * 0.1f, kMaxPush);
	direction.normalize();
	_velocity = player.toObjectSpace(direction) * push;
	_collisionMode = World::kCollideWalls;
	if (push > kStrongPush) {
		for (int i = 0; i < 3; i++) {
			const float spin = ((float)_rnd.getRandomNumber(kRandomMax) / kRandomMax - 0.5f) * kMaxSpin;
			_angularVelocity.setValue(i, _angularVelocity.getValue(i) + spin);
		}
	}
}

void Player::move(Object &player, const Math::Vector3d &movement) {
	const Math::Vector3d start = player.position;
	player.position += movement;
	_collision = checkCollision(player);
	if (_collision.type == Collision::kNone)
		return;

	player.position = start;
	approachObstacle(player, movement * 0.2f, 9);
	if (_collision.type == Collision::kWall)
		slideAlongWall(player, movement);
	else
		slideAroundObject(player, movement);
}

void Player::slideAroundObject(Object &player, const Math::Vector3d &movement) {
	const float kObjectDistance = 0.01f;
	Math::Vector3d normal = player.position - _collision.center;
	normal.normalize();
	const Math::Vector3d side = Math::Vector3d::crossProduct(movement, normal);
	tryMove(player, normal * kObjectDistance + Math::Vector3d::crossProduct(normal, side) * 0.1f);
}

} // End of namespace MagicTurn
