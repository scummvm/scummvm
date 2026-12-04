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

// Functions related to interpolating between two values in various ways.
//
#ifndef GK3_ENGINE_MATH_INTERPOLATE_H
#define GK3_ENGINE_MATH_INTERPOLATE_H
namespace GK3 {

namespace Interpolate {
template<typename T>
inline constexpr T Linear(T a, T b, float t) {
	return a + ((b - a) * t);
}

namespace Internal {
inline constexpr float Flip(float t) { return 1.0f - t; }

inline constexpr float CubicIn(float t) { return t * t * t; }
inline constexpr float CubicOut(float t) { return Flip(CubicIn(Flip(t))); }
inline constexpr float CubicInOut(float t) { return Linear(CubicIn(t), CubicOut(t), t); }
} // namespace Internal

template<typename T>
inline constexpr T CubicOut(T a, T b, float t) {
	return Linear(a, b, Internal::CubicOut(t));
}

template<typename T>
inline constexpr T CubicInOut(T a, T b, float t) {
	return Linear(a, b, Internal::CubicInOut(t));
}
} // namespace Interpolate

} // namespace GK3

#endif
