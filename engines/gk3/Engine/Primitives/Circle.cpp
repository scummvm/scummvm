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

#include "gk3/Engine/Primitives/Circle.h"

namespace GK3 {

Circle::Circle(const Vector2& center, float radius) :
    center(center),
    radius(radius)
{
    // Radius must not be negative.
    this->radius = Math::Max(0.0f, radius);
}

bool Circle::ContainsPoint(const Vector2& point) const
{
    // I *think* a point ON the surface of the sphere should be considered contained in the sphere...
    return (point - center).GetLengthSq() <= radius * radius;
}

Vector2 Circle::GetClosestSurfacePoint(const Vector2& point) const
{
    return center + ((point - center).Normalize() * radius);
}

} // namespace GK3
