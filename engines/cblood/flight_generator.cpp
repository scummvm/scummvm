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

#include "cblood/flight_generator.h"

namespace CBlood {
namespace FlightCurve {

static void clamp(byte *base) {
	for (int i = 0; i < kCurveSize; ++i)
		if (base[i] <= kFloorHeight)
			base[i] = kFloorHeight;
}

static void enterCanyon(GeneratorState &state, uint16 &curve, byte *record) {
	state.mode = kCanyonEntry;
	state.width = kEntryWidth;
	curve = (curve & kSliceMask) + kSliceCenter;
	WRITE_BE_UINT16(record, curve);
	state.target = curve;
}

static void initCanyon(GeneratorState &state) {
	state.altitudeLimit = 240;
	state.lateral = 0;
	state.mode = kCanyonSection;
	state.remaining = kCanyonSections;
	state.center = 256;
	state.driftDelay = 7;
	state.driftIndex = 6;
	state.driftDelta = 0;
}

static void narrowEntrance(GeneratorState &state, byte *field, uint16 curve) {
	const uint16 width = state.width;
	const Variation variation = state.selected[kCanyonVariation];
	byte *center = field + kSliceInset + (curve & kSliceMask) + kSliceCenter;
	byte *left = center - kCurveSize / 2;
	byte *right = center + kCurveSize / 2 - kWallWidth;

	memset(left + kWallWidth, kEntryHeight, kCurveSize - 2 * kWallWidth + 1);
	Endpoints end = {0xffff, kEntryHeight};
	end = subdivide(left, variation, state.seed, 2, 1, kWallWidth / 2, end);
	end = subdivide(right, variation, state.seed, 2, 1, kWallWidth / 2, end);

	memset(center + 1 - width, kFloorHeight, 2 * width + 1);
	end = subdivide(center - width, variation, state.seed, 2, 1, 16, end);
	state.width -= kEntryNarrowing;
	subdivide(center + width, variation, state.seed, 2, 1, 16, end);
	clamp(left);
}

static void driftCanyon(GeneratorState &state, const int16 *driftTable) {
	uint16 delay = --state.driftDelay;
	uint16 center = state.center, delta = state.driftDelta, index = state.driftIndex;

	if ((int16)delay < 0) {
		delta = driftTable[index / 2];
		center += delta;
		index = (index + 2) & kDriftMask;

		if (index == 0 || index == kDriftHalf)
			delay = nextCurveRandom(state.seed) & 31;
	} else {
		center += delta;

		if ((int16)center < 0) {
			center += 2;
			index = kDriftHalf;
			delay = 0;
		} else if ((int16)center >= kDriftLimit) {
			center -= 2;
			index = 0;
			delay = 0;
		}
	}

	state.driftDelay = delay;
	state.driftDelta = delta;
	state.center = center;
	state.driftIndex = index;
}

static void drawCanyon(GeneratorState &state, byte *field, uint16 curve) {
	const Variation variation = state.selected[kCanyonVariation];
	byte *base = field + kSliceInset + curve + (int16)state.center + kCanyonCenter;
	byte *center = base + kCanyonCenter;

	memset(base + kWallWidth, 255, kCanyonWidth - 2 * kWallWidth + 1);
	Endpoints end = {0, 0};
	end = subdivide(base, variation, state.seed, 3, 1, kWallWidth / 2, end);
	end = subdivide(base + kCanyonWidth - kWallWidth, variation, state.seed, 3, 1, kWallWidth / 2, end);

	*center = 0;
	center[16] = (byte)nextCurveRandom(state.seed);
	center[-16] = (byte)nextCurveRandom(state.seed);
	subdivide(center - 32, variation, state.seed, 3, 4, 8, end);
	clamp(base);
}

static bool advanceOpenTerrain(GeneratorState &state, byte *field, uint16 curve) {
	const int lateral = (int8)(state.lateral >> 16);
	const int step = kOpenStep - (lateral < 0 ? -lateral : lateral);
	state.progress += step * 4;

	if ((int16)state.progress < 0) {
		state.progress &= kProgressMask;
		state.entryStep = (uint16)step;
		return false;
	}

	const unsigned index = (state.progress >> 13) & 3;
	byte *base = field + (int16)curve + (nextCurveRandom(state.seed) & 63);
	state.previousCurve = curve;
	Endpoints end = {0, 0};
	seedCurve(base, state.selected[index], state.seed, end);
	clamp(base);
	return true;
}

void generate(GeneratorState &state, GeneratorEntry entry, byte *field, byte *record, uint16 current,
		uint16 curve, uint16 &externalProgress, const int16 *driftTable) {
	for (;;) {
		switch (entry) {
		case kEnterCanyon:
			externalProgress &= kProgressMask;
			state.entryStep = current;
			enterCanyon(state, curve, record);
			entry = kContinueCanyonEntry;
			break;

		case kContinueCanyonEntry: {
			if (state.width > kMinEntryWidth) {
				narrowEntrance(state, field, curve);
				return;
			}

			if ((int16)state.entryStep < 0) {
				entry = kSelectOpen;
				break;
			}

			const int distance = (int16)(state.target - current);
			if (distance >= -kEntryTolerance && distance <= kEntryTolerance)
				entry = kInitCanyon;
			else
				enterCanyon(state, curve, record);
			break;
		}

		case kInitCanyon:
			initCanyon(state);
			entry = kContinueCanyon;
			break;

		case kContinueCanyon:
			curve &= kSliceMask;
			if ((int16)--state.remaining < 0) {
				entry = kSelectOpen;
				break;
			}

			driftCanyon(state, driftTable);
			drawCanyon(state, field, curve);
			return;

		case kSelectOpen:
			state.mode = kOpenTerrain;
			entry = kContinueOpen;
			break;

		case kContinueOpen:
			if (advanceOpenTerrain(state, field, curve))
				return;

			enterCanyon(state, curve, record);
			entry = kContinueCanyonEntry;
			break;
		}
	}
}

} // namespace FlightCurve
} // namespace CBlood
