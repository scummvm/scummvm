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

#ifndef CBLOOD_FLIGHT_GENERATOR_H
#define CBLOOD_FLIGHT_GENERATOR_H

#include "cblood/flight_curve.h"
#include "cblood/flight_state.h"

namespace CBlood {
namespace FlightCurve {

enum {
	kSliceMask = 0x3c00,
	kSliceInset = 0x100,
	kSliceCenter = 0x200,
	kCurveSize = 512,
	kFloorHeight = 28,
	kWallWidth = 32,
	kEntryHeight = 240,
	kEntryWidth = 112,
	kMinEntryWidth = 32,
	kEntryNarrowing = 8,
	kEntryTolerance = 72,
	kCanyonWidth = 256,
	kCanyonCenter = kCanyonWidth / 2,
	kCanyonSections = 128,
	kCanyonVariation = 4,
	kDriftLimit = 640,
	kDriftHalf = 16,
	kDriftMask = 2 * kDriftHalf - 1,
	kOpenStep = 64,
	kProgressMask = 0x7fff
};

enum GeneratorMode {
	kOpenTerrain,
	kCanyonEntry,
	kCanyonSection
};

enum GeneratorEntry {
	kEnterCanyon,
	kContinueCanyonEntry,
	kInitCanyon,
	kContinueCanyon,
	kSelectOpen,
	kContinueOpen
};

struct GeneratorState {
	uint16 seed, progress, previousCurve;
	uint16 target, entryStep, width;
	uint16 remaining, driftDelay, driftDelta, center, driftIndex;
	uint16 altitudeLimit;
	uint32 lateral;
	GeneratorMode mode;
	Variation selected[kCanyonVariation + 1];

	void loadMotion(const FlightState &state) {
		lateral = state.lateral;
		altitudeLimit = state.altitudeLimit();
	}

	void storeMotion(FlightState &state) const {
		state.lateral = lateral;
		state.setAltitudeLimit(altitudeLimit);
	}
};

void generate(GeneratorState &state, GeneratorEntry entry, byte *field, byte *record, uint16 current,
		uint16 curve, uint16 &externalProgress, const int16 *driftTable);

} // namespace FlightCurve
} // namespace CBlood

#endif
