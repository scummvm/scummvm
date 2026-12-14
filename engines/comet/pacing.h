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

#ifndef COMET_PACING_H
#define COMET_PACING_H

#include "common/scummsys.h"
#include "common/util.h"

namespace Comet {

// PC timer interrupt (about 60 a second) and VGA mode 13h retrace (70.086 a second)
const uint32 kTimerClockHz = 1193182;
const uint32 kTimerDivisor = 19886;
const uint32 kRetraceMilliHz = 70086;

inline int pacingDefaultGameSpeed(bool floppy) {
	return floppy ? 13 : 8;
}

inline uint32 pacingTimerMillis(uint32 interrupts) {
	return (uint32)(((uint64)interrupts * kTimerDivisor * 1000 + kTimerClockHz / 2) / kTimerClockHz);
}

inline uint32 pacingRetraceMillis(uint32 retraces) {
	return (uint32)(((uint64)retraces * 1000000 + kRetraceMilliHz / 2) / kRetraceMilliHz);
}

// One wait at slider speed 0..15. The floppy's table holds the retraces its frame rate
// regulation settles to on a fast machine.
inline uint32 pacingWaitMillis(bool floppy, int speed, int waits = 1) {
	static const uint8 kFloppyRetraces[16] = { 37, 25, 18, 15, 12, 11, 10, 9, 8, 7, 7, 6, 6, 5, 5, 5 };
	speed = CLIP(speed, 0, 15);
	if (floppy)
		return pacingRetraceMillis(waits * kFloppyRetraces[speed]);
	return pacingTimerMillis(waits * (35 / (speed + 8)));
}

// The CD waits twice in a game tick, the floppy once. A cut-scene frame waits once in both.
inline uint32 pacingTickMillis(bool floppy, int speed) {
	return pacingWaitMillis(floppy, speed, floppy ? 1 : 2);
}

// First retrace after 'now', counting retraces from 'base'
inline uint32 pacingNextRetraceMillis(uint32 now, uint32 base) {
	const uint64 k = (uint64)(now - base) * kRetraceMilliHz / 1000000 + 1;
	return base + (uint32)((k * 1000000 + kRetraceMilliHz - 1) / kRetraceMilliHz);
}

} // End of namespace Comet

#endif
