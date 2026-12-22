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

#ifndef CBLOOD_PLANET_H
#define CBLOOD_PLANET_H

#include "cblood/planar.h"
#include "cblood/planet_state.h"
#include "cblood/planet_terrain.h"
#include "cblood/upcom_data.h"
#include "common/endian.h"
#include "common/util.h"

namespace CBlood {
namespace Planet {

enum {
	kMinSpawnX = 9,
	kMaxSpawnX = 247,
	kMinSpawnY = 20,
	kMaxSpawnY = 119,
	kStartChoice = 0x30,
	kRandomLow = 0xe62d,
	kRandomHigh = 0xbb40,
	kPaletteBytes = 450,
	kPaletteWrap = 256,
	kPaletteLimit = 422,
	kCurveTable = 8,
	kBandAngles = 48,
	kBandScale = 0xfaca,
	kBandScaleStep = 0x556,
	kPlanetRows = 2 * kFullSpan + 1,
	kPackedPitch = 8 * Planar::kGroupBytes,
	kPackedBytes = kPlanetRows * kPackedPitch + 2 * Planar::kGroupBytes,
	kPackedCenter = kFullSpan * kPackedPitch + 5 * Planar::kGroupBytes,
	kScreenStart = 50 * Planar::kPitch + 4 * Planar::kGroupBytes,
	kBlitWidth = kPackedPitch - 2 * Planar::kGroupBytes
};

inline bool inSpawnArea(PlanetLocation planet) {
	return planet.x() >= kMinSpawnX && planet.x() <= kMaxSpawnX &&
			planet.y() >= kMinSpawnY && planet.y() <= kMaxSpawnY;
}

template<class Random>
bool initCoordinates(byte *records, uint16 &selected, Random next) {
	AlienTable aliens(records);
	aliens.moveTo(Alien::kLastOffset, 0);

	for (int write = Alien::kLastOffset; write >= 0; write -= Alien::kRecordSize) {
		uint16 candidate;
		do {
			candidate = (uint16)next() >> 1;
		} while (!inSpawnArea(PlanetLocation(candidate)));

		int scan = Alien::kLastOffset;

		do {
			if (aliens.location(scan).packed == candidate)
				return false;

			scan -= Alien::kRecordSize;
		} while (scan > write);

		aliens.setHome(write, candidate);
	}

	selected = (uint16)next() & kStartChoice;
	return true;
}

inline uint32 swapWords(uint32 value) {
	return (value << 16) | (value >> 16);
}

inline int32 nextRandom(uint32 &seed) {
	uint32 low = seed & 65535, high = seed >> 16;
	seed = low * kRandomLow + swapWords(high * kRandomLow) + swapWords(low * kRandomHigh) + 1;
	return (int32)seed >> 2;
}

inline void clearViewport(byte *screen) {
	memset(screen + Depth::kViewTop * Planar::kPitch, 0, Depth::kViewRows * Planar::kPitch);
}

inline uint16 initPoints(byte *records, uint32 &seed) {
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

inline int16 shiftPoint(int16 value, uint count) {
	count &= 63;
	return value >> (count < 16 ? count : 15);
}

inline uint16 projectPoints(byte *screen, byte *records, byte *context, uint32 &seed, uint32 reseedShifts = 2) {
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

inline void palettes(byte *destination, const byte *source, uint16 selector) {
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

inline void curve(byte *state) {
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

inline void initBuffer(byte *packed, const byte *screen) {
	const byte *src = screen + kScreenStart;
	byte *dst = packed + Planar::kGroupBytes;
	for (int row = 0; row < kPlanetRows; ++row)
		memcpy(dst + row * kPackedPitch, src + row * Planar::kPitch, kPackedPitch);
}

inline void blit(byte *screen, const byte *packed) {
	const byte *src = packed + 2 * Planar::kGroupBytes;
	byte *dst = screen + kScreenStart + Planar::kGroupBytes;
	for (int row = 0; row < kPlanetRows; ++row)
		memcpy(dst + row * Planar::kPitch, src + row * kPackedPitch, kBlitWidth);
}

template<class PointHook>
void renderRange(byte *packed, const byte *field, const byte *state, uint first, uint end, PointHook pointHook) {
	uint16 span = READ_BE_UINT16(state), phase = READ_BE_UINT16(state + 2);
	auto point = [&](int x, int y, uint16 column) {
		pointHook(x, y, column);
		const int destination = kPackedCenter + (int16)(y * kPackedPitch + ((int16)(x & 0xfff0) >> 1));
		uint16 mask = 0x8000 >> (x & 15);
		int foldedY = (int8)y + 32;

		if (foldedY < 0)
			foldedY = -foldedY;
		else if (foldedY > 62)
			foldedY = 124 - foldedY;
		byte color = field[1 + (int16)((column << 6) + foldedY)] >> 5;

		if (!color)
			color = 1;

		for (int plane = 0; plane < 4; ++plane) {
			byte *pixel = packed + destination + plane * 2;
			uint16 word = READ_BE_UINT16(pixel) & ~mask;

			if (color & (1 << plane))
				word |= mask;

			WRITE_BE_UINT16(pixel, word);
		}
	};
	const uint bandSize = kQuadrants * (span + 1);

	while (first < end) {
		const uint band = first / bandSize;
		const uint bandEnd = MIN(end, (band + 1) * bandSize);
		const int scale = kBandScale - band * kBandScaleStep;
		const uint16 left = (phase & 0xff00) | (byte)(phase - state[kBandAngles + band]);
		const uint16 right = (phase & 0xff00) | (byte)(phase + state[kBandAngles + band]);
		uint row = (first - band * bandSize) / kQuadrants;

		while (first < bandEnd) {
			const int x = (state[kCurveTable + 1 + row] * scale) >> 16;
			const int y = span - row;

			do {
				const uint quadrant = first & 3;
				point(quadrant < 2 ? -x : x, quadrant == 1 || quadrant == 2 ? -y : y, quadrant < 2 ? left : right);
				++first;
			} while ((first & 3) && first < bandEnd);
			++row;
		}
	}
}

template<class PointHook>
void render(byte *packed, const byte *field, const byte *state, PointHook pointHook) {
	renderRange(packed, field, state, 0, pointCount(state), pointHook);
}

inline void drawSurface(byte *packed, const byte *terrain, const byte *state, uint first, uint count) {
	renderRange(packed, terrain + Terrain::kHeader, state + kCurve, first, first + count, [](int, int, uint16) {});
}

struct RenderPacer {
	uint64 credit;
	uint32 lastMillis;

	RenderPacer() : credit(0), lastMillis(0) {}

	void reset(uint32 now) {
		credit = 0;
		lastMillis = now;
	}

	uint advance(uint32 now, bool speech) {
		if ((int32)(now - lastMillis) < 0)
			return 0;

		const uint kPointMicros = 75;
		const uint kSpeechPointMicros = 117;
		const uint cost = speech ? kSpeechPointMicros : kPointMicros;
		credit += (uint64)(now - lastMillis) * 1000;
		lastMillis = now;
		uint points = (uint)(credit / cost);
		credit %= cost;

		return points;
	}
};

} // namespace Planet
} // namespace CBlood

#endif
