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

// GK3-specific matrix helpers that ScummVM's Math::Matrix4 does not provide, or provides with different semantics.
//
// Math::Matrix4 and the functions below use the usual mathematical convention for transforms:
// a point is transformed as a column vector (M * p) and the translation lives in the 4th column (m(0, 3), m(1, 3), m(2, 3)).
//
#ifndef GK3_ENGINE_MATH_MATRIXUTIL_H
#define GK3_ENGINE_MATH_MATRIXUTIL_H

#include "math/matrix4.h"
#include "math/quat.h"
#include "math/vector3d.h"

namespace GK3 {

namespace MatrixUtil {

// Builders for transform matrices.
Math::Matrix4 MakeTranslate(const Math::Vector3d &translation);
Math::Matrix4 MakeScale(float scale);
Math::Matrix4 MakeScale(const Math::Vector3d &scale);

// Math::Quaternion::toMatrix assumes a unit quaternion. Rotations in GK3 drift away from unit length, so this normalizes first.
// A zero quaternion (which has no rotation) gives the identity matrix.
Math::Matrix4 MakeRotate(const Math::Quaternion &rotation);

// Makes a transform whose 1st/2nd/3rd columns are the three axes and whose 4th column is the position.
Math::Matrix4 MakeFromAxes(const Math::Vector3d &xAxis, const Math::Vector3d &yAxis, const Math::Vector3d &zAxis, const Math::Vector3d &position);

// Interpolates each element of the matrix individually.
Math::Matrix4 Lerp(const Math::Matrix4 &from, const Math::Matrix4 &to, float t);

// Math::Matrix4::transform only works in-place, so these return the transformed value instead.
// Points are affected by translation, vectors are not.
Math::Vector3d TransformPoint(const Math::Matrix4 &matrix, const Math::Vector3d &point);
Math::Vector3d TransformVector(const Math::Matrix4 &matrix, const Math::Vector3d &vector);

// Normals do not transform the same way as points/vectors when the matrix has non-uniform scale. The result is normalized.
Math::Vector3d TransformNormal(const Math::Matrix4 &matrix, const Math::Vector3d &normal);

// The 2nd column of the upper 3x3 part of the matrix (i.e. the direction of the Y axis of the space the matrix transforms to).
Math::Vector3d GetYAxis(const Math::Matrix4 &matrix);

// The scale of the transform: the lengths of the three axes (columns) of the upper 3x3 part of the matrix.
Math::Vector3d GetScale(const Math::Matrix4 &matrix);

} // namespace MatrixUtil

} // namespace GK3

#endif
