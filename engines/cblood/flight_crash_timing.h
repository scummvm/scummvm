/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
#ifndef CBLOOD_FLIGHT_CRASH_TIMING_H
#define CBLOOD_FLIGHT_CRASH_TIMING_H

#include "cblood/atari_timing.h"
#include "common/scummsys.h"

namespace CBlood {

static const uint32 kCrashFrameCycles[10] = {
	960280, 1918632, 2876212, 3835248, 4792668,
	5766124, 8365720, 10034768, 12084740, 14051564
};

inline uint32 crashFrameMillis(uint32 cycles) {
	return Atari::cycleMillis(cycles);
}

} // namespace CBlood
#endif
