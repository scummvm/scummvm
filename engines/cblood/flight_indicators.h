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
 */
#ifndef CBLOOD_FLIGHT_INDICATORS_H
#define CBLOOD_FLIGHT_INDICATORS_H

#include "common/endian.h"

namespace CBlood {
namespace FlightIndicators {

inline void clearViewport(byte *screen, byte *overlay) {
	for (int row = 0; row < 127; ++row)
		memset(screen + 0xb50 + row * 160, 0, 128);
	memset(overlay, 0, 127 * 64);
}

inline bool applyEdgeMask(byte *screen, const byte *descriptor) {
	const uint32 offset = READ_BE_UINT32(descriptor) - 0x78000u;
	const uint lastRow = READ_BE_UINT16(descriptor + 14);
	if (offset > 32000 - 8 || lastRow > (32000 - 8 - offset) / 160)
		return false;

	const uint16 mask = READ_BE_UINT16(descriptor + 4);
	uint16 planes[4];
	for (int i = 0; i < 4; ++i)
		planes[i] = READ_BE_UINT16(descriptor + 6 + i * 2);

	for (uint row = 0; row <= lastRow; ++row) {
		byte *word = screen + offset + row * 160;
		for (int i = 0; i < 4; ++i, word += 2)
			WRITE_BE_UINT16(word, (READ_BE_UINT16(word) & mask) | planes[i]);
	}
	return true;
}

struct State {
	uint16 altitude, speed, heading, mouseX, mouseY;
	uint16 phase, warning, progress, damage;
	bool syncRequested;
};

inline void orWord(byte *at, uint16 value) { WRITE_BE_UINT16(at, READ_BE_UINT16(at) | value); }
inline void orLong(byte *at, uint32 value) { WRITE_BE_UINT32(at, READ_BE_UINT32(at) | value); }

inline const byte *drawMask(byte *overlay, int offset, unsigned rotation, const byte *table) {
	uint16 remaining = READ_BE_UINT16(table);
	table += 2;
	rotation &= 31;
	do {
		uint32 value = READ_BE_UINT16(table);
		table += 2;
		if (rotation) value = (value >> rotation) | (value << (32 - rotation));
		orWord(overlay + offset, uint16(value));
		orWord(overlay + offset + 2, uint16(value));
		orWord(overlay + offset + 4, uint16(value >> 16));
		orWord(overlay + offset + 6, uint16(value >> 16));
		overlay += 64;
	} while (--remaining != 0xffff);
	return table;
}

inline void blit(byte *screen, byte *overlay) {
	for (int row = 0; row < 127; ++row) {
		for (int column = 0; column < 16; ++column) {
			byte *src = overlay + row * 64 + column * 4;
			byte *dst = screen + 0xb50 + row * 160 + column * 8;
			WRITE_BE_UINT32(dst, READ_BE_UINT32(src));
			WRITE_BE_UINT32(src, 0);
		}
	}
}

inline void draw(byte *screen, byte *overlay, const byte *masks, State &state) {
	uint16 inverted = 255 - state.altitude;
	if (int16(inverted) < 0) inverted = 0;
	const int altitudeRow = int16(uint16((inverted & 0xfffe) << 5));
	for (int row = 0; row < 2; ++row) {
		byte *bar = overlay + 0x200 + altitudeRow + row * 64;
		orWord(bar, 0x3f00); orWord(bar + 2, 0x3f00);
		orWord(bar + 60, 0xfc); orWord(bar + 62, 0xfc);
	}
	byte *speed = overlay + 0x1e88;
	uint16 speedMask = 0xfc;
	for (uint i = 0; i < state.speed; ++i) {
		orWord(speed, speedMask); orWord(speed + 2, speedMask);
		orWord(speed + 64, speedMask); orWord(speed + 66, speedMask);
		speedMask = (speedMask << 8) | (speedMask >> 8);
		if (int16(speedMask) < 0) speed += 4;
	}
	if (state.warning) {
		uint16 candidate = state.progress - 1;
		if (state.altitude > 240 || int16((state.altitude >> 3) - state.speed + 6) < 0)
			candidate = state.progress + 1;
		bool drawDefense = true;
		if (candidate > 127) {
			state.warning = state.progress = 0;
			if (int16(candidate) < 0) drawDefense = false;
			else { state.damage = 0x8080; state.syncRequested = true; }
		}
		if (drawDefense) {
			state.progress = candidate;
			const int row = int16(uint16((state.mouseY + 2) * 64));
			byte *left = overlay + row, *right = left + 64;
			uint16 remaining = candidate;
			while (int16(remaining = uint16(remaining - 16)) >= 0) {
				orLong(left, 0x55555555); left += 4; right -= 4; orLong(right, 0x55555555);
			}
			const unsigned shift = uint16(-remaining) & 63;
			const uint16 leftMask = shift >= 16 ? 0 : uint16(0x5555u << shift);
			const uint16 rightMask = shift - 1 >= 16 ? 0 : uint16(0x5555u >> (shift - 1));
			orWord(left, leftMask); orWord(left + 2, leftMask);
			orWord(right - 2, rightMask); orWord(right - 4, rightMask);
			const int offset = (candidate & 0xfff0) >> 2;
			const unsigned rotate = candidate & 15;
			const byte *next = drawMask(overlay + row - 128, offset, rotate, masks);
			drawMask(overlay + row - 128, 56 - offset, (~rotate) & 15, next);
		}
	}
	state.phase += 0x2000;
	int table = 0x1a;
	if (int16(state.phase) < 0) {
		const int heading = int8(state.heading);
		table = heading < 0 ? 0x42 : 0x2e;
		if (heading >= -9 && heading <= 9) table = 0x56;
	}
	const uint16 x = state.mouseX + 8;
	const uint16 offset = ((x >> 2) & 0xfffc) + uint16(state.mouseY << 6);
	drawMask(overlay, int16(offset), x & 15, masks + table);
	blit(screen, overlay);
}

} // namespace FlightIndicators
} // namespace CBlood
#endif
