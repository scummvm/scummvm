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

#include "cblood/flight_control.h"
#include "common/endian.h"

namespace CBlood {
namespace FlightControl {

void steer(byte *records, FlightState &state) {
	const int16 speed = (int16)state.speed;

	if (speed < 1)
		return;

	const uint16 cursor = state.mouseX;
	uint32 delta = (uint32)(cursor - FlightState::kMouseCenterX) << 16;

	if (speed == 1)
		delta = arithmeticShift(delta, 2);

	delta = arithmeticShift(delta, 7);

	uint16 offset = state.updateOffset;
	uint32 accumulated = delta;

	const int kSteeredSlices = 13;
	for (int i = 0; i < kSteeredSlices; ++i) {
		byte *segment = records + (int16)offset;
		WRITE_BE_UINT32(segment, READ_BE_UINT32(segment) + accumulated);
		accumulated += delta;
		offset = FlightState::nextRecord(offset);
	}

	state.lateral += delta * 2;
}

} // namespace FlightControl
} // namespace CBlood
