/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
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
