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

#ifndef CBLOOD_FLIGHT_DESCENT_H
#define CBLOOD_FLIGHT_DESCENT_H

#include "cblood/flight_generator.h"
#include "cblood/flight_terrain.h"

namespace CBlood {
namespace FlightDescent {

inline void projectFrame(byte *field, byte *overlay, byte *depth, byte *records, FlightState &state,
		FlightCurve::GeneratorState &generator, const int16 *driftTable) {
	FlightState::resetDepth(depth);

	state.setAltitude(state.altitudeLimit());
	uint16 updateOffset = state.updateOffset;
	uint16 distance = state.distance - state.speed;

	if ((int16)distance < FlightState::kMinDistance) {
		const uint16 renderOffset = state.renderOffset;
		const uint16 nextOffset = FlightState::nextRecord(renderOffset);
		const uint32 previous = READ_BE_UINT32(records + (int16)renderOffset);
		const uint16 curve = ((uint16)(previous >> 16) + FlightState::kCurveStride) & FlightState::kCurveMask;
		byte *next = records + (int16)nextOffset;
		WRITE_BE_UINT16(next, curve);
		WRITE_BE_UINT16(next + 2, (uint16)previous);

		uint16 unusedProgress = 0;
		generator.loadMotion(state);
		FlightCurve::generate(generator, FlightCurve::kSelectOpen, field + FlightState::kGeneratorBase,
				next, updateOffset, curve, unusedProgress, driftTable);
		generator.storeMotion(state);

		updateOffset += FlightState::kRecordSize;
		state.updateOffset = updateOffset;
		distance += FlightState::kSliceStep;
	}

	FlightTerrain::Buffers buffers = {field, overlay, depth, 0, 0};
	FlightTerrain::project(buffers, records, state, updateOffset, distance);
}

} // namespace FlightDescent
} // namespace CBlood

#endif
