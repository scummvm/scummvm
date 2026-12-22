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

#ifndef CBLOOD_UPCOM_GATE_H
#define CBLOOD_UPCOM_GATE_H

#include "cblood/input.h"
#include "cblood/upcom_data.h"

namespace CBlood {
namespace UpcomGate {

enum Result {
	kRestore,
	kLanding,
	kRejected,
	kCommunicate
};

enum AboardResult {
	kAboardNoClick,
	kAboardRejected,
	kAboardAccepted,
	kAboardInvalid
};

inline AboardResult teleportAboard(
		byte &latch, uint16 current, uint16 target, uint16 &carried, byte *bits, uint bitsSize, uint16 &credit) {
	const bool clicked = (latch & kHandLeft) != 0;
	latch &= ~kHandLeft;

	if (!clicked)
		return kAboardNoClick;

	if ((int16)target < 0 || (int16)current < 0 || (int16)carried >= 0)
		return kAboardRejected;

	Dialogue::Flags flags(bits, bitsSize);
	if (!flags.assign(Alien::flagBit(current, Alien::kAtTarget), false))
		return kAboardInvalid;

	const uint16 kOneHour = 6000;
	carried = current;
	credit = flags.test(Dialogue::kGrantsExtraHour) ? kOneHour : 0;
	return kAboardAccepted;
}

inline bool teleportDown(uint16 planet, uint16 &alienOffset, uint16 &carriedOffset, byte *planets,
		uint planetsSize, byte *bits, uint bitsSize, bool &transferred) {
	transferred = false;

	if ((int16)carriedOffset < 0 || (int16)alienOffset >= 0)
		return true;

	if (carriedOffset % Alien::kRecordSize || (uint)carriedOffset + Alien::kRecordSize > planetsSize)
		return false;

	Dialogue::Flags flags(bits, bitsSize);
	AlienTable aliens(planets);
	const bool atTarget = aliens.target(carriedOffset) == planet;

	if (!flags.assign(Alien::flagBit(carriedOffset, Alien::kAtTarget), atTarget))
		return false;

	aliens.moveTo(carriedOffset, planet);
	alienOffset = carriedOffset;
	carriedOffset = Alien::kNone;
	transferred = true;

	return true;
}

inline bool recordVisit(
		byte *visits, uint size, uint16 coordinate, uint16 progress, uint16 &scan, uint16 &offset) {
	if ((int16)progress < 0 || (int16)scan >= 0)
		return true;

	if ((int16)offset < 0 || (uint)offset + 1 >= size)
		return false;

	WRITE_BE_UINT16(visits + (int16)offset, coordinate);
	const uint16 next = (offset & 0xff00) | (byte)(offset + 2);
	scan = offset = next;

	return true;
}

inline Result evaluate(
		uint16 progress, uint16 &alienOffset, uint16 carriedOffset, byte *bits, uint16 &alienState, uint16 &race) {
	if ((int16)progress < 0)
		return kRestore;

	if ((int16)alienOffset < 0)
		return kLanding;

	if (alienOffset == carriedOffset) {
		alienOffset = Alien::kNone;
		return kLanding;
	}

	Dialogue::Flags flags(bits, Dialogue::kEndingTransfer / 8 + 1);
	if (!flags.resetSession())
		return kRejected;

	const uint required = Alien::mask(Alien::kAlive) | Alien::mask(Alien::kPresent);
	if (!flags.readAlien(alienOffset, alienState) || (alienState & required) != required)
		return kRejected;

	const uint index = Alien::index(alienOffset);
	flags.assign(Dialogue::kFirstSpeaker + index % Alien::kPerRace, true);
	race = Alien::race(alienOffset);
	return kCommunicate;
}

} // namespace UpcomGate
} // namespace CBlood

#endif
