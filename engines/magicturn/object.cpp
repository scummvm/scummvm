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

#include "common/scummsys.h"

#include "magicturn/object.h"
#include "magicturn/serializer.h"

namespace MagicTurn {

Object::Object() : serial(0), model(-1), animationStart(0), frame(0), room(-1), visible(true), solid(true), pathValue(0),
		holder(-1), held(-1), heldNode(-1), eyes(0), mouth(0), shadow(0), metal(false) {
	setAngles(Math::Vector3d());
}

void Object::syncGame(Common::Serializer &s) {
	syncVector(s, position);
	syncVector(s, angles);
	syncVector(s, forward);
	syncVector(s, up);
	syncVector(s, right);
	s.syncAsSint32LE(serial);
	s.syncAsSint32LE(model);
	s.syncAsSint32LE(animationStart);
	s.syncAsSint32LE(frame);
	s.syncAsSint32LE(room);
	s.syncAsByte(visible);
	s.syncAsByte(solid);
	s.syncAsSint32LE(pathValue);
	s.syncAsSint32LE(holder);
	s.syncAsSint32LE(held);
	s.syncAsSint32LE(heldNode);
	s.syncAsSint32LE(eyes);
	s.syncAsSint32LE(mouth);
	s.syncAsSint32LE(shadow);
	s.syncAsByte(metal);
}

void Object::getAxesFromAngles(const Math::Vector3d &angles, Math::Vector3d &forward, Math::Vector3d &up) {
	const float sinHeading = sinf(angles.x());
	const float cosHeading = cosf(angles.x());
	const float sinPitch = sinf(angles.y());
	const float cosPitch = cosf(angles.y());
	const float sinRoll = sinf(angles.z());
	const float cosRoll = cosf(angles.z());
	forward.set(-sinHeading * cosRoll - sinPitch * cosHeading * sinRoll,
	            -sinHeading * sinRoll + sinPitch * cosHeading * cosRoll,
	            cosPitch * cosHeading);
	up.set(sinRoll * cosPitch, -cosRoll * cosPitch, sinPitch);
}

Math::Vector3d Object::getAnglesFromAxes(const Math::Vector3d &forward, const Math::Vector3d &up) {
	const float kEpsilon = 1e-6f;
	const float kThreeQuarters = 1.5f * (float)M_PI;

	// Remove the roll, then the pitch, so that only the heading remains
	float roll = 0.0f;
	float x = forward.x();
	float y = forward.y();
	float upY = up.y();
	if (up.x() * up.x() + up.y() * up.y() > kEpsilon) {
		roll = kThreeQuarters - atan2f(up.y(), up.x());
		x = forward.x() * cosf(roll) - forward.y() * sinf(roll);
		y = forward.x() * sinf(roll) + forward.y() * cosf(roll);
		upY = up.x() * sinf(roll) + up.y() * cosf(roll);
	}
	const float pitch = kThreeQuarters - atan2f(upY, up.z());
	const float z = forward.z() * cosf(pitch) - y * sinf(pitch);
	const float heading = (float)M_PI_2 - atan2f(z, x);
	return Math::Vector3d(-heading, -pitch, -roll);
}

// Uses the units of the original, because their rounding decides the direction of half a turn
Math::Vector3d Object::getShortestRotation(const Math::Vector3d &from, const Math::Vector3d &to) {
	const int kFullTurn = 0x10000;
	const float kUnitsPerRadian = kFullTurn / (2.0f * (float)M_PI);
	Math::Vector3d rotation;
	for (int i = 0; i < 3; i++) {
		int difference = (int)(to.getValue(i) * kUnitsPerRadian) & (kFullTurn - 1);
		difference -= (int)(from.getValue(i) * kUnitsPerRadian) & (kFullTurn - 1);
		if (difference >= kFullTurn / 2)
			difference -= kFullTurn;
		else if (difference <= -kFullTurn / 2)
			difference += kFullTurn;
		rotation.setValue(i, difference / kUnitsPerRadian);
	}
	return rotation;
}

void Object::setAngles(const Math::Vector3d &newAngles) {
	angles = newAngles;
	getAxesFromAngles(angles, forward, up);
	right = Math::Vector3d::crossProduct(forward, up);
}

Math::Vector3d Object::getAnglesTo(const Math::Vector3d &target, const Math::Vector3d &down) const {
	const Math::Vector3d direction = target - position;
	return getAnglesFromAxes(direction, Math::Vector3d::crossProduct(direction, Math::Vector3d::crossProduct(direction, down)));
}

void Object::rotate(const Math::Vector3d &rotation) {
	// The axes may contain the rounding errors of the previous rotations, which would grow
	setAngles(angles);
	const Math::Matrix4 matrix = getMatrix();
	getAxesFromAngles(rotation, forward, up);
	matrix.transform(&forward, false);
	matrix.transform(&up, false);
	right = Math::Vector3d::crossProduct(forward, up);
	angles = getAnglesFromAxes(forward, up);
}

Math::Vector3d Object::toWorldSpace(const Math::Vector3d &direction) const {
	return right * direction.x() - up * direction.y() + forward * direction.z();
}

Math::Vector3d Object::toObjectSpace(const Math::Vector3d &direction) const {
	return Math::Vector3d(right.dotProduct(direction), -up.dotProduct(direction), forward.dotProduct(direction));
}

Math::Matrix4 Object::getMatrix() const {
	Math::Matrix4 matrix;
	for (int row = 0; row < 3; row++) {
		matrix(row, 0) = right.getValue(row);
		matrix(row, 1) = -up.getValue(row);
		matrix(row, 2) = forward.getValue(row);
	}
	matrix.setPosition(position);
	return matrix;
}

} // End of namespace MagicTurn
