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

#ifndef CBLOOD_NATIVE_CLOCK_H
#define CBLOOD_NATIVE_CLOCK_H

#include "common/endian.h"

namespace CBlood {
namespace NativeClock {

enum {
	kPacketSize = 6,
	kTime = 3,
	kReplyReady = 2,
	kElapsed = 4
};

inline uint16 decodeBcd(byte value) {
	return (uint16)((value >> 4) * 10 + (value & 15));
}

inline byte encodeBcd(uint value) {
	return (byte)((value / 10) * 16 + value % 10);
}

inline bool decodeReply(const byte *clock, byte *state) {
	const uint16 minuteSecond = READ_BE_UINT16(clock + 4);

	if (minuteSecond == READ_BE_UINT16(state))
		return false;

	WRITE_BE_UINT16(state, minuteSecond);
	WRITE_BE_UINT16(state + kReplyReady, 1);
	WRITE_BE_UINT16(state + kElapsed, decodeBcd(clock[3]) * 6000u + decodeBcd(clock[4]) * 100u + decodeBcd(clock[5]));

	return true;
}

inline void encodeTime(uint32 elapsedMillis, byte *time) {
	const uint32 seconds = (elapsedMillis / 1000) % 86400;
	time[0] = encodeBcd(seconds / 3600);
	time[1] = encodeBcd((seconds / 60) % 60);
	time[2] = encodeBcd(seconds % 60);
}

inline bool decodeTime(const byte *time, uint32 &milliseconds) {
	for (int i = 0; i < 3; ++i)
		if ((time[i] & 15) > 9 || (time[i] >> 4) > 9)
			return false;

	const uint hour = decodeBcd(time[0]), minute = decodeBcd(time[1]), second = decodeBcd(time[2]);

	if (hour >= 24 || minute >= 60 || second >= 60)
		return false;

	milliseconds = (hour * 3600 + minute * 60 + second) * 1000;
	return true;
}

} // namespace NativeClock
} // namespace CBlood

#endif
