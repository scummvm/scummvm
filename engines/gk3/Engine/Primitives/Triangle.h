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

// A triangle is three non-collinear points.
//
#ifndef GK3_ENGINE_PRIMITIVES_TRIANGLE_H
#define GK3_ENGINE_PRIMITIVES_TRIANGLE_H

#include "Vector3.h"

namespace GK3 {

class Triangle
{
public:
    Triangle() = default;
    Triangle(const Vector3& p0, const Vector3& p1, const Vector3& p2);

    Vector3& operator[](int i) { return (&p0)[i]; }
    const Vector3& operator[](int i) const { return (&p0)[i]; }

    Vector3 GetNormal(bool clockwise = true, bool leftHanded = true) const;
    Vector3 GetCenter() const;

    bool ContainsPoint(const Vector3& point) const;
    Vector3 GetClosestPoint(const Vector3& point) const;

    // Triangle tests may need to be done on hundreds or thousands of triangles per frame.
    // It may be desirable to utilize triangle algorithms without creating a triangle instance.
    static Vector3 GetNormal(const Vector3& p0, const Vector3& p1, const Vector3& p2, bool clockwise = true, bool leftHanded = true);
    static bool ContainsPoint(const Vector3& p0, const Vector3& p1, const Vector3& p2, const Vector3& point);
    static Vector3 GetClosestPoint(const Vector3& p0, const Vector3& p1, const Vector3& p2, const Vector3& point);

    // A triangle consists of three points.
    // This class doesn't guarantee these points are valid/collinear (in fact, the default constructor gives an invalid triangle!).
    // These points are assumed to be in clockwise order:
    // p0
    // | \
    // |  \
    // |   \
    // p2---p1
    Vector3 p0;
    Vector3 p1;
    Vector3 p2;
};

} // namespace GK3

#endif
