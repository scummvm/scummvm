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

#ifndef CBLOOD_FLIGHT_TERRAIN_H
#define CBLOOD_FLIGHT_TERRAIN_H

#include "cblood/flight_state.h"

namespace CBlood {
namespace FlightTerrain {

inline int signedWord(uint32 value) {
	return (int)(value & 65535) - ((value & 32768) ? 65536 : 0);
}

inline uint32 shiftSigned(uint32 value, unsigned count) {
	if (!count)
		return value;

	return (value >> count) | ((value & 0x80000000u) ? (~(uint32)0 << (32 - count)) : 0);
}

struct Cursor {
	int sample, depth, column;
	uint16 mask, width, remaining;
	uint32 height;
};

struct Buffers {
	const byte *samples;
	byte *overlay, *depth;
	int overlayOrigin, depthOrigin;
};

inline void plot(Buffers &buffers, Cursor &cursor, uint32 height, bool inclusive, int lane) {
	const int row = signedWord(height >> 16);
	byte *depth = buffers.depth + buffers.depthOrigin + cursor.depth * 2;
	const int old = READ_BE_INT16(depth);

	if (inclusive ? row > old : row >= old)
		return;

	WRITE_BE_INT16(depth, row);

	if (row < 0)
		return;

	byte *pixel = buffers.overlay + buffers.overlayOrigin + cursor.column + signedWord((uint32)(row * 64 + lane));
	WRITE_BE_UINT16(pixel, READ_BE_UINT16(pixel) | cursor.mask);
}

inline void nextPixel(Cursor &cursor, int step) {
	cursor.depth += step;
	const bool carry = step > 0 ? (cursor.mask & 1) != 0 : (cursor.mask & 0x8000) != 0;
	cursor.mask = step > 0 ? (uint16)((cursor.mask >> 1) | ((uint32)cursor.mask << 15))
			: (uint16)(((uint32)cursor.mask << 1) | (cursor.mask >> 15));
	if (carry)
		cursor.column += 4 * step;
}

inline void drawNear(Buffers &buffers, Cursor &cursor, int step, uint16 scale, byte waterHeight) {
	for (;;) {
		cursor.width = (uint16)(cursor.width + scale);

		const int previous = buffers.samples[cursor.sample];
		cursor.sample += step;
		const int current = buffers.samples[cursor.sample];
		const int difference = previous - current;
		const uint32 slope = (uint32)difference << 13;
		uint32 interpolated = cursor.height;

		for (;;) {
			plot(buffers, cursor, interpolated, difference != 0,
					difference == 0 && current <= waterHeight ? 2 : 0);
			nextPixel(cursor, step);

			if (difference)
				interpolated += slope;

			const bool borrow = cursor.width < 256;
			cursor.width = (uint16)(cursor.width - 256);
			cursor.remaining = (uint16)(cursor.remaining - 1);

			if (cursor.remaining == 65535)
				return;

			if (borrow) {
				if (difference)
					cursor.height += (uint32)(signedWord(shiftSigned(slope, 8)) * signedWord(scale));

				break;
			}
		}
	}
}

inline void drawFar(Buffers &buffers, Cursor &cursor, int step, uint16 scale, uint16 altitude, uint16 heightShift,
		bool centerFirst) {
	const unsigned shift = heightShift & 63;

	for (;;) {
		if (centerFirst) {
			const uint32 sample = buffers.samples[cursor.sample];
			const uint16 shifted = shift >= 16 ? 0 : (uint16)(sample << shift);
			const int delta = signedWord((uint32)altitude - shifted);
			const uint32 height = cursor.height + (uint32)(delta * signedWord(scale));
			plot(buffers, cursor, height, false, sample <= 28 ? 2 : 0);
		}

		nextPixel(cursor, step);
		cursor.width = (uint16)(cursor.width - 256);

		for (;;) {
			cursor.sample += step;
			cursor.width = (uint16)(cursor.width + scale);
			cursor.remaining = (uint16)(cursor.remaining - 1);

			if (cursor.remaining == 65535)
				return;

			if (cursor.width > 255)
				break;
		}

		centerFirst = true;
	}
}

typedef void (*PassHook)(const Buffers &, const Cursor &, void *);

inline Cursor drawSides(Buffers &buffers, uint16 distance, uint16 lateral, uint32 altitude, int sampleCenter,
		int depthCenter, PassHook firstPass = nullptr, void *context = nullptr) {
	assert(distance);
	const uint16 scale = (uint16)(0xff00u / distance);
	const bool near = scale > 255;
	const unsigned displacement = near ? ((uint32)scale * lateral) >> 24 : 0;

	Cursor center = {sampleCenter, depthCenter - (int)displacement, 28 - (int)((displacement >> 2) & ~3u),
			(uint16)(1u << (displacement & 15)), (uint16)(near ? 0xff00 : scale),
			(uint16)(near ? 127 + displacement : 118), 0x400000};
	if (near) {
		const uint32 delta = altitude - ((uint32)buffers.samples[sampleCenter] << 16);
		center.height += (uint32)(signedWord(shiftSigned(delta, 11)) * signedWord(scale));
	}

	Cursor cursor = center;

	if (near)
		drawNear(buffers, cursor, 1, scale, 28);
	else
		drawFar(buffers, cursor, 1, scale, (uint16)(altitude >> 11), 5, false);
	if (firstPass)
		firstPass(buffers, cursor, context);

	cursor = center;
	cursor.remaining = (uint16)(near ? 127 - displacement : 119);

	if (near)
		drawNear(buffers, cursor, -1, scale, 28);
	else
		drawFar(buffers, cursor, -1, scale, (uint16)(altitude >> 11), 5, true);
	return cursor;
}

inline Cursor drawSlice(Buffers &buffers, const byte *records, int recordOrigin, uint16 &renderOffset,
		uint16 distance, uint32 altitude, int sampleBase, int depthCenter) {
	const byte *record = records + recordOrigin + signedWord(renderOffset);
	const int sampleOffset = READ_BE_INT16(record);
	const uint16 lateral = READ_BE_UINT16(record + 2);
	renderOffset = FlightState::nextRecord(renderOffset);

	return drawSides(buffers, distance, lateral, altitude, sampleBase + sampleOffset, depthCenter);
}

inline void project(Buffers &buffers, const byte *records, FlightState &state, uint16 offset, uint16 distance) {
	state.renderOffset = offset;
	state.distance = distance;

	do {
		drawSlice(buffers, records, 0, offset, distance, state.height,
				FlightState::kSampleBase, FlightState::kDepthCenter);
		distance += FlightState::kSliceStep;
	} while (distance <= FlightState::kFarDistance);

	state.renderOffset = offset;
	state.renderDistance = distance;
}

} // namespace FlightTerrain
} // namespace CBlood

#endif
