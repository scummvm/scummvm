/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
#ifndef CBLOOD_FLIGHT_SCENERY_H
#define CBLOOD_FLIGHT_SCENERY_H

#include "common/scummsys.h"
#include "common/endian.h"
#include "cblood/flight_terrain.h"
#include "cblood/flight_indicators.h"

namespace CBlood {
namespace FlightScenery {

inline uint32 swapWords(uint32 value) {
	return (value << 16) | (value >> 16);
}

inline bool prepareEntry(const byte *field, const byte *records, byte *flight, byte *depth) {
	const uint16 index = READ_BE_UINT16(flight);
	const int16 curve = int16(READ_BE_UINT16(records + int16(index)));
	const uint16 sample = field[0x400 + curve];
	const uint16 oldAltitude = READ_BE_UINT16(flight + 26);
	uint16 altitude = int16(oldAltitude) < int16(sample) ? sample : oldAltitude;
	altitude += 4;
	if (altitude < 64) altitude = 64;
	WRITE_BE_UINT16(flight + 26, altitude);
	const uint16 distance = READ_BE_UINT16(flight + 4);
	if (distance == 2) return false;
	for (int i = 0; i < 256; ++i) WRITE_BE_UINT16(depth + i * 2, 127);
	WRITE_BE_UINT16(flight + 4, distance - 1);
	WRITE_BE_UINT16(flight + 2, index);
	WRITE_BE_UINT16(flight + 6, distance - 1);
	return true;
}

inline bool stepApproach(byte *screen, byte *overlay, const byte *field, const byte *records,
		byte *flight, byte *depth) {
	uint16 renderOffset = READ_BE_UINT16(flight + 2);
	uint16 distance = READ_BE_UINT16(flight + 6);
	FlightTerrain::Buffers buffers = {field, overlay, depth, 0, 0};
	do {
		FlightTerrain::drawSlice(buffers, records, 0, renderOffset, distance,
			READ_BE_UINT32(flight + 26), 0x400, 128);
		distance += 50;
	} while (int16(distance) < 500);
	WRITE_BE_UINT16(flight + 2, renderOffset);
	WRITE_BE_UINT16(flight + 6, distance);
	FlightIndicators::blit(screen, overlay);
	uint16 firstDistance = READ_BE_UINT16(flight + 4);
	if (firstDistance == 2) return true;
	for (int i = 0; i < 256; ++i) WRITE_BE_UINT16(depth + i * 2, 127);
	--firstDistance;
	WRITE_BE_UINT16(flight + 4, firstDistance);
	WRITE_BE_UINT16(flight + 2, READ_BE_UINT16(flight));
	WRITE_BE_UINT16(flight + 6, firstDistance);
	return false;
}

inline void drawApproach(byte *screen, byte *overlay, const byte *field, const byte *records,
		byte *flight, byte *depth) {
	if (!prepareEntry(field, records, flight, depth)) return;
	while (!stepApproach(screen, overlay, field, records, flight, depth)) {}
}

inline void interpolate(const byte *previous, const byte *next, byte *rows,
		uint16 count, uint16 &seed) {
	for (int x = 0; x < 256; ++x) {
		const int delta = int(next[x]) - int(previous[x]);
		const int32 step = int32(int16(delta * 256 / (count - 1))) * 256;
		uint32 height = next[x] < 28 ? 28 : next[x];
		for (int row = count; row > 0; --row) {
			rows[row * 256 + x] = byte(height);
			if (uint16(height) != 28) {
				height = swapWords(swapWords(height) - uint32(step));
				seed = uint16(uint32(seed) * 0x3171 - 1);
				const int noise = ((seed & 255) >> 5) - 2;
				height = (height & 0xffffff00u) | byte(height - noise);
				if (int16(height) < 28) height = 28;
				else if (int16(height) >= 255) height = 255;
			}
		}
	}
}

inline void buildRows(const byte *field, const byte *records, byte *flight,
		const byte *spans, byte *spanState, byte *rows, uint16 &seed) {
	const uint16 oldOffset = READ_BE_UINT16(flight + 2);
	const uint16 nextOffset = (oldOffset & 0xff00) | byte(oldOffset + 4);
	WRITE_BE_UINT16(flight + 2, nextOffset);
	const uint16 spanOffset = READ_BE_UINT16(spanState + 4);
	const uint32 span = READ_BE_UINT32(spans + spanOffset);
	WRITE_BE_UINT32(spanState, span);
	WRITE_BE_UINT16(spanState + 4, spanOffset + 4);
	const int16 previousOffset = int16(READ_BE_UINT16(records + int16(oldOffset)));
	const int16 nextCurveOffset = int16(READ_BE_UINT16(records + int16(nextOffset)));
	interpolate(field + previousOffset, field + nextCurveOffset, rows, uint16(span), seed);
}

inline uint16 selectBand(byte *thresholds, int16 row, int16 baseline) {
	uint16 band = 6;
	for (int i = 0; i < 6; ++i) {
		byte *threshold = thresholds + 2 + i * 4;
		if (row <= int16(READ_BE_UINT16(threshold))) WRITE_BE_UINT16(threshold, uint16(row));
		else --band;
	}
	return row >= baseline ? 0xff00 : band;
}

inline void drawBands(byte *screen, byte *workspace, byte *thresholds,
		uint32 altitude, uint16 distance, uint16 baselineHeight) {
	const int16 height = int16(int32(altitude - (uint32(baselineHeight) << 16)) >> 11);
	const uint32 projected = 0x400000u + uint32(int32(height) * int16(0xff00u / distance));
	const int16 baseline = int16(projected >> 16);
	WRITE_BE_UINT16(thresholds, 5);
	for (int i = 0; i < 5; ++i) WRITE_BE_UINT32(thresholds + 2 + i * 4, 0x7f0000);
	WRITE_BE_UINT32(thresholds + 20, 0x7f0000);
	selectBand(thresholds, int16(READ_BE_UINT16(workspace + 0x310 + 255 * 2)), baseline);
	uint16 mask = 2;
	int base = 0x88;
	const uint32 increments[] = {0xb000, 0x9000, 0x7000, 0x6000, 0x4000, 0x2f000};
	for (int column = 255; column >= 1; --column) {
		byte *current = workspace + 0x310 + column * 2;
		byte *previous = workspace + 0x510 + column * 2;
		const int16 row = int16(READ_BE_UINT16(current));
		const int16 old = int16(READ_BE_UINT16(previous));
		uint16 band = selectBand(thresholds, row, baseline);
		if (row < old) {
			int16 doubled = int16(uint16(row) * 2);
			if (doubled < 0) doubled = 0;
			int offset = base + int16(READ_BE_UINT16(workspace + 16 + doubled));
			const int16 count = int16(old - row - 1);
			if (count >= 0 && count <= 126) {
				const int16 previousBand = int16(READ_BE_UINT16(thresholds));
				if (int16(band) >= 0 && previousBand >= 0)
					band = uint16(band + (int16(previousBand - band) >> 1));
				uint16 bandRows = band;
				WRITE_BE_UINT16(thresholds, band);
				for (int r = 0; r <= count; ++r) {
					const uint16 color = band == 0 ? 0 : 8 | (band & 7);
					for (int plane = 0; plane < 4; ++plane) {
						byte *pixel = screen + offset + plane * 2;
						uint16 value = READ_BE_UINT16(pixel) & uint16(~mask);
						if (color & (1 << plane)) value |= mask;
						WRITE_BE_UINT16(pixel, value);
					}
					if (--bandRows == 0xffff && int16(band) > 0) bandRows = --band;
					offset += 160;
				}
			}
			WRITE_BE_UINT16(previous, uint16(row));
		}
		const bool carry = (mask & 0x8000) != 0;
		mask = uint16((mask << 1) | (mask >> 15));
		if (carry) base -= 8;
		for (int i = 0; i < 6; ++i) {
			byte *threshold = thresholds + 2 + i * 4;
			WRITE_BE_UINT32(threshold, READ_BE_UINT32(threshold) + increments[i]);
		}
		WRITE_BE_UINT16(current, 127);
	}
}

inline void clearAboveDepth(byte *screen, const byte *depth) {
	for (int x = 0; x < 256; ++x) {
		const int16 count = int16(READ_BE_UINT16(depth + x * 2) - 1);
		if (count < 0) continue;
		const uint16 mask = uint16(~(0x8000u >> (x & 15)));
		byte *row = screen + 16 + (x / 16) * 8;
		for (int y = 0; y <= count; ++y, row += 160)
			for (int plane = 0; plane < 4; ++plane)
				WRITE_BE_UINT16(row + plane * 2, READ_BE_UINT16(row + plane * 2) & mask);
	}
}

inline void beginWipe(byte *flight, byte *spanState, byte *workspace, int &row) {
	WRITE_BE_UINT16(spanState + 4, 0);
	for (int i = 0; i < 128; ++i) WRITE_BE_UINT16(workspace + 16 + i * 2, i * 160);
	for (int i = 0; i < 256; ++i) {
		WRITE_BE_UINT16(workspace + 0x310 + i * 2, 127);
		WRITE_BE_UINT16(workspace + 0x510 + i * 2, 127);
	}
	WRITE_BE_UINT16(flight + 4, 2);
	WRITE_BE_UINT16(flight + 2, READ_BE_UINT16(flight));
	WRITE_BE_UINT16(flight + 6, 2);
	row = 0;
}

inline bool stepWipe(byte *screen, byte *overlay, const byte *field, const byte *records,
		byte *flight, const byte *spans, byte *spanState, byte *rows, byte *workspace,
		byte *thresholds, uint16 baseline, uint16 &seed, int &row) {
	if (!row) {
		buildRows(field + 0x380, records, flight, spans, spanState, rows, seed);
		row = 1;
	}
	const uint16 distance = READ_BE_UINT16(flight + 6);
	FlightTerrain::Buffers buffers = {rows, overlay, workspace + 0x310, 0, 0};
	FlightTerrain::drawSides(buffers, distance, 0, READ_BE_UINT32(flight + 26), row * 256 + 128, 128);
	drawBands(screen + 0xb40, workspace, thresholds, READ_BE_UINT32(flight + 26), distance, baseline);
	++row;
	const uint16 nextDistance = distance + READ_BE_UINT16(spanState);
	WRITE_BE_UINT16(flight + 6, nextDistance);
	if (int16(nextDistance) >= 450) {
		clearAboveDepth(screen + 0xb40, workspace + 0x510);
		return true;
	}
	const uint16 remaining = READ_BE_UINT16(spanState + 2) - 1;
	WRITE_BE_UINT16(spanState + 2, remaining);
	if (!remaining) row = 0;
	return false;
}

inline void drawWipe(byte *screen, byte *overlay, const byte *field, const byte *records,
		byte *flight, const byte *spans, byte *spanState, byte *rows, byte *workspace,
		byte *thresholds, uint16 baseline, uint16 &seed) {
	int row;
	beginWipe(flight, spanState, workspace, row);
	while (!stepWipe(screen, overlay, field, records, flight, spans, spanState, rows,
		workspace, thresholds, baseline, seed, row)) {}
}

} // namespace FlightScenery
} // namespace CBlood
#endif
