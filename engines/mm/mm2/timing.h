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
 */

#ifndef MM_MM2_TIMING_H
#define MM_MM2_TIMING_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {

inline uint32 timerTicksToMicros(uint32 ticks) {
	return uint32(((uint64)ticks * 1024 * 1000000 + 1193181) / 1193182);
}

inline uint32 timerTicksToMillis(uint32 ticks) {
	return uint32(((uint64)ticks * 1024 * 1000 + 1193181) / 1193182);
}

inline uint16 speakerPitDivisor(uint16 frequency) {
	if (!frequency)
		return 0;
	const uint32 divisor = 1193182 / frequency;
	return divisor > 0xffff ? 0 : uint16(divisor);
}

} // namespace MM2
} // namespace MM

#endif
