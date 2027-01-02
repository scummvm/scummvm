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

#ifndef CBLOOD_FLIGHT_SCENERY_H
#define CBLOOD_FLIGHT_SCENERY_H

#include "common/scummsys.h"

namespace CBlood {

struct FlightModel;
struct FlightState;

namespace FlightScenery {

bool prepareEntry(const byte *field, const byte *records, FlightState &state, byte *depth);

bool stepApproach(
		byte *screen, byte *overlay, const byte *field, const byte *records, FlightState &state, byte *depth);

void buildRows(const byte *field, const byte *records, FlightState &state, const byte *spans, byte *spanState,
		byte *rows, uint16 &seed);

void drawBands(
		byte *screen, byte *workspace, byte *thresholds, uint32 altitude, uint16 distance, uint16 baselineHeight);

void clearAboveDepth(byte *screen, const byte *depth);

struct Wipe {
	int row = 0;
	byte spans[40] = {};
	byte spanState[6] = {};
	byte rows[0x3300] = {};
	byte workspace[0x720] = {};
	byte thresholds[26] = {};

	void begin(FlightState &state);
	bool step(byte *screen, FlightModel &model);
};

} // namespace FlightScenery
} // namespace CBlood

#endif
