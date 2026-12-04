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

// Represents a view frustum. Could be any type of frustum - perspective, orthographic, etc.
//
// A frustum is a pyramid shape with the top part cut off. This shape is usually used to
// represent the camera's view area.
//
#ifndef GK3_ENGINE_PRIMITIVES_FRUSTUM_H
#define GK3_ENGINE_PRIMITIVES_FRUSTUM_H

#include "Plane.h"

namespace GK3 {

class Matrix4;
class Vector3;

class Frustum
{
public:
    Frustum() = default;
    Frustum(const Matrix4& matrix);

    bool ContainsPoint(const Vector3& point) const;
    //Vector3 GetClosestPoint(const Vector3& point) const;

    // The frustum just consists of 6 planes forming the bounding area.
    // Plane normals are facing inwards.
    Plane near;
    Plane far;
    Plane left;
    Plane right;
    Plane bottom;
    Plane top;
};

} // namespace GK3

#endif
