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

#ifndef CBLOOD_FLIGHT_CURVE_H
#define CBLOOD_FLIGHT_CURVE_H

#include "common/scummsys.h"

namespace CBlood {
namespace FlightCurve {

enum Variation {
	kRandom,
	kRandomByte,
	kRandomWord,
	kRandomPositive,
	kMinusFour,
	kThree,
	kIncrement,
	kDecrement,
	kMirror,
	kZero
};

struct Result {
	uint16 value;
	bool extend;
};

struct Endpoints {
	uint16 right, midpoint;
};

inline uint16 nextCurveRandom(uint16 &seed) {
	seed = (uint16)((uint32)seed * 0x3171 - 1);
	return seed;
}

inline Result variation(Variation kind, uint16 &seed, uint16 phase, uint16 midpoint, uint16 stride, bool extend) {
	uint16 value = 0;
	const uint16 old = seed;

	if (kind <= kRandomPositive) {
		value = nextCurveRandom(seed);
		extend = (uint16)((uint32)old * 0x3171) == 0;
	} else if (kind == kMinusFour)
		value = 0xfffc;
	else if (kind == kThree)
		value = 3;
	else if (kind == kIncrement) {
		value = ++seed;
		extend = old == 0xffff;
	} else if (kind == kDecrement) {
		value = --seed;
		extend = old == 0;
	} else if (kind == kMirror) {
		const uint16 first = (uint16)(stride - midpoint);
		value = (uint16)(first - midpoint);
		extend = first < midpoint;
	}

	const bool shift = kind == kRandomByte || kind == kRandomWord || kind == kRandomPositive ||
			kind == kIncrement || kind == kDecrement || kind == kMirror;
	if (kind == kRandomWord)
		value |= 0xff80;

	if (kind == kRandomPositive)
		value &= 127;

	if (shift) {
		const unsigned width = kind == kRandomWord ? 16 : 8, count = phase & 63;
		const uint16 mask = width == 16 ? 0xffff : 0xff;
		const uint16 bits = value & mask;
		const bool arithmetic = kind != kRandomPositive;
		const bool sign = arithmetic && (bits & (1u << (width - 1)));

		if (count)
			extend = count > width ? sign : ((bits >> (count - 1)) & 1);

		uint16 shifted;

		if (count >= width)
			shifted = sign ? mask : 0;
		else if (!count)
			shifted = bits;
		else
			shifted = (uint16)((bits >> count) | (sign ? (mask ^ (mask >> count)) : 0));
		value = (value & ~mask) | shifted;
	}

	return {value, extend};
}

inline Endpoints subdivide(
		byte *heights, Variation kind, uint16 &seed, uint16 phase, uint16 count, uint16 stride, Endpoints state) {
	do {
		const bool pure = phase == 7;
		byte *left = heights;

		for (uint32 i = 0, n = count ? count : 65536; i < n; ++i) {
			byte *at = left + (int16)stride;
			state.right = (pure ? state.right & 0xff00 : 0) | at[(int16)stride];
			state.midpoint = (uint16)(state.right + ((pure ? state.midpoint & 0xff00 : 0) | *left));

			const bool extend = state.midpoint & 1;
			state.midpoint >>= 1;
			uint16 height = state.midpoint;

			if (!pure) {
				const Result result = variation(kind, seed, phase, state.midpoint, stride, extend);
				const byte rotated =
						(byte)((result.value << 2) | ((uint16)result.extend << 1) | (result.value >> 15));
				height = (uint16)(state.midpoint + (int8)rotated);

				if ((int16)height < 0)
					height = 0;
				else if (height >= 255)
					height = state.midpoint;
			}

			*at = (byte)height;
			left = at + (int16)stride;
		}

		if (!pure)
			++phase;

		count = (uint16)(count * 2);
		stride >>= 1;
	} while (stride);

	return state;
}

inline Endpoints seedCurve(byte *heights, Variation kind, uint16 &seed, Endpoints state) {
	for (int offset = 0x80; offset <= 0x180; offset += 0x40)
		heights[offset] = (byte)nextCurveRandom(seed);

	return subdivide(heights, kind, seed, 2, 7, 32, state);
}

} // namespace FlightCurve
} // namespace CBlood

#endif
