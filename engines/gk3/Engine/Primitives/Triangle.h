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

#include "math/vector3d.h"

namespace GK3 {

class Triangle {
public:
	Triangle() = default;
	Triangle(const Math::Vector3d &p0, const Math::Vector3d &p1, const Math::Vector3d &p2);

	Math::Vector3d &operator[](int i) { return i == 0 ? p0 : (i == 1 ? p1 : p2); }
	const Math::Vector3d &operator[](int i) const { return i == 0 ? p0 : (i == 1 ? p1 : p2); }

	Math::Vector3d GetNormal(bool clockwise = true, bool leftHanded = true) const;
	Math::Vector3d GetCenter() const;
	bool ContainsPoint(const Math::Vector3d &point) const;
	Math::Vector3d GetClosestPoint(const Math::Vector3d &point) const;

	// Triangle tests may need to be done on hundreds or thousands of triangles per frame.
	// It may be desirable to utilize triangle algorithms without creating a triangle instance.
	static Math::Vector3d GetNormal(const Math::Vector3d &p0, const Math::Vector3d &p1, const Math::Vector3d &p2, bool clockwise = true, bool leftHanded = true);
	static bool ContainsPoint(const Math::Vector3d &p0, const Math::Vector3d &p1, const Math::Vector3d &p2, const Math::Vector3d &point);
	static Math::Vector3d GetClosestPoint(const Math::Vector3d &p0, const Math::Vector3d &p1, const Math::Vector3d &p2, const Math::Vector3d &point);

	// A triangle consists of three points.
	// This class doesn't guarantee these points are valid/collinear (in fact, the default constructor gives an invalid triangle!).
	// These points are assumed to be in clockwise order:
	// p0 is the top vertex, p1 is the bottom right vertex, and p2 is the bottom left vertex.
	Math::Vector3d p0;
	Math::Vector3d p1;
	Math::Vector3d p2;
};

} // namespace GK3

#endif
