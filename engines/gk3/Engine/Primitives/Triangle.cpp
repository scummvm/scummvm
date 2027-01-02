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

#include "gk3/Engine/Primitives/Triangle.h"

#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Primitives/PrimitiveUtil.h"

namespace GK3 {

Triangle::Triangle(const Math::Vector3d &p0_, const Math::Vector3d &p1_, const Math::Vector3d &p2_) : p0(p0_),
																									  p1(p1_),
																									  p2(p2_) {
}

Math::Vector3d Triangle::GetNormal(bool clockwise, bool leftHanded) const {
	return GetNormal(p0, p1, p2, clockwise, leftHanded);
}

Math::Vector3d Triangle::GetCenter() const {
	return (p0 + p1 + p2) / 3.0f;
}

bool Triangle::ContainsPoint(const Math::Vector3d &point) const {
	return ContainsPoint(p0, p1, p2, point);
}

Math::Vector3d Triangle::GetClosestPoint(const Math::Vector3d &point) const {
	return GetClosestPoint(p0, p1, p2, point);
}

/*static*/ Math::Vector3d Triangle::GetNormal(const Math::Vector3d &p0, const Math::Vector3d &p1, const Math::Vector3d &p2, bool clockwise, bool leftHanded) {
	// Get two vectors defining a plane with this triangle in it.
	Math::Vector3d v1 = p1 - p0;
	Math::Vector3d v2 = p2 - p0;

	// We're assuming that the points of this triangle (p0, p1, p2) are specified in clockwise winding order.
	// Why? Following OpenGL convention: three points in order are considered clockwise.
	// We are also assuming a left-handed coordinate system.
	// Why? Because coordinate systems in this engine are usually left-handed.
	// With those assumptions, the front-facing normal is v1xv2.
	Math::Vector3d normal = MathUtil::Normalized(Math::Vector3d::crossProduct(v1, v2));

	// Now, our assumptions may be wrong.
	// If our points are counter-clockwise, we need to flip the normal.
	// If our coordinate system is right-handed, we need to flip the normal.
	// If both counter-clockwise and right-handed, we flip it twice...and get the original result :P.
	return normal * (clockwise ? 1.0f : -1.0f) * (leftHanded ? 1.0f : -1.0f);
}

/*static*/ bool Triangle::ContainsPoint(const Math::Vector3d &p0, const Math::Vector3d &p1, const Math::Vector3d &p2, const Math::Vector3d &point) {
	// This uses the "testing normals" method outlined here:
	// https://gdbooks.gitbooks.io/3dcollisions/content/Chapter4/point_in_triangle.html

	// Create vectors from the point to each point of the triangle.
	// Every pair of these vectors form two sides of a triangle, with the third side being from the original p0/p1/p2 triangle.
	// So the "big" triangle is split into 3 smaller triangles (if the point is inside the triangle).
	// A bit hard to visualize, I know!
	Math::Vector3d pointToP0 = p0 - point;
	Math::Vector3d pointToP1 = p1 - point;
	Math::Vector3d pointToP2 = p2 - point;

	// Each pair of above vectors form two sides of a triangle.
	// So, we can take the cross product with each pair to get the normal of each triangle.
	Math::Vector3d u = Math::Vector3d::crossProduct(pointToP1, pointToP2);
	Math::Vector3d v = Math::Vector3d::crossProduct(pointToP2, pointToP0);
	Math::Vector3d w = Math::Vector3d::crossProduct(pointToP0, pointToP1);

	// If normals are not facing the same way, it means the point is not in the triangle.
	if (Math::Vector3d::dotProduct(u, v) < 0.0f || Math::Vector3d::dotProduct(u, w) < 0.0f) {
		return false;
	}

	// Normals are all facing the same way - so, this point is in the triangle!
	return true;
}

/*static*/ Math::Vector3d Triangle::GetClosestPoint(const Math::Vector3d &p0, const Math::Vector3d &p1, const Math::Vector3d &p2, const Math::Vector3d &point) {
	// Create a plane from this triangle.
	// Find closest point on the plane to our point. That becomes our new test point.
	Math::Plane plane = PrimitiveUtil::PlaneFromPoints(p0, p1, p2);
	Math::Vector3d testPoint = PrimitiveUtil::GetClosestPoint(plane, point);

	// If the point is in the triangle, then we're already done!
	if (ContainsPoint(p0, p1, p2, testPoint)) {
		return testPoint;
	}

	// Test point is not in the triangle!
	// We must determine what edge of the triangle the point is closest to.
	// Start by creating line segments representing each side of the triangle.
	Math::Line3d p0ToP1(p0, p1);
	Math::Line3d p1ToP2(p1, p2);
	Math::Line3d p2ToP0(p2, p0);

	// Get closest point on each line segment to our test point.
	Math::Vector3d closestPointP0ToP1 = PrimitiveUtil::GetClosestPoint(p0ToP1, testPoint);
	Math::Vector3d closestPointP1ToP2 = PrimitiveUtil::GetClosestPoint(p1ToP2, testPoint);
	Math::Vector3d closestPointP2ToP0 = PrimitiveUtil::GetClosestPoint(p2ToP0, testPoint);

	// Get distance from test point to each of those closest points.
	// The shortest distance means that is the closest point on the triangle!
	float p0ToP1DistSq = (testPoint - closestPointP0ToP1).getSquareMagnitude();
	float p1ToP2DistSq = (testPoint - closestPointP1ToP2).getSquareMagnitude();
	float p2ToP0DistSq = (testPoint - closestPointP2ToP0).getSquareMagnitude();

	// Whichever dist is smallest indicates the closest point on the triangle.
	float min = MIN(p0ToP1DistSq, MIN(p1ToP2DistSq, p2ToP0DistSq));
	if (MathUtil::AreEqual(min, p0ToP1DistSq)) {
		return closestPointP0ToP1;
	} else if (MathUtil::AreEqual(min, p1ToP2DistSq)) {
		return closestPointP1ToP2;
	}
	return closestPointP2ToP0;
}

} // namespace GK3
