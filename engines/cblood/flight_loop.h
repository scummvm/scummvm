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
#ifndef CBLOOD_FLIGHT_LOOP_H
#define CBLOOD_FLIGHT_LOOP_H

#include "cblood/flight_model.h"

namespace CBlood {
namespace FlightLoop {

enum ProjectionResult { kProjected, kCollision, kFatalCollision };

inline void drawProjection(FlightModel &model, uint16 updateOffset, uint16 distance) {
	WRITE_BE_UINT16(model.flight + 2, updateOffset);
	WRITE_BE_UINT16(model.flight + 4, distance);
	FlightTerrain::Buffers buffers = {model.field, model.overlay, model.depth, 0, 0};
	uint16 renderOffset = updateOffset;
	do {
		FlightTerrain::drawSlice(buffers, model.records, 0, renderOffset, distance,
			READ_BE_UINT32(model.flight + 26), 0x400, 128);
		distance += 50;
	} while (distance <= 500);
	WRITE_BE_UINT16(model.flight + 2, renderOffset);
	WRITE_BE_UINT16(model.flight + 6, distance);
}

inline ProjectionResult project(FlightModel &model) {
	for (int i = 0; i < 256; ++i) WRITE_BE_UINT16(model.depth + i * 2, 127);
	byte *flight = model.flight;
	uint16 updateOffset = READ_BE_UINT16(flight);
	uint16 distance = READ_BE_UINT16(flight + 4) - READ_BE_UINT16(flight + 8);
	if (int16(distance) < 2) {
		const uint16 currentCurve = READ_BE_UINT16(model.records + int16(updateOffset));
		const byte *surface = model.field + 0x400 + int16(currentCurve);
		if (FlightControl::collides(surface[0], surface[1], READ_BE_UINT16(flight + 26))) {
			const uint16 damage = (uint16(byte((model.damage >> 8) - 1)) << 8) | byte(model.damage);
			return int16(damage) < 0 ? kFatalCollision : kCollision;
		}
		const uint16 renderOffset = READ_BE_UINT16(flight + 2);
		const uint16 previousOffset = (renderOffset & 0xff00) | byte(renderOffset - 4);
		const uint32 previous = READ_BE_UINT32(model.records + int16(previousOffset));
		const uint16 curve = (uint16(previous >> 16) + 0x400) & 0x3fff;
		byte *record = model.records + int16(renderOffset);
		WRITE_BE_UINT16(record, curve);
		WRITE_BE_UINT16(record + 2, uint16(previous));
		model.terrain.lateral = READ_BE_UINT32(flight + 10);
		model.terrain.altitudeLimit = READ_BE_UINT16(flight + 30);
		const FlightCurve::GeneratorEntry entries[] = {
			FlightCurve::kContinueOpen, FlightCurve::kContinueCanyonEntry, FlightCurve::kContinueCanyon
		};
		uint16 unusedProgress = 0;
		FlightCurve::generate(model.terrain, entries[model.terrain.mode], model.field + 0x300,
			record, currentCurve, curve, unusedProgress, model.drift);
		WRITE_BE_UINT32(flight + 10, model.terrain.lateral);
		WRITE_BE_UINT16(flight + 30, model.terrain.altitudeLimit);
		updateOffset = (updateOffset & 0xff00) | byte(updateOffset + 4);
		WRITE_BE_UINT16(flight, updateOffset);
		distance += 50;
	}
	drawProjection(model, updateOffset, distance);
	return kProjected;
}

inline void applyCollision(FlightModel &model) {
	WRITE_BE_UINT16(model.flight + 8, 0);
	model.psg[1] = 0;
	model.damage = (uint16(byte((model.damage >> 8) - 1)) << 8) | byte(model.damage);
}

inline void resumeAfterCollision(FlightModel &model) {
	drawProjection(model, READ_BE_UINT16(model.flight), 8);
}

} // namespace FlightLoop
} // namespace CBlood
#endif
