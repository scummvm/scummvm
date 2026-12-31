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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef MM_MM2_TIMING_H
#define MM_MM2_TIMING_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {

constexpr uint32 kPitFrequency = 1193182; ///< PC timer input frequency in Hz for converting DOS delays.

/**
 * Return the number of whole game timer ticks in the elapsed milliseconds.
 */
uint64 millisToTimerTicks(uint64 millis);

/**
 * Convert game ticks to microseconds, rounding up to avoid shortening a wait.
 */
uint64 timerTicksToMicros(uint64 ticks);

/**
 * Convert game ticks to milliseconds, rounding up to the next whole millisecond.
 */
uint32 timerTicksToMillis(uint32 ticks);

/**
 * Count from the last whole tick at elapsedMillis and return the first millisecond at or after
 * the target tick.
 */
uint32 timerWaitEnd(uint32 elapsedMillis, uint16 ticks);

/**
 * Return the PC speaker timer divisor for a nonzero frequency in Hz.
 */
uint16 speakerPitDivisor(uint16 frequency);

} // namespace MM2
} // namespace MM

#endif
