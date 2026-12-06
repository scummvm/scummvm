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

// Helpers for ScummVM's math primitives (Math::AABB, Math::Plane, Math::Ray, Math::Line3d) that ScummVM does not provide.
//
#ifndef GK3_ENGINE_PRIMITIVES_PRIMITIVEUTIL_H
#define GK3_ENGINE_PRIMITIVES_PRIMITIVEUTIL_H

#include "math/aabb.h"
#include "math/line3d.h"
#include "math/plane.h"
#include "math/ray.h"
#include "math/vector3d.h"

namespace GK3 {

namespace PrimitiveUtil {

// AABB
// Math::AABB has no way to create a box from a center, and a default-constructed Math::AABB is invalid (empty) rather than a zero-size box at the origin.
Math::AABB AABBFromPoints(const Math::Vector3d &pointA, const Math::Vector3d &pointB);
Math::AABB AABBFromCenterAndExtents(const Math::Vector3d &center, const Math::Vector3d &extents);
Math::AABB AABBFromCenterAndSize(const Math::Vector3d &center, const Math::Vector3d &size);
Math::Vector3d GetCenter(const Math::AABB &aabb);

// Plane
// The plane's normal is assumed to be normalized. A point on the front side of the plane has positive signed distance.
Math::Plane PlaneFromNormalAndPoint(const Math::Vector3d &normal, const Math::Vector3d &point);

// Assumes a clockwise winding order for the points.
Math::Plane PlaneFromPoints(const Math::Vector3d &p0, const Math::Vector3d &p1, const Math::Vector3d &p2);
Math::Vector3d GetClosestPoint(const Math::Plane &plane, const Math::Vector3d &point);

// Ray
Math::Vector3d GetPoint(const Math::Ray &ray, float t);

// Line segment (Math::Line3d)
Math::Vector3d GetPoint(const Math::Line3d &lineSegment, float t);
Math::Vector3d GetClosestPoint(const Math::Line3d &lineSegment, const Math::Vector3d &point);

} // namespace PrimitiveUtil

} // namespace GK3

#endif
