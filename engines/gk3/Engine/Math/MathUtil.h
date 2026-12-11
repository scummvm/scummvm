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

// GK3-specific math helpers that ScummVM's math/ library does not provide, or provides with different semantics.
// Everything else (vectors, matrices, quaternions, angles...) is used directly from ScummVM's math/ library.
//
#ifndef GK3_ENGINE_MATH_MATHUTIL_H
#define GK3_ENGINE_MATH_MATHUTIL_H

#include "common/scummsys.h"
#include "common/str.h"
#include "common/util.h"

// Always get the real FLT_MAX: math/utils.h only defines a smaller fallback, and which one wins depends on the include order of each file.
// Comparing against FLT_MAX across files (e.g. RaycastHit::t) needs every file to see the same value.
#include <float.h>

#include "math/quat.h"
#include "math/utils.h"
#include "math/vector2d.h"
#include "math/vector3d.h"
#include "math/vector4d.h"

namespace GK3 {

namespace MathUtil {

// Floating-point numbers within 0.000001 units are considered equal to one another.
static constexpr float kEpsilon = 1.0e-6f;

// Float (not double) pi constants, so that float arithmetic is not silently promoted to double the way it would be with M_PI.
static constexpr float kPi = 3.1415926535897932384626433832795f;
static constexpr float k2Pi = 2.0f * kPi;
static constexpr float kPiOver2 = kPi / 2.0f;

inline bool IsZero(float val) {
	return ABS(val) < kEpsilon;
}

inline bool AreEqual(float a, float b) {
	return IsZero(a - b);
}

inline bool Approximately(float a, float b, float epsilon = kEpsilon) {
	return ABS(a - b) < epsilon;
}

// Take magnitude of first number and sign of second number. (e.g. 35, -18 => -35)
inline float MagnitudeSign(float mag, float sign) {
	return (sign < 0.0f) ? -ABS(mag) : ABS(mag);
}

// Unlike acosf/asinf, these clamp the ratio, so that a dot product of two unit vectors that lands just outside [-1, 1] doesn't produce NaN.
inline float Acos(float ratio) {
	return acosf(CLIP(ratio, -1.0f, 1.0f));
}

inline float Asin(float ratio) {
	return asinf(CLIP(ratio, -1.0f, 1.0f));
}

// Math::Vector*d::operator== compares exactly (and Math::Quaternion::operator== uses a different tolerance), so use these to compare within kEpsilon.
inline bool AreEqual(const Math::Vector2d &a, const Math::Vector2d &b) {
	return AreEqual(a.getX(), b.getX()) && AreEqual(a.getY(), b.getY());
}

inline bool AreEqual(const Math::Vector3d &a, const Math::Vector3d &b) {
	return AreEqual(a.x(), b.x()) && AreEqual(a.y(), b.y()) && AreEqual(a.z(), b.z());
}

inline bool AreEqual(const Math::Vector4d &a, const Math::Vector4d &b) {
	return AreEqual(a.x(), b.x()) && AreEqual(a.y(), b.y()) && AreEqual(a.z(), b.z()) && AreEqual(a.w(), b.w());
}

inline bool AreEqual(const Math::Quaternion &a, const Math::Quaternion &b) {
	return AreEqual(a.x(), b.x()) && AreEqual(a.y(), b.y()) && AreEqual(a.z(), b.z()) && AreEqual(a.w(), b.w());
}

// Math::Vector*d::normalize leaves only an exactly-zero vector alone; these also leave vectors whose squared length is below kEpsilon alone.
// Normalize works in place (and returns the vector); Normalized returns a normalized copy.
Math::Vector2d &Normalize(Math::Vector2d &v);
Math::Vector3d &Normalize(Math::Vector3d &v);
Math::Vector2d Normalized(const Math::Vector2d &v);
Math::Vector3d Normalized(const Math::Vector3d &v);

// Math::Vector*d has no constexpr constructors, so these constants are functions rather than globals (avoids global constructors).
inline Math::Vector2d Vector2One() { return Math::Vector2d(1.0f, 1.0f); }
inline Math::Vector2d Vector2UnitX() { return Math::Vector2d(1.0f, 0.0f); }
inline Math::Vector2d Vector2UnitY() { return Math::Vector2d(0.0f, 1.0f); }
inline Math::Vector3d Vector3One() { return Math::Vector3d(1.0f, 1.0f, 1.0f); }
inline Math::Vector3d Vector3UnitX() { return Math::Vector3d(1.0f, 0.0f, 0.0f); }
inline Math::Vector3d Vector3UnitY() { return Math::Vector3d(0.0f, 1.0f, 0.0f); }
inline Math::Vector3d Vector3UnitZ() { return Math::Vector3d(0.0f, 0.0f, 1.0f); }

// Math::Vector3d has no conversion to Math::Vector2d (use Math::Vector2d::toVector3d for the reverse, which sets z to zero).
inline Math::Vector2d ToVector2(const Math::Vector3d &v) {
	return Math::Vector2d(v.x(), v.y());
}

// Parses "(x, y)", "{x, y, z}", "x,y,z,w" and similar (leading/trailing non-numeric characters are ignored).
// Returns a zero vector if the string doesn't contain enough comma-separated numbers.
Math::Vector2d ParseVector2(const Common::String &string);
Math::Vector3d ParseVector3(const Common::String &string);
Math::Vector4d ParseVector4(const Common::String &string);

// Zeroes x/z and renormalizes (identity if that leaves nothing), isolating the rotation about the Y axis.
void IsolateY(Math::Quaternion &quat);

} // namespace MathUtil

} // namespace GK3

#endif
