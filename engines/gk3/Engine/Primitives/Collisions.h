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

// A static class to easily access collision checks between a variety of primitives.
//
#ifndef GK3_ENGINE_PRIMITIVES_COLLISIONS_H
#define GK3_ENGINE_PRIMITIVES_COLLISIONS_H

#include "common/str.h"

#include "gk3/Engine/Math/MathUtil.h"

#include "math/aabb.h"
#include "math/line3d.h"
#include "math/ray.h"
#include "math/vector2d.h"
#include "math/vector3d.h"

namespace GK3 {

class Actor;
class Frustum;
class Rect;
class Sphere;
class Triangle;

struct RaycastHit {
	// The "t" value at which the hit occurred.
	float t = MathUtil::kFloatMax;

	// A name/identifier for the thing hit.
	Common::String name;

	// An actor hit.
	Actor *actor = nullptr;
};

//
// Intersection tests between various primitives that Math:: (ScummVM's math library) does not offer.
// These are all "instantaneous" point-in-time checks between the two primitives.
//
// All functions return true/false (did they interect or not?).
// Most functions also have out params for retrieving: point of intersection, "t values" to calculate point of intersection, offset to stop intersection, etc.
//
namespace Intersect {
// Sphere
bool TestSphereTriangle(const Sphere &s, const Triangle &t, Math::Vector3d &intersection);

// Ray
// Math::AABB::intersectAABB/Math::Ray::intersectTriangle can't be used for these: the first has no "t" result, and the second rejects hits at t < 1e-6 and has no "u"/"v" results.
bool TestRayAABB(const Math::Ray &r, const Math::AABB &aabb, float &outRayT);
bool TestRayTriangle(const Math::Ray &r, const Math::Vector3d &p0, const Math::Vector3d &p1, const Math::Vector3d &p2, float &outRayT);
bool TestRayTriangle(const Math::Ray &r, const Math::Vector3d &p0, const Math::Vector3d &p1, const Math::Vector3d &p2, float &outRayT, float &outU, float &outV);

// Line
bool LineSegmentRect2D(const Rect &rect, const Math::Vector2d &lineP0, const Math::Vector2d &lineP1, float &outLineEnterT, float &outLineExitT);

// Frustum
bool TestFrustumLineSegment(const Frustum &f, const Math::Line3d &ls);
} // namespace Intersect

//
// Collision tests are focused on continuous checks against one or more moving objects.
//
// Collision functions are also a bit different because they'll usually ignore pre-existing intersections and just focus on future intersections.
// If you need to know if something is intersecting RIGHT NOW, use Intersect functions.
// If you want to stop a moving object from going through something, use Collision functions.
//
namespace Collide {
bool SphereTriangle(const Sphere &sphere, const Triangle &triangle, const Math::Vector3d &sphereVelocity, float &outSphereT, Math::Vector3d &outCollisionNormal);
}

} // namespace GK3

#endif
