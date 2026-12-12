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
#ifndef CBLOOD_FLIGHT_GENERATOR_H
#define CBLOOD_FLIGHT_GENERATOR_H

#include "cblood/flight_curve.h"
#include "common/endian.h"

namespace CBlood {
namespace FlightCurve {

enum GeneratorMode { kOpenTerrain, kCanyonEntry, kCanyonSection };
enum GeneratorEntry { kEnterCanyon, kContinueCanyonEntry, kInitCanyon,
	kContinueCanyon, kSelectOpen, kContinueOpen };

struct GeneratorState {
	uint16 seed, progress, previousCurve;
	uint16 target, entryStep, width;
	uint16 remaining, driftDelay, driftDelta, center, driftIndex;
	uint16 altitudeLimit;
	uint32 lateral;
	GeneratorMode mode;
	Variation selected[5];
};

inline void clamp(byte *base) {
	for (int i = 0; i < 512; ++i)
		if (base[i] <= 28) base[i] = 28;
}

inline void enterCanyon(GeneratorState &state, uint16 &curve, byte *record) {
	state.mode = kCanyonEntry;
	state.width = 112;
	curve = (curve & 0x3c00) + 0x200;
	WRITE_BE_UINT16(record, curve);
	state.target = curve;
}

inline void initCanyon(GeneratorState &state) {
	state.altitudeLimit = 240;
	state.lateral = 0;
	state.mode = kCanyonSection;
	state.remaining = 128;
	state.center = 256;
	state.driftDelay = 7;
	state.driftIndex = 6;
	state.driftDelta = 0;
}

inline void generate(GeneratorState &state, GeneratorEntry entry, byte *field,
		byte *record, uint16 current, uint16 curve, uint16 &externalProgress,
		const int16 *driftTable) {
	for (;;) {
		if (entry == kEnterCanyon) {
			externalProgress &= 0x7fff;
			state.entryStep = current;
			enterCanyon(state, curve, record);
			entry = kContinueCanyonEntry;
		}
		if (entry == kContinueCanyonEntry) {
			const uint16 width = state.width;
			if (width > 32) {
				byte *base = field + 0x100 + (curve & 0x3c00);
				memset(base + 0x120, 0xf0, 449);
				Endpoints end = {0xffff, 0xf0};
				end = subdivide(base + 0x100, state.selected[4], state.seed, 2, 1, 16, end);
				end = subdivide(base + 0x2e0, state.selected[4], state.seed, 2, 1, 16, end);
				memset(base + 0x201 - width, 28, 2 * width + 1);
				end = subdivide(base + 0x200 - width, state.selected[4], state.seed, 2, 1, 16, end);
				state.width = width - 8;
				subdivide(base + 0x200 + width, state.selected[4], state.seed, 2, 1, 16, end);
				clamp(base + 0x100);
				return;
			}
			if (int16(state.entryStep) < 0) entry = kSelectOpen;
			else {
				uint16 difference = state.target - current;
				if (int16(difference) < 0) difference = uint16(-difference);
				if (difference <= 72) entry = kInitCanyon;
				else { enterCanyon(state, curve, record); continue; }
			}
		}
		if (entry == kInitCanyon) { initCanyon(state); entry = kContinueCanyon; }
		if (entry == kContinueCanyon) {
			curve &= 0x3c00;
			state.remaining--;
			if (int16(state.remaining) < 0) { entry = kSelectOpen; continue; }
			uint16 delay = --state.driftDelay;
			uint16 center = state.center, delta = state.driftDelta, index = state.driftIndex;
			if (int16(delay) < 0) {
				delta = driftTable[index / 2];
				center += delta;
				index = (index + 2) & 31;
				if (index == 0 || index == 16) delay = nextCurveRandom(state.seed) & 31;
			} else {
				center += delta;
				if (int16(center) < 0) { center += 2; index = 16; delay = 0; }
				else if (int16(center) >= 640) { center -= 2; index = 0; delay = 0; }
			}
			state.driftDelay = delay; state.driftDelta = delta; state.center = center; state.driftIndex = index;
			byte *base = field + 0x100 + (curve & 0x3c00) + int16(center) + 128;
			memset(base + 32, 255, 193);
			Endpoints end = {0, 0};
			end = subdivide(base, state.selected[4], state.seed, 3, 1, 16, end);
			end = subdivide(base + 224, state.selected[4], state.seed, 3, 1, 16, end);
			base[128] = 0;
			base[144] = byte(nextCurveRandom(state.seed));
			base[112] = byte(nextCurveRandom(state.seed));
			subdivide(base + 96, state.selected[4], state.seed, 3, 4, 8, end);
			clamp(base);
			return;
		}
		if (entry == kSelectOpen) { state.mode = kOpenTerrain; entry = kContinueOpen; }
		if (entry == kContinueOpen) {
			const int lateral = int8(state.lateral >> 16);
			const int step = 64 - (lateral < 0 ? -lateral : lateral);
			state.progress = uint16(state.progress + step * 4);
			if (int16(state.progress) < 0) {
				state.progress &= 0x7fff;
				state.entryStep = uint16(step);
				enterCanyon(state, curve, record);
				entry = kContinueCanyonEntry;
				continue;
			}
			const unsigned index = ((state.progress << 5) | (state.progress >> 11)) & 12;
			byte *base = field + int16(curve) + (nextCurveRandom(state.seed) & 63);
			state.previousCurve = curve;
			Endpoints end = {0, 0};
			seedCurve(base, state.selected[index / 4], state.seed, end);
			clamp(base);
			return;
		}
	}
}

} // namespace FlightCurve
} // namespace CBlood
#endif
