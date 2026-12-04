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

// A sphere in 3D space.
//
#ifndef GK3_ENGINE_PRIMITIVES_SPHERE_H
#define GK3_ENGINE_PRIMITIVES_SPHERE_H

#include "math/vector3d.h"

namespace GK3 {

class Sphere {
public:
	Sphere() = default;
	Sphere(const Math::Vector3d &center, float radius);

	bool ContainsPoint(const Math::Vector3d &point) const;
	Math::Vector3d GetClosestSurfacePoint(const Math::Vector3d &point) const;

	// Sphere is defined as just a center point and radius.
	Math::Vector3d center;
	float radius = 0.0f;
};

} // namespace GK3

#endif
