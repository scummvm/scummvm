/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers. See the COPYRIGHT file.
 * Distributed under the GNU General Public License, version 3 or later.
 * See the COPYING file for details.
 */
#ifndef CBLOOD_HYPERSPACE_H
#define CBLOOD_HYPERSPACE_H
#include "common/endian.h"

namespace CBlood {
struct Hyperspace {
	static int16 beginPattern(byte *state, const byte *origins, const byte *record) {
		memcpy(state + 4, origins + record[0] * 8, 8);
		state[1] = record[1];
		state[17] = record[2];
		uint shift = (record[3] - 1) & 63;
		state[2] = record[3] && shift < 8 ? byte(-(1 << shift)) : 0;
		return int8(record[4]);
	}

	static void circle(byte *screen, byte *state) {
		uint16 radius = READ_BE_UINT16(state), minor = 0, major = radius - 1;
		if (radius <= 1) return;
		const uint16 left = READ_BE_UINT16(state + 4), right = READ_BE_UINT16(state + 6);
		const uint16 top = READ_BE_UINT16(state + 8), bottom = READ_BE_UINT16(state + 10);
		auto pixel = [=](uint16 x, uint16 y) {
			int offset = int16(uint16(y * 160)) + ((x & 0xfff0) >> 1);
			if (offset < 0 || offset + 8 > 32000) return;
			uint16 mask = 0x8000 >> (x & 15);
			for (uint plane = 0; plane < 4; ++plane) {
				byte *word = screen + offset + plane * 2;
				uint16 value = READ_BE_UINT16(word) & ~mask;
				if (state[3] & (0x10 << plane)) value |= mask;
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
			uint32 distance = uint32(radius) * radius - uint32(major) * major;
			do {
				if (minor <= 125 && major <= 160) {
					mirror(major, minor);
					if (major <= 125) mirror(minor, major);
				}
				++minor;
			} while (uint32(minor) * minor < distance);
			--minor;
			--major;
		} while (major > minor);
	}

	static bool nextCircle(byte *state) {
		if (state[2]) {
			if (!((state[3] + state[2]) & 0xf0)) {
				state[2] = -state[2];
				state[3] += state[2];
			}
			state[3] += state[2];
		}
		WRITE_BE_UINT16(state, READ_BE_UINT16(state) - 1);
		uint16 count = READ_BE_UINT16(state + 16) - 1;
		WRITE_BE_UINT16(state + 16, count);
		if (!count) state[3] = 0;
		return count != 0;
	}
};
} // namespace CBlood
#endif
