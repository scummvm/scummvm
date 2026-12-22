/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef CBLOOD_HYPERSPACE_H
#define CBLOOD_HYPERSPACE_H

#include "cblood/planar.h"
#include "cblood/planet_state.h"
#include "common/endian.h"

namespace CBlood {

struct Hyperspace {
	enum {
		kOrigins = 4,
		kOriginBytes = 4 * sizeof(uint16),
		kPatternStart = kOrigins * kOriginBytes,
		kPatternBytes = 5,
		kTableBytes = 94,
		kPatternEnd = 0x80
	};

	struct Pattern {
		byte origin, radius, circles, colorShift;
		int8 paletteStep;

		explicit Pattern(const byte *record)
			: origin(record[0]),
			  radius(record[1]),
			  circles(record[2]),
			  colorShift(record[3]),
			  paletteStep((int8)record[4]) {}

		bool valid(uint remaining) const {
			return origin < kOrigins && circles && circles <= radius && circles <= remaining;
		}
	};

	static int16 beginPattern(byte *state, const byte *origins, const Pattern &pattern) {
		memcpy(state + Planet::Depth::kLeft, origins + pattern.origin * kOriginBytes, kOriginBytes);
		state[Planet::Depth::kRadius + 1] = pattern.radius;
		state[Planet::Depth::kCircles + 1] = pattern.circles;
		const uint shift = (pattern.colorShift - 1) & 63;
		state[Planet::Depth::kColorStep] = pattern.colorShift && shift < 8 ? (byte)(-(1 << shift)) : 0;
		return pattern.paletteStep;
	}

	static void circle(byte *screen, byte *state) {
		uint16 radius = READ_BE_UINT16(state + Planet::Depth::kRadius), minor = 0, major = radius - 1;

		if (radius <= 1)
			return;

		const uint16 left = READ_BE_UINT16(state + Planet::Depth::kLeft),
				right = READ_BE_UINT16(state + Planet::Depth::kRight);
		const uint16 top = READ_BE_UINT16(state + Planet::Depth::kTop),
				bottom = READ_BE_UINT16(state + Planet::Depth::kBottom);

		auto pixel = [=](uint16 x, uint16 y) {
			int offset = (int16)(y * Planar::kPitch) + ((x & 0xfff0) >> 1);

			if (offset < 0 || offset + Planar::kGroupBytes > Planar::kScreenBytes)
				return;

			uint16 mask = 0x8000 >> (x & 15);

			for (uint plane = 0; plane < 4; ++plane) {
				byte *word = screen + offset + plane * 2;
				uint16 value = READ_BE_UINT16(word) & ~mask;

				if (state[Planet::Depth::kColor] & (0x10 << plane))
					value |= mask;

				WRITE_BE_UINT16(word, value);
			}
		};

		auto mirror = [=](uint16 x, uint16 y) {
			y >>= 1;
			pixel(left + x, top + y);
			pixel(right - x, top + y);
			pixel(right - x, bottom - y);
			pixel(left + x, bottom - y);
		};

		do {
			uint32 distance = (uint32)radius * radius - (uint32)major * major;
			do {
				if (minor <= 125 && major <= 160) {
					mirror(major, minor);
					if (major <= 125)
						mirror(minor, major);
				}

				++minor;
			} while ((uint32)minor * minor < distance);
			--minor;
			--major;
		} while (major > minor);
	}

	static bool nextCircle(byte *state) {
		if (state[Planet::Depth::kColorStep]) {
			if (!((state[Planet::Depth::kColor] + state[Planet::Depth::kColorStep]) & 0xf0)) {
				state[Planet::Depth::kColorStep] = -state[Planet::Depth::kColorStep];
				state[Planet::Depth::kColor] += state[Planet::Depth::kColorStep];
			}

			state[Planet::Depth::kColor] += state[Planet::Depth::kColorStep];
		}

		WRITE_BE_UINT16(state + Planet::Depth::kRadius, READ_BE_UINT16(state + Planet::Depth::kRadius) - 1);
		uint16 count = READ_BE_UINT16(state + Planet::Depth::kCircles) - 1;
		WRITE_BE_UINT16(state + Planet::Depth::kCircles, count);

		if (!count)
			state[Planet::Depth::kColor] = 0;

		return count != 0;
	}
};

} // namespace CBlood

#endif
