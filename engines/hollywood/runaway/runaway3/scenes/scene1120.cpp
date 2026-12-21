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

#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

const Room kScene1120 = {kCrack, 1280, 720, 3, "RESOURCE.A12", 0, 1, 0};

void RunawayEngine::crackAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	if (spot == 1 || spot == 4) {
		enterGallery();
	} else if (item && spot == 2) {
		say(5, _random.getRandomBit());
	} else if (item || verb != kLook) {
		refuse();
	} else if (spot == 2) {
		byte &seen = flags[kSeenCrack];
		const uint variant = seen < 3 ? seen++ : _random.getRandomNumber(2);
		playMovie("DATAVA04.000", 53, lineId(2, variant), 30, 61);
	} else {
		playMovie("DATAVA04.000", 1, lineId(4, flags[kReadNote] && _random.getRandomBit()), 25, 51);
		flags[kReadNote] = 1;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
