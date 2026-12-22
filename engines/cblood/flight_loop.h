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

#ifndef CBLOOD_FLIGHT_LOOP_H
#define CBLOOD_FLIGHT_LOOP_H

#include "cblood/flight_model.h"

namespace CBlood {
namespace FlightLoop {

enum ProjectionResult {
	kProjected,
	kCollision,
	kFatalCollision
};

inline void drawProjection(FlightModel &model, uint16 updateOffset, uint16 distance) {
	FlightTerrain::Buffers buffers = {model.field, model.overlay, model.depth, 0, 0};
	FlightTerrain::project(buffers, model.records, model.motion, updateOffset, distance);
}

inline uint16 impactDamage(uint16 damage) {
	const byte remaining = (byte)((damage >> 8) - 1);
	return (remaining << 8) | (byte)damage;
}

inline ProjectionResult project(FlightModel &model) {
	FlightState::resetDepth(model.depth);

	FlightState &state = model.motion;
	uint16 updateOffset = state.updateOffset;
	uint16 distance = state.distance - state.speed;

	if ((int16)distance < FlightState::kMinDistance) {
		const uint16 currentCurve = READ_BE_UINT16(model.records + (int16)updateOffset);
		const byte *surface = model.field + FlightState::kSampleBase + (int16)currentCurve;

		if (FlightControl::collides(surface[0], surface[1], state.altitude())) {
			const uint16 damage = impactDamage(model.damage);
			return (int16)damage < 0 ? kFatalCollision : kCollision;
		}

		const uint16 renderOffset = state.renderOffset;
		const uint16 previousOffset = FlightState::previousRecord(renderOffset);
		const uint32 previous = READ_BE_UINT32(model.records + (int16)previousOffset);
		const uint16 curve = ((uint16)(previous >> 16) + FlightState::kCurveStride) & FlightState::kCurveMask;

		byte *record = model.records + (int16)renderOffset;
		WRITE_BE_UINT16(record, curve);
		WRITE_BE_UINT16(record + 2, (uint16)previous);
		model.terrain.loadMotion(state);

		const FlightCurve::GeneratorEntry entries[] = {
			FlightCurve::kContinueOpen, FlightCurve::kContinueCanyonEntry, FlightCurve::kContinueCanyon
		};
		uint16 unusedProgress = 0;
		FlightCurve::generate(model.terrain, entries[model.terrain.mode], model.field + FlightState::kGeneratorBase,
				record, currentCurve, curve, unusedProgress, model.drift);
		model.terrain.storeMotion(state);

		updateOffset = FlightState::nextRecord(updateOffset);
		state.updateOffset = updateOffset;
		distance += FlightState::kSliceStep;
	}

	drawProjection(model, updateOffset, distance);
	return kProjected;
}

inline void applyCollision(FlightModel &model) {
	model.motion.speed = 0;
	model.psg[1] = 0;
	model.damage = impactDamage(model.damage);
}

inline void resumeAfterCollision(FlightModel &model) {
	const uint16 kRestartDistance = 8;
	drawProjection(model, model.motion.updateOffset, kRestartDistance);
}

} // namespace FlightLoop
} // namespace CBlood

#endif
