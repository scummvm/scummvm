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

#include "gk3/Engine/Math/Interpolate.h"
#include "gk3/Engine/Rendering/Color32.h"

#include "gk3/Engine/Rendering/Color.h"
#include "gk3/Engine/Math/MathUtil.h"

namespace GK3 {

Color32 Color32::Clear(0, 0, 0, 0);

Color32 Color32::Black(0, 0, 0, 255);
Color32 Color32::White(255, 255, 255, 255);
Color32 Color32::Gray(127, 127, 127, 255);

Color32 Color32::Red(255, 0, 0, 255);
Color32 Color32::Green(0, 255, 0, 255);
Color32 Color32::Blue(0, 0, 255, 255);

Color32 Color32::Cyan(0, 255, 255, 255);
Color32 Color32::Magenta(255, 0, 255, 255);
Color32 Color32::Yellow(255, 255, 0, 255);

Color32 Color32::Orange(255, 165, 0, 255);

Color32::Color32(const Color &other) : Color32(
										   static_cast<int>(other.r * 255.0f),
										   static_cast<int>(other.g * 255.0f),
										   static_cast<int>(other.b * 255.0f),
										   static_cast<int>(other.a * 255.0f)) {
}

bool Color32::operator==(const Color32 &other) const {
	return r == other.r &&
		   g == other.g &&
		   b == other.b &&
		   a == other.a;
}

bool Color32::operator!=(const Color32 &other) const {
	return !(*this == other);
}

Color32 Color32::operator+(const Color32 &other) const {
	// Values are clamped 0-255 in Color32(int...) constructor.
	return Color32(r + other.r, g + other.g, b + other.b, a + other.a);
}

Color32 &Color32::operator+=(const Color32 &other) {
	r = static_cast<uint8_t>(MIN(r + other.r, 255));
	g = static_cast<uint8_t>(MIN(g + other.g, 255));
	b = static_cast<uint8_t>(MIN(b + other.b, 255));
	a = static_cast<uint8_t>(MIN(a + other.a, 255));
	return *this;
}

Color32 Color32::operator-(const Color32 &other) const {
	// Values are clamped 0-255 in Color32(int...) constructor.
	return Color32(r - other.r, g - other.g, b - other.b, a - other.a);
}

Color32 &Color32::operator-=(const Color32 &other) {
	r = static_cast<uint8_t>(MAX(r - other.r, 0));
	g = static_cast<uint8_t>(MAX(g - other.g, 0));
	b = static_cast<uint8_t>(MAX(b - other.b, 0));
	a = static_cast<uint8_t>(MAX(a - other.a, 0));
	return *this;
}

Color32 Color32::operator*(const Color32 &other) const {
	return Color32(r * other.r, g * other.g, b * other.b, a * other.a);
}

Color32 &Color32::operator*=(const Color32 &other) {
	*this = *this * other;
	return *this;
}

/*static*/ Color32 Color32::Lerp(const Color32 &from, const Color32 &to, float t) {
	Color32 result;
	result.r = Interpolate::Linear(from.r, to.r, t);
	result.g = Interpolate::Linear(from.g, to.g, t);
	result.b = Interpolate::Linear(from.b, to.b, t);
	result.a = Interpolate::Linear(from.a, to.a, t);
	return result;
}

} // namespace GK3
