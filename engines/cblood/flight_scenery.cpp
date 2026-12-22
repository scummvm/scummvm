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

#include "cblood/flight_model.h"
#include "cblood/flight_scenery.h"
#include "cblood/flight_terrain.h"

namespace CBlood {
namespace FlightScenery {

static const byte kFloor = 28;
static const uint32 kBandSteps[] = {0xb000, 0x9000, 0x7000, 0x6000, 0x4000, 0x2f000};

enum {
	kColumns = FlightState::kDepthColumns,
	kBottomRow = 127,
	kWipeEnd = 450,
	kFieldInset = 0x380,
	kLeftMargin = 2 * Planar::kGroupBytes,
	kViewportTop = FlightIndicators::kViewportStart - kLeftMargin,
	kRowOffsets = 16,
	kCurrentRows = 0x310,
	kPreviousRows = kCurrentRows + kColumns * sizeof(uint16),
	kBandCount = ARRAYSIZE(kBandSteps),
	kInitialThreshold = kBottomRow << 16,
	kHorizon = 64 << 16,
	kProjectionScale = 0xff00
};

static uint32 swapWords(uint32 value) {
	return (value << 16) | (value >> 16);
}

bool prepareEntry(const byte *field, const byte *records, FlightState &state, byte *depth) {
	const uint16 index = state.updateOffset;
	const int16 curve = READ_BE_INT16(records + (int16)index);
	const uint16 sample = field[FlightState::kSampleBase + curve];
	const uint16 oldAltitude = state.altitude();
	uint16 altitude = (int16)oldAltitude < (int16)sample ? sample : oldAltitude;
	altitude += 4;

	if (altitude < 64)
		altitude = 64;

	state.setAltitude(altitude);
	const uint16 distance = state.distance;

	if (distance == FlightState::kMinDistance)
		return false;

	FlightState::resetDepth(depth);

	state.distance = distance - 1;
	state.renderOffset = index;
	state.renderDistance = distance - 1;

	return true;
}

bool stepApproach(
		byte *screen, byte *overlay, const byte *field, const byte *records, FlightState &state, byte *depth) {
	uint16 renderOffset = state.renderOffset;
	uint16 distance = state.renderDistance;
	FlightTerrain::Buffers buffers = {field, overlay, depth, 0, 0};

	do {
		FlightTerrain::drawSlice(
				buffers, records, 0, renderOffset, distance, state.height, FlightState::kSampleBase,
				FlightState::kDepthCenter);
		distance += FlightState::kSliceStep;
	} while ((int16)distance < FlightState::kFarDistance);
	state.renderOffset = renderOffset;
	state.renderDistance = distance;
	FlightIndicators::blit(screen, overlay);

	uint16 firstDistance = state.distance;

	if (firstDistance == FlightState::kMinDistance)
		return true;

	FlightState::resetDepth(depth);

	--firstDistance;
	state.distance = firstDistance;
	state.renderOffset = state.updateOffset;
	state.renderDistance = firstDistance;

	return false;
}

static void interpolate(const byte *previous, const byte *next, byte *rows, uint16 count, uint16 &seed) {
	for (int x = 0; x < kColumns; ++x) {
		const int delta = (int)next[x] - (int)previous[x];
		const int16 slope = (int16)(delta * 256 / (count - 1));
		const int32 step = (int32)slope * 256;
		uint32 height = MAX(next[x], kFloor);

		for (int row = count; row > 0; --row) {
			rows[row * kColumns + x] = (byte)height;
			if ((uint16)height != kFloor) {
				height = swapWords(swapWords(height) - (uint32)step);
				seed = (uint16)((uint32)seed * 0x3171 - 1);

				const int noise = ((seed & 255) >> 5) - 2;
				height = (height & 0xffffff00u) | (byte)(height - noise);

				if ((int16)height < kFloor)
					height = kFloor;
				else if ((int16)height >= 255)
					height = 255;
			}
		}
	}
}

void buildRows(const byte *field, const byte *records, FlightState &state, const byte *spans, byte *spanState,
		byte *rows, uint16 &seed) {
	const uint16 oldOffset = state.renderOffset;
	const uint16 nextOffset = FlightState::nextRecord(oldOffset);
	state.renderOffset = nextOffset;
	const uint16 spanOffset = READ_BE_UINT16(spanState + 4);
	const uint32 span = READ_BE_UINT32(spans + spanOffset);
	WRITE_BE_UINT32(spanState, span);
	WRITE_BE_UINT16(spanState + 4, spanOffset + 4);
	const int16 previousOffset = READ_BE_INT16(records + (int16)oldOffset);
	const int16 nextCurveOffset = READ_BE_INT16(records + (int16)nextOffset);
	interpolate(field + previousOffset, field + nextCurveOffset, rows, (uint16)span, seed);
}

static uint16 selectBand(byte *thresholds, int16 row, int16 baseline) {
	uint16 band = kBandCount;

	for (int i = 0; i < kBandCount; ++i) {
		byte *threshold = thresholds + 2 + i * 4;
		if (row <= READ_BE_INT16(threshold))
			WRITE_BE_INT16(threshold, row);
		else
			--band;
	}

	return row >= baseline ? 0xff00 : band;
}

void drawBands(
		byte *screen, byte *workspace, byte *thresholds, uint32 altitude, uint16 distance, uint16 baselineHeight) {
	const int16 height = (int16)((int32)(altitude - ((uint32)baselineHeight << 16)) >> 11);
	const uint32 projected = kHorizon + (uint32)((int32)height * (int16)(kProjectionScale / distance));
	const int16 baseline = (int16)(projected >> 16);
	WRITE_BE_UINT16(thresholds, kBandCount - 1);

	for (int i = 0; i < kBandCount - 1; ++i)
		WRITE_BE_UINT32(thresholds + 2 + i * 4, kInitialThreshold);

	WRITE_BE_UINT32(thresholds + 20, kInitialThreshold);
	selectBand(thresholds, READ_BE_INT16(workspace + kCurrentRows + (kColumns - 1) * 2), baseline);
	uint16 mask = 2;
	int base = kLeftMargin + FlightIndicators::kViewportBytes - Planar::kGroupBytes;

	for (int column = kColumns - 1; column >= 1; --column) {
		byte *current = workspace + kCurrentRows + column * 2;
		byte *previous = workspace + kPreviousRows + column * 2;
		const int16 row = READ_BE_INT16(current);
		const int16 old = READ_BE_INT16(previous);
		uint16 band = selectBand(thresholds, row, baseline);

		if (row < old) {
			int16 doubled = (int16)((uint16)row * 2);
			if (doubled < 0)
				doubled = 0;

			int offset = base + READ_BE_INT16(workspace + kRowOffsets + doubled);
			const int16 count = (int16)(old - row - 1);

			if (count >= 0 && count < kBottomRow) {
				const int16 previousBand = READ_BE_INT16(thresholds);
				if ((int16)band >= 0 && previousBand >= 0)
					band = (uint16)(band + ((int16)(previousBand - band) >> 1));

				uint16 bandRows = band;
				WRITE_BE_UINT16(thresholds, band);

				for (int r = 0; r <= count; ++r) {
					const uint16 color = band == 0 ? 0 : 8 | (band & 7);
					for (int plane = 0; plane < 4; ++plane) {
						byte *pixel = screen + offset + plane * 2;
						uint16 value = READ_BE_UINT16(pixel) & (uint16)(~mask);

						if (color & (1 << plane))
							value |= mask;

						WRITE_BE_UINT16(pixel, value);
					}

					if (--bandRows == 0xffff && (int16)band > 0)
						bandRows = --band;

					offset += Planar::kPitch;
				}
			}

			WRITE_BE_INT16(previous, row);
		}

		const bool carry = (mask & 0x8000) != 0;
		mask = (uint16)((mask << 1) | (mask >> 15));

		if (carry)
			base -= Planar::kGroupBytes;

		for (int i = 0; i < kBandCount; ++i) {
			byte *threshold = thresholds + 2 + i * 4;
			WRITE_BE_UINT32(threshold, READ_BE_UINT32(threshold) + kBandSteps[i]);
		}

		WRITE_BE_UINT16(current, kBottomRow);
	}
}

void clearAboveDepth(byte *screen, const byte *depth) {
	for (int x = 0; x < kColumns; ++x) {
		const int16 count = (int16)(READ_BE_UINT16(depth + x * 2) - 1);
		if (count < 0)
			continue;

		const uint16 mask = (uint16)(~(0x8000u >> (x & 15)));
		byte *row = screen + kLeftMargin + (x / 16) * Planar::kGroupBytes;

		for (int y = 0; y <= count; ++y, row += Planar::kPitch)
			for (int plane = 0; plane < 4; ++plane)
				WRITE_BE_UINT16(row + plane * 2, READ_BE_UINT16(row + plane * 2) & mask);
	}
}

void Wipe::begin(FlightState &state) {
	WRITE_BE_UINT16(spanState + 4, 0);

	for (int i = 0; i < 128; ++i)
		WRITE_BE_UINT16(workspace + kRowOffsets + i * 2, i * Planar::kPitch);

	for (int i = 0; i < kColumns; ++i) {
		WRITE_BE_UINT16(workspace + kCurrentRows + i * 2, kBottomRow);
		WRITE_BE_UINT16(workspace + kPreviousRows + i * 2, kBottomRow);
	}

	state.distance = FlightState::kMinDistance;
	state.renderOffset = state.updateOffset;
	state.renderDistance = FlightState::kMinDistance;
	row = 0;
}

bool Wipe::step(byte *screen, FlightModel &model) {
	if (!row) {
		buildRows(model.field + kFieldInset, model.records, model.motion, spans, spanState, rows, model.terrain.seed);
		row = 1;
	}

	FlightState &state = model.motion;
	const uint16 distance = state.renderDistance;
	FlightTerrain::Buffers buffers = {rows, model.overlay, workspace + kCurrentRows, 0, 0};
	FlightTerrain::drawSides(buffers, distance, 0, state.height, row * kColumns + FlightState::kDepthCenter,
			FlightState::kDepthCenter);
	drawBands(screen + kViewportTop, workspace, thresholds, state.height, distance, model.sceneryBaseline);
	++row;
	const uint16 nextDistance = distance + READ_BE_UINT16(spanState);
	state.renderDistance = nextDistance;

	if ((int16)nextDistance >= kWipeEnd) {
		clearAboveDepth(screen + kViewportTop, workspace + kPreviousRows);
		return true;
	}

	const uint16 remaining = READ_BE_UINT16(spanState + 2) - 1;
	WRITE_BE_UINT16(spanState + 2, remaining);

	if (!remaining)
		row = 0;

	return false;
}

} // namespace FlightScenery
} // namespace CBlood
