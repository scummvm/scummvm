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

uint16 initPoints(byte *records, uint32 &seed);

inline int16 shiftPoint(int16 value, uint count) {
	count &= 63;
	return value >> (count < 16 ? count : 15);
}

uint16 projectPoints(byte *screen, byte *records, byte *context, uint32 &seed, uint32 reseedShifts = 2);

void palettes(byte *destination, const byte *source, uint16 selector);

void curve(byte *state);

void initBuffer(byte *packed, const byte *screen);

void blit(byte *screen, const byte *packed);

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
