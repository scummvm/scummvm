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

#include "gk3/Engine/Math/MatrixUtil.h"

#include "gk3/Engine/Math/Interpolate.h"
#include "gk3/Engine/Math/MathUtil.h"

namespace GK3 {

namespace {

Math::Vector3d getColumn(const Math::Matrix4 &matrix, int column) {
	return Math::Vector3d(matrix(0, column), matrix(1, column), matrix(2, column));
}

// A transform matrix is orthogonal if the upper-left 3x3 matrix meets these requirements:
// 1) The axes are all orthogonal (perpendicular) to one another.
// 2) The axes are all unit length.
bool isOrthogonal(const Math::Matrix4 &matrix) {
	Math::Vector3d xAxis = getColumn(matrix, 0);
	Math::Vector3d yAxis = getColumn(matrix, 1);
	Math::Vector3d zAxis = getColumn(matrix, 2);
	return MathUtil::AreEqual(xAxis.getSquareMagnitude(), 1.0f) &&
		   MathUtil::AreEqual(yAxis.getSquareMagnitude(), 1.0f) &&
		   MathUtil::AreEqual(zAxis.getSquareMagnitude(), 1.0f) &&
		   MathUtil::IsZero(xAxis.dotProduct(yAxis)) &&
		   MathUtil::IsZero(yAxis.dotProduct(zAxis)) &&
		   MathUtil::IsZero(zAxis.dotProduct(xAxis));
}

} // namespace

Math::Matrix4 MatrixUtil::MakeRotate(const Math::Quaternion &rotation) {
	if (MathUtil::IsZero(rotation.dotProduct(rotation))) {
		return Math::Matrix4();
	}

	Math::Quaternion unit = rotation;
	unit.normalize();
	return unit.toMatrix();
}

Math::Matrix4 MatrixUtil::MakeTranslate(const Math::Vector3d &translation) {
	Math::Matrix4 m;
	m.setPosition(translation);
	return m;
}

Math::Matrix4 MatrixUtil::MakeScale(float scale) {
	return MakeScale(Math::Vector3d(scale, scale, scale));
}

Math::Matrix4 MatrixUtil::MakeScale(const Math::Vector3d &scale) {
	Math::Matrix4 m;
	m(0, 0) = scale.x();
	m(1, 1) = scale.y();
	m(2, 2) = scale.z();
	return m;
}

Math::Matrix4 MatrixUtil::MakeFromAxes(const Math::Vector3d &xAxis, const Math::Vector3d &yAxis, const Math::Vector3d &zAxis, const Math::Vector3d &position) {
	Math::Matrix4 m;
	for (int row = 0; row < 3; ++row) {
		m(row, 0) = xAxis.getValue(row);
		m(row, 1) = yAxis.getValue(row);
		m(row, 2) = zAxis.getValue(row);
	}
	m.setPosition(position);
	return m;
}

Math::Matrix4 MatrixUtil::Lerp(const Math::Matrix4 &from, const Math::Matrix4 &to, float t) {
	Math::Matrix4 result;
	for (int row = 0; row < 4; ++row) {
		for (int col = 0; col < 4; ++col) {
			result(row, col) = Interpolate::Linear(from(row, col), to(row, col), t);
		}
	}
	return result;
}

Math::Vector3d MatrixUtil::TransformPoint(const Math::Matrix4 &matrix, const Math::Vector3d &point) {
	Math::Vector3d result = point;
	matrix.transform(&result, true);
	return result;
}

Math::Vector3d MatrixUtil::TransformVector(const Math::Matrix4 &matrix, const Math::Vector3d &vector) {
	Math::Vector3d result = vector;
	matrix.transform(&result, false);
	return result;
}

Math::Vector3d MatrixUtil::TransformNormal(const Math::Matrix4 &matrix, const Math::Vector3d &normal) {
	// Say this matrix transforms points from space A to B: (pB = M * pA)
	// That means it also transforms normals from space B to A: (nA = nB * M)
	// In other words, normals don't transform in the same way as points/vectors.

	// To have this matrix transform a normal from A to B, we must invert it: (nB = nA * invM)

	// HOWEVER, there is a trick: if the matrix is orthogonal, the inverse equals the transpose: (nB = nA * transM)
	// But in that case, it is equivalent to using the original matrix with a column vector: (nB = M * nA) - just like vectors!
	if (isOrthogonal(matrix)) {
		return MathUtil::Normalized(TransformVector(matrix, normal));
	}

	// But if not orthonormal, we must calculate inverse and perform (nA * InvM).
	Math::Matrix4 inverse = matrix;
	inverse.inverse();
	Math::Vector3d newNormal(normal.x() * inverse(0, 0) + normal.y() * inverse(1, 0) + normal.z() * inverse(2, 0),
							 normal.x() * inverse(0, 1) + normal.y() * inverse(1, 1) + normal.z() * inverse(2, 1),
							 normal.x() * inverse(0, 2) + normal.y() * inverse(1, 2) + normal.z() * inverse(2, 2));

	// Transforming the normal often leaves it no longer unit length.
	// But a quick normalize puts it back in order...and it's pointing in the right direction!
	return MathUtil::Normalized(newNormal);
}

Math::Vector3d MatrixUtil::GetYAxis(const Math::Matrix4 &matrix) {
	return getColumn(matrix, 1);
}

Math::Vector3d MatrixUtil::GetScale(const Math::Matrix4 &matrix) {
	return Math::Vector3d(getColumn(matrix, 0).getMagnitude(), getColumn(matrix, 1).getMagnitude(), getColumn(matrix, 2).getMagnitude());
}

} // namespace GK3
