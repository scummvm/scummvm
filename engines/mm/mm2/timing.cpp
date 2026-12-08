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

#include "mm/mm2/timing.h"

namespace MM {
namespace MM2 {

static const uint32 kTimerDivisor = 1024;

uint64 timerTicksToMicros(uint64 ticks) {
	return (ticks * kTimerDivisor * 1000000 + kPitFrequency - 1) / kPitFrequency;
}

uint32 timerTicksToMillis(uint32 ticks) {
	return uint32((uint64(ticks) * kTimerDivisor * 1000 + kPitFrequency - 1) / kPitFrequency);
}

uint64 millisToTimerTicks(uint32 millis) {
	return uint64(millis) * kPitFrequency / (kTimerDivisor * 1000);
}

uint32 timerWaitEnd(uint32 elapsedMillis, uint16 ticks) {
	const uint64 deadline = timerTicksToMicros(millisToTimerTicks(elapsedMillis) + ticks);
	return uint32((deadline + 999) / 1000);
}

uint16 speakerPitDivisor(uint16 frequency) {
	return uint16(kPitFrequency / frequency);
}

} // namespace MM2
} // namespace MM
