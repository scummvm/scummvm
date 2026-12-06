/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// A heading is a yaw-only rotation (about the y-axis).
//
#ifndef GK3_GK3_HEADING_H
#define GK3_GK3_HEADING_H

#include "common/str.h"

#include "gk3/Engine/Math/MathUtil.h"
#include "math/angle.h"
#include "math/quat.h"
#include "math/vector3d.h"

namespace GK3 {

class Heading {
public:
	// Represents a "no heading" or "invalid heading" option.
	static Heading None;

	// Headings are currently implemented as immutable objects.
	// So, you can't modify a heading - you can only create a new one.
	static Heading FromRadians(float radians);
	static Heading FromDegrees(float degrees);
	static Heading FromDirection(const Math::Vector3d &direction);
	static Heading FromQuaternion(const Math::Quaternion &quaternion);

	float ToDegrees() const { return Math::rad2deg(mRadians); }
	float ToRadians() const { return mRadians; }
	Math::Quaternion ToQuaternion() const { return Math::Quaternion(MathUtil::Vector3UnitY(), Math::Angle::fromRadians(mRadians)); }
	Math::Vector3d ToDirection() const { return MathUtil::Normalized(Math::Vector3d(sinf(mRadians), 0.0f, cosf(mRadians))); }

	bool IsValid() const { return mRadians >= 0.0f && mRadians <= MathUtil::k2Pi; }

	Common::String ToString() const { return Common::String::format("%f", ToDegrees()); }

private:
	// A heading is represented as an angle 0 to 2PI.
	// Default of -1 represents an invalid/unset heading.
	float mRadians = -1.0f;

	Heading() = default;
	void SetRadians(float radians);
};

} // namespace GK3

#endif
