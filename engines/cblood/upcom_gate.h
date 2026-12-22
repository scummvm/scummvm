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

#include "common/scummsys.h"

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

AboardResult teleportAboard(
		byte &latch, uint16 current, uint16 target, uint16 &carried, byte *bits, uint bitsSize, uint16 &credit);

bool teleportDown(uint16 planet, uint16 &alienOffset, uint16 &carriedOffset, byte *planets,
		uint planetsSize, byte *bits, uint bitsSize, bool &transferred);

bool recordVisit(
		byte *visits, uint size, uint16 coordinate, uint16 progress, uint16 &scan, uint16 &offset);

Result evaluate(
		uint16 progress, uint16 &alienOffset, uint16 carriedOffset, byte *bits, uint16 &alienState, uint16 &race);

} // namespace UpcomGate
} // namespace CBlood

#endif
