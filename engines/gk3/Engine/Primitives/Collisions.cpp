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

#include "gk3/Engine/Primitives/Collisions.h"

#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Primitives/Frustum.h"
#include "gk3/Engine/Primitives/PrimitiveUtil.h"
#include "gk3/Engine/Primitives/Rect.h"
#include "gk3/Engine/Primitives/Sphere.h"
#include "gk3/Engine/Primitives/Triangle.h"

#include "common/util.h"

namespace GK3 {

namespace {

// Tests an infinite line (through p0 and p1) against a sphere.
// The point on the line at "t" is: p0 + (p1 - p0) * t.
bool TestSphereLine(const Sphere &s, const Math::Vector3d &p0, const Math::Vector3d &p1, int &numIntersect, float &tIntersect1, float &tIntersect2) {
	// Sphere intersects a line if distance to the nearest point on the line is less than the radius. Easy.

	// BUT if we need exact points of intersection, it's a bit tricker.
	// Find when sphere-to-line distance is exactly equal to the sphere radius.
	//   Radius = ||Point - SphereCenter||

	// Substitute in line equation:
	//   Radius = ||P0 - (P1 - P0)*t - SphereCenter||
	// Rearrange:
	//   Radius = ||P0 - SphereCenter - (P1 - P0)*t||
	// Substitute: X = P0-SphereCenter, Y = P1-P0
	//   Radius = ||X - Yt||
	// Rearrange:
	//   Radius^2 = ||X - Yt||^2
	//   Radius^2 = (X - Yt) * (X - Yt)         (b/c||v||^2 == v * v)
	//   Radius^2 = X*X + 2(X*Y)t + Y*Yt^2      (using FOIL)
	//   0 = Y*Yt^2 + 2(X*Y)t + X*X - Radius^2

	// What do you know - you can solve that with the quadratic forumula:
	// a = Y*Y, b = 2(X*Y), c = X*X - Radius^2
	// t = (-b +/- sqrt(b^2 - 4ac)) / 2a

	// Calculate our X and Y.
	Math::Vector3d X = p0 - s.center;
	Math::Vector3d Y = p1 - p0;

	// Use those to create a/b/c
	float a = Math::Vector3d::dotProduct(Y, Y);
	float b = 2 * Math::Vector3d::dotProduct(X, Y);
	float c = Math::Vector3d::dotProduct(X, X) - (s.radius * s.radius);

	// If descriminant is < 0, no intersection.
	float descriminant = (b * b) - (4 * a * c);
	if (descriminant < 0) {
		return false;
	}

	// Exacty zero is one point of intersection.
	// >0 is two points of intersection.
	if (descriminant == 0) {
		numIntersect = 1;
		tIntersect1 = -b / (2 * a);
	} else {
		numIntersect = 2;
		tIntersect1 = (-b + sqrtf((b * b) - 4 * a * c)) / (2 * a);
		tIntersect2 = (-b - sqrtf((b * b) - 4 * a * c)) / (2 * a);
	}
	return true;
}

// Returns the point at "t" on the infinite line through p0 and p1.
Math::Vector3d GetLinePoint(const Math::Vector3d &p0, const Math::Vector3d &p1, float t) {
	return p0 + (p1 - p0) * t;
}

// Returns the closest point to "point" on the infinite line through p0 and p1.
Math::Vector3d GetClosestPointOnLine(const Math::Vector3d &p0, const Math::Vector3d &p1, const Math::Vector3d &point) {
	// Project "point" onto the line direction (see PrimitiveUtil::GetClosestPoint for the Math::Line3d version, which also clamps to the segment).
	Math::Vector3d p0ToP1 = p1 - p0;
	float t = Math::Vector3d::dotProduct(point - p0, p0ToP1) / Math::Vector3d::dotProduct(p0ToP1, p0ToP1);
	return GetLinePoint(p0, p1, t);
}

// Tests a line segment against a plane, giving the "t" value of the intersection (see Math::Line3d / PrimitiveUtil::GetPoint).
bool TestPlaneLineSegment(const Math::Plane &p, const Math::Line3d &ls, float &outLineSegmentT) {
	// If you view a plane as a 4D vector, you can take the dot product between it and a point or vector.
	// For a point, you treat the "w" as 1. For a vector, you treat it as zero.
	// When using a point (w = 1), the dot product equation is the same as calculating the "signed distance" between a point and plane (see Math::Plane::getSignedDistance).

	// ANYWAY, if the signed distance is zero, it means the point is ON the plane!
	// So to test intersection, we need to find where "Plane dot L(t) = 0".
	// If you expand the plane & line segment equations and rearrange to isolate t, you get:
	//       "t = -((P dot start) / (P dot (end - start))"

	// Notice that the plane dot product is used twice here, but in the numerator its against a point (w=1). In the denominator, against a vector (w=0).

	// First, calculate the numerator. This is just the dot product of the normal and start point, with distance added in (because w = 1).
	float numerator = Math::Vector3d::dotProduct(p._normal, ls.begin()) + p._d;

	// The denominator uses a vector from start to end points. w = 0 here, so we don't add the distance.
	float denominator = Math::Vector3d::dotProduct(p._normal, ls.end() - ls.begin());

	// Final calculation gives us the "t" value. Can plug this into the line segment equation to get the exact point of intersection.
	outLineSegmentT = -(numerator / denominator);

	// An intersection only occurs if "t" is 0 to 1.
	return outLineSegmentT >= 0.0f && outLineSegmentT <= 1.0f;
}

// Intersects two infinite 2D lines, giving the "t" value along line 0 at which they intersect.
bool LineLine2D(const Math::Vector2d &line0P0, const Math::Vector2d &line0P1, const Math::Vector2d &line1P0, const Math::Vector2d &line1P1, float &outLine0T) {
	// This stems from the logic here: https://en.wikipedia.org/wiki/Intersection_(geometry)#Two_lines
	Math::Vector2d d1 = line0P1 - line0P0;
	Math::Vector2d d2 = line1P1 - line1P0;

	float denom = d2.getY() * d1.getX() - d2.getX() * d1.getY();
	if (MathUtil::IsZero(denom)) {
		return false;
	}

	float dist = d2.getX() * (line0P0.getY() - line1P0.getY()) - d2.getY() * (line0P0.getX() - line1P0.getX());
	dist /= denom;
	outLine0T = dist;
	return true;
}

bool LineSegmentLineSegment2D(const Math::Vector2d &line0P0, const Math::Vector2d &line0P1, const Math::Vector2d &line1P0, const Math::Vector2d &line1P1, float &outLine0T) {
	// See if the two intersect as infinite lines, for starters.
	if (LineLine2D(line0P0, line0P1, line1P0, line1P1, outLine0T)) {
		// If so, check if the intersection occurred within the segments of both lines.
		// For line 0, we simply need "t" to be between 0 and 1.
		if (outLine0T >= 0.0f && outLine0T <= 1.0f) {
			// For line 1, we can do a little math to determine its "t" value. This also needs to be between 0 and 1.
			Math::Vector2d intersectionPoint = line0P0 + (line0P1 - line0P0) * outLine0T;
			float line1T = (intersectionPoint - line1P0).getMagnitude() / (line1P1 - line1P0).getMagnitude();
			return line1T >= 0.0f && line1T <= 1.0f;
		}
	}

	// Either no intersection at all, or the intersection is outside the start/end of one or both line segments.
	return false;
}

} // namespace

bool Intersect::TestSphereTriangle(const Sphere &s, const Triangle &t, Math::Vector3d &intersection) {
	// Get closest point on triangle to sphere center.
	Math::Vector3d pointOnTriangle = t.GetClosestPoint(s.center);

	// Get distance from center to point on triangle.
	float distSq = (pointOnTriangle - s.center).getSquareMagnitude();
	bool intersects = distSq < s.radius * s.radius;
	if (intersects) {
		intersection = s.center - pointOnTriangle;
		MathUtil::Normalize(intersection);
		intersection *= s.radius - sqrtf(distSq);
	}
	return intersects;
}

bool Intersect::TestRayAABB(const Math::Ray &r, const Math::AABB &aabb, float &outRayT) {
	Math::Vector3d min = aabb.getMin();
	Math::Vector3d max = aabb.getMax();
	Math::Vector3d rayOrigin = r.getOrigin();
	Math::Vector3d rayDir = r.getDirection();

	float t1 = (min.x() - rayOrigin.x()) / rayDir.x();
	float t2 = (max.x() - rayOrigin.x()) / rayDir.x();
	float t3 = (min.y() - rayOrigin.y()) / rayDir.y();
	float t4 = (max.y() - rayOrigin.y()) / rayDir.y();
	float t5 = (min.z() - rayOrigin.z()) / rayDir.z();
	float t6 = (max.z() - rayOrigin.z()) / rayDir.z();

	float tMin = MAX(MAX(MIN(t1, t2), MIN(t3, t4)), MIN(t5, t6));
	float tMax = MIN(MIN(MAX(t1, t2), MAX(t3, t4)), MAX(t5, t6));

	// If tMax < 0, LINE is intersecting AABB, but RAY is not!
	if (tMax < 0) {
		return false;
	}

	// If tMin > tMax, ray doesn't intersect AABB.
	if (tMin > tMax) {
		return false;
	}

	// Pass "t" of intersection out to caller.
	outRayT = tMin >= 0.0f ? tMin : tMax;

	// Yep, they intersect.
	return true;
}

bool Intersect::TestRayTriangle(const Math::Ray &r, const Math::Vector3d &p0, const Math::Vector3d &p1, const Math::Vector3d &p2, float &outRayT) {
	float u = 0.0f;
	float v = 0.0f;
	return TestRayTriangle(r, p0, p1, p2, outRayT, u, v);
}

bool Intersect::TestRayTriangle(const Math::Ray &r, const Math::Vector3d &p0, const Math::Vector3d &p1, const Math::Vector3d &p2, float &outRayT, float &outU, float &outV) {
	Math::Vector3d rayOrigin = r.getOrigin();
	Math::Vector3d rayDir = r.getDirection();

	// Calculate two vectors from p0 to p1/p2.
	Math::Vector3d e1 = p1 - p0;
	Math::Vector3d e2 = p2 - p0;

	Math::Vector3d p = Math::Vector3d::crossProduct(rayDir, e2);
	float a = Math::Vector3d::dotProduct(e1, p);

	// If zero, means ray is parallel to triangle plane, which is not an intersection.
	if (MathUtil::IsZero(a)) {
		return false;
	}

	float f = 1.0f / a;

	Math::Vector3d s = rayOrigin - p0;
	outU = f * Math::Vector3d::dotProduct(s, p);
	if (outU < 0.0f || outU > 1.0f) {
		return false;
	}

	Math::Vector3d q = Math::Vector3d::crossProduct(s, e1);
	outV = f * Math::Vector3d::dotProduct(rayDir, q);
	if (outV < 0.0f || outU + outV > 1.0f) {
		return false;
	}

	float t = f * Math::Vector3d::dotProduct(e2, q);
	if (t < 0) {
		return false;
	}

	// We DID intersect the triangle. Return the point of intersection.
	outRayT = t;
	return true;
}

bool Intersect::LineSegmentRect2D(const Rect &rect, const Math::Vector2d &lineP0, const Math::Vector2d &lineP1, float &outLineEnterT, float &outLineExitT) {
	// Get the 4 points making up the rectangle.
	Math::Vector2d bottomLeft = rect.GetMin();
	Math::Vector2d topRight = rect.GetMax();
	Math::Vector2d bottomRight(topRight.getX(), bottomLeft.getY());
	Math::Vector2d topLeft(bottomLeft.getX(), topRight.getY());

	// Treat each side of the rectangle as a line segment. Do an intersection test against the side and the passed in line segment.
	// There are three possible outcomes:
	// 1) The line segment doesn't intersect with any side of the rectangle. We return false.
	// 2) The line segment intersects with only one side of the rectangle. We return only an "enter" t value.
	// 3) The line segment intersects with two sides of the rectangle. We return "enter" and "exit" t values.

	// Setting the count to 1 each time may seem weird, but it just makes absolutely sure we don't go out of bounds of the array.
	// Remember, only two intersections SHOULD BE geometrically possible...show me a line segment intersecting three sides of a rectangle!
	int count = 0;
	float t[2] = {MathUtil::kFloatMax, MathUtil::kFloatMax};
	if (LineSegmentLineSegment2D(lineP0, lineP1, bottomLeft, bottomRight, t[count])) {
		count = 1;
	}
	if (LineSegmentLineSegment2D(lineP0, lineP1, bottomRight, topRight, t[count])) {
		count = 1;
	}
	if (LineSegmentLineSegment2D(lineP0, lineP1, topRight, topLeft, t[count])) {
		count = 1;
	}
	if (LineSegmentLineSegment2D(lineP0, lineP1, topLeft, bottomLeft, t[count])) {
		count = 1;
	}

	// No intersections, return false.
	if (count == 0) {
		return false;
	}

	// The "t" values may be invalid after all the tests.
	// Make sure they are within a valid 0-1 range, or revert them to their default values.
	if (t[0] < 0.0f || t[0] > 1.0f) {
		t[0] = MathUtil::kFloatMax;
	}
	if (t[1] < 0.0f || t[1] > 1.0f) {
		t[1] = MathUtil::kFloatMax;
	}

	// In the case there were two intersections, the smaller number represents the "entry" intersection (closer to the line segment start point).
	if (t[0] < t[1]) {
		outLineEnterT = t[0];
		outLineExitT = t[1];
	} else {
		outLineEnterT = t[1];
		outLineExitT = t[0];
	}
	return true;
}

bool Intersect::TestFrustumLineSegment(const Frustum &f, const Math::Line3d &ls) {
	// If the frustum actually contains either the start or end point, the line segment must intersect the frustum.
	// If the line segment is wholly contained within the frustum, we also consider that an intersection (controversial perhaps).
	if (f.ContainsPoint(ls.begin()) || f.ContainsPoint(ls.end())) {
		return true;
	}

	// Otherwise, both start/end points may be outside the frustrum BUT the line segment can still pass through the frustum.
	// To detect this, we need the line segment to intersect with at least one plane AND the intersection point must be inside the frustum.
	float t;
	if ((TestPlaneLineSegment(f.top, ls, t) && f.ContainsPoint(PrimitiveUtil::GetPoint(ls, t))) ||
		(TestPlaneLineSegment(f.bottom, ls, t) && f.ContainsPoint(PrimitiveUtil::GetPoint(ls, t))) ||
		(TestPlaneLineSegment(f.left, ls, t) && f.ContainsPoint(PrimitiveUtil::GetPoint(ls, t))) ||
		(TestPlaneLineSegment(f.right, ls, t) && f.ContainsPoint(PrimitiveUtil::GetPoint(ls, t))) ||
		(TestPlaneLineSegment(f.near, ls, t) && f.ContainsPoint(PrimitiveUtil::GetPoint(ls, t))) ||
		(TestPlaneLineSegment(f.far, ls, t) && f.ContainsPoint(PrimitiveUtil::GetPoint(ls, t)))) {
		return true;
	}

	// No intersection detected.
	return false;
}

bool Collide::SphereTriangle(const Sphere &sphere, const Triangle &triangle, const Math::Vector3d &sphereMoveOffset, float &outSphereT, Math::Vector3d &outCollisionNormal) {
	// Adapted (after A LOT of head scratching and experimenting) from flipcode.com/archives/Moving_Sphere_VS_Triangle_Collision.shtml

	// Sphere must be moving towards triangle to collide. Even if actively intersecting, if not moving toward triangle front, no collision.
	// Allows moving in-bounds from out-of-bounds on a map, but not vice-versa, for example.
	Math::Vector3d triNormal = triangle.GetNormal();
	if (Math::Vector3d::dotProduct(triNormal, sphereMoveOffset) >= 0) {
		return false;
	}

	// We'll do three passes to check collision with the triangle interior, the triangle vertices, and triangle edges.
	// As we go, we'll keep track of the "closest" collision we find a t-value for.
	bool collided = false;
	float smallestT = MathUtil::kFloatMax;

	// PASS 1: SPHERE VS PLANE
	// Get plane containing triangle and see if sphere intersects that plane (and if so, if point of intersection is within triangle).
	// Observe also: if sphere DOES NOT intersect triangle plane, we early out b/c there's no chance of edge/vert collision in that case.
	{
		// Create plane from the triangle.
		Math::Plane plane = PrimitiveUtil::PlaneFromNormalAndPoint(triNormal, triangle.p0);

		// Get signed distance from plane to sphere center.
		// This value is positive if sphere is "in front of" plane (in direction normal is facing) and negative otherwise.
		float signedDistToPlane = plane.getSignedDistance(sphere.center);

		// If sphere is behind plane and distance is farther than radius, sphere is not intersecting plane AND is on non-solid side of triangle anyway.
		// No possibility of intersecting with this triangle (not even an edge or vertex).
		if (signedDistToPlane < -sphere.radius) {
			return false;
		}

		// If sphere is intersecting plane, but is more on the negative side (signedDist < 0), we will skip the surface check.
		// But we still will need to check edge/vertex in this case.
		// if(signedDistToPlane >= sphere.radius)
		if (signedDistToPlane >= 0) {
			// The signed dist is sphere *center* to plane.
			// Subtract radius to get signed dist from sphere *surface* to plane.
			signedDistToPlane -= sphere.radius;

			// Use scalar projection to isolate amount of move offset in direction of normal (https://www.geogebra.org/m/XShfg9r8).
			// Since we want a positive distance here, negate normal so vectors are in same direction (remember, they are "roughly opposite" b/c we checked that earlier).6
			float offsetDistTowardsTri = Math::Vector3d::dotProduct(-triNormal, sphereMoveOffset);

			// t-value is then a %: dist to plane out of total dist we might try to move this frame.
			float t = signedDistToPlane / offsetDistTowardsTri;

			// If t > 1.0f, it means distance to plane is greater than the movement amount this frame.
			// In other words, the point of intersection with the plane is beyond our max movement - no collision!
			// So, we don't need to check anything else - it's not possible to intersect with the triangle in this case (even edges/verts).
			if (t > 1.0f) {
				return false;
			}

			// Use t-value to determine exact point on plane where collision occurs.
			Math::Vector3d moveDir = MathUtil::Normalized(sphereMoveOffset);
			Math::Vector3d pointOnSphere = sphere.center + moveDir * sphere.radius;
			Math::Vector3d pointOnPlane = pointOnSphere + sphereMoveOffset * t;

			// See if the point is inside the triangle. If so, this is a sphere intersection!
			if (triangle.ContainsPoint(pointOnPlane)) {
				/*
				// Debug visualization for big negative t values. Trying to understand why that happens...
				if(t < -2.0f)
				{
					Debug::DrawSphere(sphere, Color32::Green, 120.0f);
					Debug::DrawLine(sphere.center, sphere.center + moveDir, Color32::Red, 120.0f);
					Debug::DrawLine(sphere.center, pointOnPlane, Color32::Magenta, 120.0f);
					Debug::DrawTriangle(triangle, Color32::Yellow, 120.0f);
					Debug::DrawLine(triangle.GetCenter(), triangle.GetCenter() + triangle.GetNormal() * 5.0f, Color32::Yellow, 120.0f);
				}
				*/

				collided = true;
				smallestT = t;
				outCollisionNormal = triNormal;

				// If needed: point on sphere where collision would occur, point on triangle where collision would occur.
				// Math::Vector3d pointOnSphere = pointOnSphere;
				// Math::Vector3d pointOnTriangle = pointOnPlane;
			}
		}
	}

	// PASS 2: SPHERE VS TRI VERTS
	// Even if PASS 1 yielded a collision, we should also check individual tri verts, since it might yield a BETTER/EARLIER collision.
	// Idea: create lines from triangle verts in movement direction, see if they intersect with the sphere.
	for (int i = 0; i < 3; ++i) {
		// To make a line, we need two point. One is obviously the triangle vertex!
		// The other will be based on the move direction of the sphere (going towards the sphere, so opposite of move dir).
		// This is hard to visualize, but think about how move direction affects the lines (or check out the Unity scene).
		Math::Vector3d lineP0 = triangle[i];
		Math::Vector3d lineP1 = lineP0 + (-sphereMoveOffset);

		// See if sphere intersects with this line.
		int numIntersect = 0;
		float intersectT1 = 0.0f;
		float intersectT2 = 0.0f;
		bool intersect = TestSphereLine(sphere, lineP0, lineP1, numIntersect, intersectT1, intersectT2);
		if (!intersect) {
			continue;
		}

		// Could be one of two intersection points.
		// Use the smaller one (point of entry rather than point of exit).
		float t = intersectT1;
		if (numIntersect > 1 && intersectT2 < t) {
			t = intersectT2;
		}

		// See if this is a closer collision than any other found.
		if (t < smallestT && t >= 0.0f) {
			smallestT = t;
			collided = true;

			Math::Vector3d pointOnSphere = GetLinePoint(lineP0, lineP1, t);
			outCollisionNormal = MathUtil::Normalized(sphere.center - pointOnSphere);

			// Math::Vector3d pointOnTriangle = triangle[i];
		}
	}

	// PASS 3: SPHERE VS TRI EDGES
	for (int i = 0; i < 3; ++i) {
		// Calculate next point's index, with wraparound.
		int j = i + 1;
		if (j == 3) {
			j = 0;
		}

		// Get two points of triangle to create an edge.
		Math::Vector3d p0 = triangle[i];
		Math::Vector3d p1 = triangle[j];

		// Create a third point opposite of move dir.
		Math::Vector3d p2 = p1 + (-sphereMoveOffset);

		// Create a plane from these points.
		// Each plane is kind of like a side of a "tunnel" shaped like the triangle (though remember planes extend infinitely).
		Math::Plane plane = PrimitiveUtil::PlaneFromPoints(p0, p1, p2);

		// If the sphere is not intersecting with the plane, we can ignore this edge.
		// We can check this by comparing the distance.
		float centerToPlaneDist = ABS(plane.getSignedDistance(sphere.center));
		if (centerToPlaneDist >= sphere.radius) {
			continue;
		}

		// Get closest point on edge plane to sphere center.
		Math::Vector3d closestPointOnPlane = PrimitiveUtil::GetClosestPoint(plane, sphere.center);
		// Debug::DrawLine(sphere.center, closestPointOnPlane, Color32::Orange);

		// From that closest point on edge plane, now get the closest point on the edge line.
		// This point IS NOT necessarily on the triangle edge (remember, lines are infinite in both directions).
		Math::Vector3d closestPointOnEdgeLine = GetClosestPointOnLine(p0, p1, closestPointOnPlane);
		// Debug::DrawLine(closestPointOnPlane, closestPointOnEdgeLine, Color32::Green);

		// A right-triangle is formed, with the hypotenuse length equal to sphere radius, and another side's length equal to sphere-center-to-plane.
		// Using pythagorean theorem, we can calculate length of remaining side.
		float sideLength = sqrtf((sphere.radius * sphere.radius) - (centerToPlaneDist * centerToPlaneDist));

		// The side length allows us to calculate the closest point on the sphere to the edge.
		Math::Vector3d edgePlaneToEdgeLineDir = MathUtil::Normalized(closestPointOnEdgeLine - closestPointOnPlane);
		Math::Vector3d closestPointOnSphere = closestPointOnPlane + edgePlaneToEdgeLineDir * sideLength;
		// Debug::DrawLine(sphere.center, closestPointOnSphere, Color32::Magenta);

		// Determine whether we'll use x/y/z components for 2D line test.
		// We want to use the two SMALLEST components.
		// So, if normal is mostly in Z direction, we want to use X/Y.
		// If normal is mostly in X direction, use Y/Z.
		float absPlaneX = ABS(plane._normal.x());
		float absPlaneY = ABS(plane._normal.y());
		float absPlaneZ = ABS(plane._normal.z());

		// Z is biggest, use X/Y.
		int a0 = 0, a1 = 1;
		if (absPlaneX > absPlaneY && absPlaneX > absPlaneZ) {
			// X is biggest, use Y/Z.
			a0 = 1;
			a1 = 2;
		} else if (absPlaneY > absPlaneZ) {
			// Y is biggest, use X/Z.
			a0 = 0;
			a1 = 2;
		}

		// Create a point near the closest point on the sphere, in the movement direction.
		// This allows us to create a line in that direction.
		Math::Vector3d pointInMoveDir = closestPointOnSphere + sphereMoveOffset;

		// Do an intersection test between (a 2D line from sphere point in move dir) and (a 2D line along the edge of the triangle).
		float line0T = 0.0f;
		bool res = LineLine2D(Math::Vector2d(closestPointOnSphere.getValue(a0), closestPointOnSphere.getValue(a1)), Math::Vector2d(pointInMoveDir.getValue(a0), pointInMoveDir.getValue(a1)),
							  Math::Vector2d(p0.getValue(a0), p0.getValue(a1)), Math::Vector2d(p1.getValue(a0), p1.getValue(a1)), line0T);
		if (!res) {
			continue;
		}

		// Determine point of intersection along edge.
		Math::Vector3d triEdgeIntersectPoint = closestPointOnSphere + sphereMoveOffset * line0T;

		// Make sure the intersect point is actually between the two edge points (and not outside the triangle).
		// We can detect this with dot product vects from intersection point to each tri point should face *away* from one another.
		if (Math::Vector3d::dotProduct(p0 - triEdgeIntersectPoint, p1 - triEdgeIntersectPoint) > 0) {
			continue;
		}

		// If this is a better result than either phase 1 or phase 2, use this!
		if (line0T < smallestT && line0T >= 0.0f) {
			collided = true;
			smallestT = line0T;
			outCollisionNormal = MathUtil::Normalized(sphere.center - closestPointOnSphere);

			// Math::Vector3d pointOnSphere = closestPointOnSphere;
			// Math::Vector3d pointOnTriangle = triEdgeIntersectPoint;
		}
	}

	// Pass back smallest/nearest t-value.
	outSphereT = smallestT;

	// Return whether a collision occurred.
	return collided;
}

} // namespace GK3
