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

#include "cblood/planet.h"
#include "common/endian.h"

namespace CBlood {
namespace Planet {

uint16 initPoints(byte *records, uint32 &seed) {
	uint16 count = ((uint16)nextRandom(seed) >> 8) | 0x40;

	for (int i = 0; i <= count; ++i) {
		byte *record = records + i * Depth::kPointSize;
		WRITE_BE_UINT32(record, 0);
		WRITE_BE_UINT16(record + Depth::kX, nextRandom(seed));
		WRITE_BE_INT16(record + Depth::kY, (int16)nextRandom(seed) >> 2);
		WRITE_BE_UINT16(record + Depth::kZ, nextRandom(seed) & Depth::kDepthMask);
	}

	return count;
}

uint16 projectPoints(byte *screen, byte *records, byte *context, uint32 &seed, uint32 reseedShifts) {
	uint16 lastWord = 0;
	const uint16 count = READ_BE_UINT16(context + Depth::kLastPoint);
	const uint16 step = READ_BE_UINT16(context + Depth::kDepthStep);

	for (int i = 0; i <= count; ++i) {
		byte *record = records + i * Depth::kPointSize;
		uint16 mask = READ_BE_UINT16(record + Depth::kPixelMask);
		byte *old = screen + READ_BE_INT16(record + Depth::kPixelOffset);

		for (int plane = 0; plane < 4; ++plane)
			WRITE_BE_UINT16(old + plane * 2, READ_BE_UINT16(old + plane * 2) & ~mask);

		uint16 depth = READ_BE_UINT16(record + Depth::kZ);

		if (depth & 0x8000) {
			WRITE_BE_INT16(record + Depth::kX, shiftPoint((int16)nextRandom(seed), reseedShifts >> 16));
			WRITE_BE_INT16(record + Depth::kY, shiftPoint((int16)nextRandom(seed), reseedShifts));
			lastWord = (uint16)(((seed & 65535) * kRandomHigh) >> 16);
			WRITE_BE_UINT16(record + Depth::kZ, (nextRandom(seed) & Depth::kDepthMask) | 0x1800);
			continue;
		}

		WRITE_BE_UINT16(record + Depth::kZ, depth + step);
		byte color = (byte)(~(depth >> 6));
		context[Depth::kColor] = color < 0x90 ? 0x90 : color;
		int16 scale = (int16)(0xfffff / (depth + 16));
		int16 x = (int16)((READ_BE_INT16(record + Depth::kX) * (int32)scale >> 16) + 160);
		lastWord = (uint16)x;

		int16 y = (int16)((READ_BE_INT16(record + Depth::kY) * (int32)scale >> 16) + 80);

		if (x < 0 || x >= 319 || y <= 18 || y > 143) {
			WRITE_BE_UINT16(record + Depth::kZ, 0);
			continue;
		}

		int offset = y * Planar::kPitch + (x / Planar::kPixelsPerGroup) * Planar::kGroupBytes;
		mask = 0x8000 >> (x & 15);

		for (int plane = 0; plane < 4; ++plane) {
			byte *pixel = screen + offset + plane * 2;
			uint16 word = READ_BE_UINT16(pixel) & ~mask;

			if (context[Depth::kColor] & (0x10 << plane))
				word |= mask;

			WRITE_BE_UINT16(pixel, word);
		}

		WRITE_BE_UINT16(record + Depth::kPixelMask, mask);
		WRITE_BE_UINT16(record + Depth::kPixelOffset, offset);
	}

	return lastWord;
}

void palettes(byte *destination, const byte *source, uint16 selector) {
	int offset = selector > kPaletteLimit ? selector - kPaletteWrap : selector;
	const bool reversed = (offset & 1) != 0;
	const int base = (offset & ~1) + sizeof(uint16);
	const int lastColor = 11 * sizeof(uint16);

	for (int i = 0; i < 13; ++i) {
		int from = base + (reversed ? lastColor - 2 * i : 2 * i);
		memcpy(destination + 6 + 2 * i, source + from, 2);
	}

	for (int i = 0; i < 7; ++i) {
		int from = base + (reversed ? lastColor - 4 * i : 4 * i);
		memcpy(destination + 34 + 2 * i, source + from, 2);
	}
}

void curve(byte *state) {
	uint16 span = READ_BE_UINT16(state);
	int height = 0, cursor = kCurveTable;

	for (int x = span - 1; x >= 1; --x) {
		state[cursor++] = (height * 0x1400) >> 12;

		int difference = span * span - x * x;

		do {
			++height;
		} while (height * height < difference);
		--height;
	}

	state[cursor] = state[cursor - 1];
	WRITE_BE_UINT16(state, span - kCurveInset);
}

void initBuffer(byte *packed, const byte *screen) {
	const byte *src = screen + kScreenStart;
	byte *dst = packed + Planar::kGroupBytes;
	for (int row = 0; row < kPlanetRows; ++row)
		memcpy(dst + row * kPackedPitch, src + row * Planar::kPitch, kPackedPitch);
}

void blit(byte *screen, const byte *packed) {
	const byte *src = packed + 2 * Planar::kGroupBytes;
	byte *dst = screen + kScreenStart + Planar::kGroupBytes;
	for (int row = 0; row < kPlanetRows; ++row)
		memcpy(dst + row * Planar::kPitch, src + row * kPackedPitch, kBlitWidth);
}

} // namespace Planet
} // namespace CBlood
