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

typedef void (*PassHook)(const Buffers &, const Cursor &, void *);

Cursor drawSides(Buffers &buffers, uint16 distance, uint16 lateral, uint32 altitude, int sampleCenter,
		int depthCenter, PassHook firstPass = nullptr, void *context = nullptr);

Cursor drawSlice(Buffers &buffers, const byte *records, int recordOrigin, uint16 &renderOffset,
		uint16 distance, uint32 altitude, int sampleBase, int depthCenter);

void project(Buffers &buffers, const byte *records, FlightState &state, uint16 offset, uint16 distance);

} // namespace FlightTerrain
} // namespace CBlood

#endif
