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

// A 32-bit RGBA color (1 byte per component)
//
#ifndef GK3_ENGINE_RENDERING_COLOR32_H
#define GK3_ENGINE_RENDERING_COLOR32_H

#include "common/scummsys.h"

namespace GK3 {

class Color;

class Color32 {
public:
	static Color32 Clear; // (0, 0, 0, 0)

	static Color32 Black; // (0, 0, 0, 255)
	static Color32 White; // (255, 255, 255, 255)
	static Color32 Gray;  // (127, 127, 127, 255)

	static Color32 Red;   // (255, 0, 0, 255)
	static Color32 Green; // (0, 255, 0, 255)
	static Color32 Blue;  // (0, 0, 255, 255)

	static Color32 Cyan;    // (0, 255, 255, 255)
	static Color32 Magenta; // (255, 0, 255, 255)
	static Color32 Yellow;  // (255, 255, 0, 255)

	static Color32 Orange; // (255, 165, 0, 255)

	Color32() = default;
	constexpr Color32(uint8_t red, uint8_t green, uint8_t blue) : r(red), g(green), b(blue) {}
	constexpr Color32(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha) : r(red), g(green), b(blue), a(alpha) {}

	constexpr Color32(int red, int green, int blue) : r(ClampToByte(red)), g(ClampToByte(green)), b(ClampToByte(blue)) {}
	constexpr Color32(int red, int green, int blue, int alpha) : r(ClampToByte(red)), g(ClampToByte(green)), b(ClampToByte(blue)), a(ClampToByte(alpha)) {}

	// Conversion from Color
	Color32(const Color &other);

	// Equality
	bool operator==(const Color32 &other) const;
	bool operator!=(const Color32 &other) const;

	// Accessors
	uint8_t &operator[](uint32_t i) { return (&r)[i]; }
	uint8_t operator[](uint32_t i) const { return (&r)[i]; }

	// Addition/Subtraction
	Color32 operator+(const Color32 &other) const;
	Color32 &operator+=(const Color32 &other);

	Color32 operator-(const Color32 &other) const;
	Color32 &operator-=(const Color32 &other);

	// Multiplication
	Color32 operator*(const Color32 &other) const;
	Color32 &operator*=(const Color32 &other);

	// Lerp
	static Color32 Lerp(const Color32 &from, const Color32 &to, float t);

	// Color components, valued 0-255 each.
	// Order is important for memory layout!
	static constexpr uint8_t ClampToByte(int value) { return static_cast<uint8_t>(value < 0 ? 0 : (value > 255 ? 255 : value)); }

	uint8_t r = 0;
	uint8_t g = 0;
	uint8_t b = 0;
	uint8_t a = 255;
};

} // namespace GK3

#endif
