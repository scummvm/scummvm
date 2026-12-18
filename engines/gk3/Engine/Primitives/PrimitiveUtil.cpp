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

#include "gk3/Engine/Primitives/PrimitiveUtil.h"

#include "gk3/Engine/Math/MathUtil.h"

namespace GK3 {

Math::AABB PrimitiveUtil::AABBFromPoints(const Math::Vector3d &pointA, const Math::Vector3d &pointB) {
	// The difference here is that we don't know which point is the min or max.
	// But we can let expand figure it out for us!
	Math::AABB aabb(pointA, pointA);
	aabb.expand(pointB);
	return aabb;
}

Math::AABB PrimitiveUtil::AABBFromCenterAndExtents(const Math::Vector3d &center, const Math::Vector3d &extents) {
	return Math::AABB(center - extents, center + extents);
}

Math::AABB PrimitiveUtil::AABBFromCenterAndSize(const Math::Vector3d &center, const Math::Vector3d &size) {
	return AABBFromCenterAndExtents(center, size * 0.5f);
}

Math::Vector3d PrimitiveUtil::GetCenter(const Math::AABB &aabb) {
	return aabb.getMin() + (aabb.getSize() * 0.5f);
}

Math::Plane PrimitiveUtil::PlaneFromNormalAndPoint(const Math::Vector3d &normal, const Math::Vector3d &point) {
	// Plane equation is (p dot n + d = 0), therefore (d = -(p dot n)).
	return Math::Plane(normal, -Math::Vector3d::dotProduct(point, normal));
}

Math::Plane PrimitiveUtil::PlaneFromPoints(const Math::Vector3d &p0, const Math::Vector3d &p1, const Math::Vector3d &p2) {
	// Calculate normal using cross product.
	Math::Vector3d normal = MathUtil::Normalized(Math::Vector3d::crossProduct(p1 - p0, p2 - p0));

	// Any of the three points works for calculating the distance.
	return PlaneFromNormalAndPoint(normal, p0);
}

Math::Vector3d PrimitiveUtil::GetClosestPoint(const Math::Plane &plane, const Math::Vector3d &point) {
	// Get a vector from plane surface to the point.
	Math::Vector3d planeToPoint = plane._normal * plane.getSignedDistance(point);

	// Negate to get vector from point to plane.
	// Add to point to get a point on the plane!
	return point - planeToPoint; // Equivalent to "point + (-planeToPoint)"
}

Math::Vector3d PrimitiveUtil::GetPoint(const Math::Ray &ray, float t) {
	return ray.getOrigin() + ray.getDirection() * t;
}

Math::Vector3d PrimitiveUtil::GetPoint(const Math::Line3d &lineSegment, float t) {
	return lineSegment.begin() + ((lineSegment.end() - lineSegment.begin()) * t);
}

Math::Vector3d PrimitiveUtil::GetClosestPoint(const Math::Line3d &lineSegment, const Math::Vector3d &point) {
	// Get vectors start-to-end and start-to-point.
	Math::Vector3d startToEnd = lineSegment.end() - lineSegment.begin();
	Math::Vector3d startToPoint = point - lineSegment.begin();

	// Project "start to point" onto "start to end." That'll give us the closest point on the line.
	// Why does this work?
	// ((a dot b) / ||b||) is scalar projection (which projects length of startToPoint onto line)
	// (1 / ||b||) divides by length of b (with gives us fraction of line length - t value)
	// Combined, we get ((a dot b) / (||b|| * ||b||)). And ||b|| * ||b|| is equal to b dot b.
	// All together, we've got ((a dot b) / (b dot b)).
	float t = Math::Vector3d::dotProduct(startToPoint, startToEnd) / Math::Vector3d::dotProduct(startToEnd, startToEnd);
	t = CLIP(t, 0.0f, 1.0f);
	return GetPoint(lineSegment, t);
}

} // namespace GK3
