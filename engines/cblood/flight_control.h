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
 */
#ifndef CBLOOD_FLIGHT_CONTROL_H
#define CBLOOD_FLIGHT_CONTROL_H

#include "common/endian.h"

namespace CBlood {
namespace FlightControl {

inline uint32 arithmeticShift(uint32 value, unsigned count) {
	return (value >> count) | ((value & 0x80000000u) ? (~uint32(0) << (32 - count)) : 0);
}

inline void steer(byte *records, byte *flight) {
	const int16 speed = int16(READ_BE_UINT16(flight + 8));
	if (speed < 1) return;
	const uint16 cursor = READ_BE_UINT16(flight + 0x16);
	uint32 delta = uint32(uint16(cursor - 110)) << 16;
	if (speed == 1) delta = arithmeticShift(delta, 2);
	delta = arithmeticShift(delta, 7);
	uint16 offset = READ_BE_UINT16(flight);
	uint32 accumulated = delta;
	for (int i = 0; i < 13; ++i) {
		byte *segment = records + int16(offset);
		WRITE_BE_UINT32(segment, READ_BE_UINT32(segment) + accumulated);
		accumulated += delta;
		offset = (offset & 0xff00) | byte(offset + 4);
	}
	WRITE_BE_UINT32(flight + 10, READ_BE_UINT32(flight + 10) + delta * 2);
}

inline bool collides(byte leftHeight, byte rightHeight, uint16 altitude) {
	return altitude < (uint16(leftHeight) + uint16(rightHeight)) / 2 + 1;
}

} // namespace FlightControl
} // namespace CBlood
#endif
