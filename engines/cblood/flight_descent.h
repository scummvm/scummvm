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
#ifndef CBLOOD_FLIGHT_DESCENT_H
#define CBLOOD_FLIGHT_DESCENT_H

#include "cblood/flight_generator.h"
#include "cblood/flight_terrain.h"

namespace CBlood {
namespace FlightDescent {

inline void projectFrame(byte *field, byte *overlay, byte *depth, byte *records,
		byte *flight, FlightCurve::GeneratorState &generator, const int16 *driftTable) {
	for (int i = 0; i < 256; ++i) WRITE_BE_UINT16(depth + i * 2, 127);
	WRITE_BE_UINT16(flight + 26, READ_BE_UINT16(flight + 30));
	uint16 updateOffset = READ_BE_UINT16(flight);
	uint16 distance = READ_BE_UINT16(flight + 4) - READ_BE_UINT16(flight + 8);
	if (int16(distance) < 2) {
		const uint16 renderOffset = READ_BE_UINT16(flight + 2);
		const uint16 nextOffset = (renderOffset & 0xff00) | byte(renderOffset + 4);
		const uint32 previous = READ_BE_UINT32(records + int16(renderOffset));
		const uint16 curve = (uint16(previous >> 16) + 0x400) & 0x3fff;
		WRITE_BE_UINT16(records + int16(nextOffset), curve);
		WRITE_BE_UINT16(records + int16(nextOffset) + 2, uint16(previous));
		generator.lateral = READ_BE_UINT32(flight + 10);
		generator.altitudeLimit = READ_BE_UINT16(flight + 30);
		uint16 unusedProgress = 0;
		FlightCurve::generate(generator, FlightCurve::kSelectOpen, field + 0x300,
			records + int16(nextOffset), updateOffset, curve, unusedProgress, driftTable);
		WRITE_BE_UINT32(flight + 10, generator.lateral);
		WRITE_BE_UINT16(flight + 30, generator.altitudeLimit);
		updateOffset += 4;
		WRITE_BE_UINT16(flight, updateOffset);
		distance += 50;
	}
	WRITE_BE_UINT16(flight + 2, updateOffset);
	WRITE_BE_UINT16(flight + 4, distance);
	FlightTerrain::Buffers buffers = {field, overlay, depth, 0, 0};
	uint16 renderOffset = updateOffset;
	do {
		FlightTerrain::drawSlice(buffers, records, 0, renderOffset, distance,
			READ_BE_UINT32(flight + 26), 0x400, 128);
		distance += 50;
	} while (distance <= 500);
	WRITE_BE_UINT16(flight + 2, renderOffset);
	WRITE_BE_UINT16(flight + 6, distance);
}

} // namespace FlightDescent
} // namespace CBlood
#endif
