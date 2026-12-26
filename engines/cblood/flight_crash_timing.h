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
