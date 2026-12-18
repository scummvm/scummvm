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

#include "gk3/Engine/Primitives/Frustum.h"

namespace GK3 {

namespace {

// Returns the normalized plane (row[a] + sign * row[b]) of the matrix, where row[i] is the 4D vector (m(i, 0), m(i, 1), m(i, 2), m(i, 3)).
Math::Plane planeFromRows(const Math::Matrix4 &matrix, int a, float sign, int b) {
	Math::Plane plane(Math::Vector3d(matrix(a, 0) + sign * matrix(b, 0),
									 matrix(a, 1) + sign * matrix(b, 1),
									 matrix(a, 2) + sign * matrix(b, 2)),
					  matrix(a, 3) + sign * matrix(b, 3));

	// The generated planes are not normalized, and probably need to be to be useful.
	plane.normalize();
	return plane;
}

} // namespace

Frustum::Frustum(const Math::Matrix4 &matrix) {
	// Usually, a frustum is generated from a matrix (passed in).
	// One very cool thing is that the matrix passed in can dictate what "space" the frustum is in!
	//
	// Pass in a projection matrix => the generated frustum is in view space.
	// Pass in a (proj * view) matrix => the generated frustum is in world space.
	// Pass in a (proj * view * world) matrix => the generated frustum is in model space.

	// This code is surprisingly simple, and is taken from "the Gribb/Hartmann paper" (http://www.cs.otago.ac.nz/postgrads/alexis/planeExtraction.pdf).
	// Note that the code below needs to change slightly if we're using DirectX (because the near/far is [0, 1] instead of [-1, 1]).
	near = planeFromRows(matrix, 3, -1.0f, 2);
	far = planeFromRows(matrix, 3, 1.0f, 2);
	left = planeFromRows(matrix, 3, 1.0f, 0);
	right = planeFromRows(matrix, 3, -1.0f, 0);
	bottom = planeFromRows(matrix, 3, 1.0f, 1);
	top = planeFromRows(matrix, 3, -1.0f, 1);
}

bool Frustum::ContainsPoint(const Math::Vector3d &point) const {
	// All frustum planes have their normals pointing inwards.
	// Therefore, a point is contained within the frustum if signed distance from ALL planes is positive.
	return near.getSignedDistance(point) >= 0.0f &&
		   far.getSignedDistance(point) >= 0.0f &&
		   left.getSignedDistance(point) >= 0.0f &&
		   right.getSignedDistance(point) >= 0.0f &&
		   bottom.getSignedDistance(point) >= 0.0f &&
		   top.getSignedDistance(point) >= 0.0f;
}

} // namespace GK3
