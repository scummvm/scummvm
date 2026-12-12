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
#ifndef CBLOOD_FLIGHT_INPUT_H
#define CBLOOD_FLIGHT_INPUT_H

#include "cblood/flight_control.h"

namespace CBlood {
namespace FlightControl {

inline void applyPacket(byte *flight, const byte *packet, uint16 priorData,
		byte *psg, byte &exposureToggle, uint16 &warning) {
	const uint16 packetWord = (priorData & 0xff00) | packet[0];
	const byte held = (packet[0] | flight[21]) & ~(packetWord >> 1);
	flight[21] = held;
	uint16 candidate = READ_BE_UINT16(flight + 8);
	if (held & 5) {
		uint16 delay = READ_BE_UINT16(flight + 38) - 1;
		if (int16(delay) < 0) {
			delay = 0;
			if (held & 1) ++candidate;
			if (held & 4) --candidate;
			if (candidate <= 22) WRITE_BE_UINT16(flight + 8, candidate);
		}
		WRITE_BE_UINT16(flight + 38, delay);
	}
	psg[1] = byte(candidate) <= 7 ? byte(candidate) : 7;
	psg[3] = ~byte(candidate);
	WRITE_BE_UINT32(flight + 22, READ_BE_UINT32(packet + 1));
	const uint16 mouseY = READ_BE_UINT16(flight + 24);
	uint32 height = READ_BE_UINT32(flight + 26) + arithmeticShift(uint32(uint16(56 - mouseY)) << 16, 3);
	const uint32 maximum = READ_BE_UINT32(flight + 30), minimum = READ_BE_UINT32(flight + 34);
	if (int32(height) > int32(maximum)) height = maximum;
	if (int32(height) < int32(minimum)) height = minimum;
	height += 0x30000;
	WRITE_BE_UINT32(flight + 26, height);
	psg[5] = 0;
	if (uint16(height >> 16) >= READ_BE_UINT16(flight + 40)) {
		const bool old = exposureToggle & 1;
		exposureToggle ^= 1;
		if (!old) {
			uint16 exposure = READ_BE_UINT16(flight + 44) + 1;
			psg[5] = 8;
			if (exposure > 8) { warning = 1; exposure = 0; }
			WRITE_BE_UINT16(flight + 44, exposure);
		}
	}
}

} // namespace FlightControl
} // namespace CBlood
#endif
