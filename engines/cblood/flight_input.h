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

#ifndef CBLOOD_FLIGHT_INPUT_H
#define CBLOOD_FLIGHT_INPUT_H

#include "cblood/flight_control.h"

namespace CBlood {
namespace FlightControl {

enum ButtonEvent {
	kAccelerate = 1,
	kAccelerateUp = 2,
	kBrake = 4,
	kBrakeUp = 8
};

inline uint16 adjustSpeed(FlightState &state, byte held) {
	uint16 candidate = state.speed;
	if (!(held & (kAccelerate | kBrake)))
		return candidate;

	uint16 delay = state.speedDelay - 1;
	if ((int16)delay < 0) {
		delay = 0;
		if (held & kAccelerate)
			++candidate;
		if (held & kBrake)
			--candidate;

		if (candidate <= FlightState::kMaxSpeed)
			state.speed = candidate;
	}

	state.speedDelay = delay;
	return candidate;
}

inline void adjustHeight(FlightState &state) {
	const uint32 kLift = 3u << 16;
	const uint32 delta = (uint32)(FlightState::kMouseCenterY - state.mouseY) << 16;
	uint32 height = state.height + arithmeticShift(delta, 3);

	if ((int32)height > (int32)state.maximum)
		height = state.maximum;

	if ((int32)height < (int32)state.minimum)
		height = state.minimum;

	state.height = height + kLift;
}

inline void applyPacket(
		FlightState &state, const byte *packet, uint16 priorData, byte *psg, byte &exposureToggle, uint16 &warning) {
	const uint16 packetWord = (priorData & 0xff00) | packet[0];
	const byte held = (packet[0] | state.buttons) & ~(packetWord >> 1);
	state.buttons = held;

	const byte kMaxTone = 7;
	const byte tone = (byte)adjustSpeed(state, held);
	psg[1] = tone <= kMaxTone ? tone : kMaxTone;
	psg[3] = ~tone;

	state.mouseX = READ_BE_UINT16(packet + 1);
	state.mouseY = READ_BE_UINT16(packet + 3);
	adjustHeight(state);

	psg[5] = 0;
	if (state.altitude() < state.dangerHeight)
		return;

	const bool skip = exposureToggle & 1;
	exposureToggle ^= 1;
	if (skip)
		return;

	const uint16 kWarningLimit = 8;
	const byte kWarningTone = 8;
	uint16 exposure = state.exposure + 1;
	psg[5] = kWarningTone;
	if (exposure > kWarningLimit) {
		warning = 1;
		exposure = 0;
	}

	state.exposure = exposure;
}

} // namespace FlightControl
} // namespace CBlood

#endif
