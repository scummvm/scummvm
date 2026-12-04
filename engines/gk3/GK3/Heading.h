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

#include <iostream>
#include <string>

#include "GMath.h"
#include "Quaternion.h"
#include "Vector3.h"

namespace GK3 {

class Heading
{
public:
    // Represents a "no heading" or "invalid heading" option.
    static Heading None;

    // Headings are currently implemented as immutable objects.
    // So, you can't modify a heading - you can only create a new one.
    static Heading FromRadians(float radians);
    static Heading FromDegrees(float degrees);
    static Heading FromDirection(const Vector3& direction);
    static Heading FromQuaternion(const Quaternion& quaternion);

    float ToDegrees() const { return Math::ToDegrees(mRadians); }
    float ToRadians() const { return mRadians; }
    Quaternion ToQuaternion() const { return Quaternion(Vector3::UnitY, mRadians); }
    Vector3 ToDirection() const { return Vector3::Normalize(Vector3(Math::Sin(mRadians), 0.0f, Math::Cos(mRadians)));  }

    bool IsValid() const { return mRadians >= 0.0f && mRadians <= Math::k2Pi; }

    std::string ToString() const { return std::to_string(ToDegrees()); }

private:
    // A heading is represented as an angle 0 to 2PI.
    // Default of -1 represents an invalid/unset heading.
    float mRadians = -1.0f;

    Heading() = default;
    void SetRadians(float radians);
};

std::ostream& operator<<(std::ostream& os, const Heading& h);

} // namespace GK3

#endif
