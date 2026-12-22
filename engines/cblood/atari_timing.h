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

#ifndef CBLOOD_ATARI_TIMING_H
#define CBLOOD_ATARI_TIMING_H

#include "common/scummsys.h"

namespace CBlood {
namespace Atari {

static const uint32 kClockHz = 8021247;
static const uint32 kFrameCycles = 160256;

inline uint32 cycleMillis(uint32 cycles) {
	return ((uint64)cycles * 1000 + kClockHz - 1) / kClockHz;
}

inline uint32 elapsedFrames(uint32 millis) {
	return (uint64)millis * kClockHz / (kFrameCycles * 1000);
}

} // namespace Atari
} // namespace CBlood

#endif
