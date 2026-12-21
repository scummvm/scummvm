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

const Room kScene6030 = {kLadder, 1280, 1352, 22, "RESOURCE.D03", 0, 1, 3};

void RunawayEngine::drawLadder() {
	drawAnimation(5, (_time / kFrameTime) % 12);
	drawActor();
	drawAnimation(4, 0, true);
}

void RunawayEngine::ladderAction(byte spot, Verb verb, byte item) {
	const bool look = verb == kLook;
	if (item == kAlleyFunnel) {
		inventoryLine(51, _random.getRandomBit());
		return;
	}
	if (item) {
		refuse();
		return;
	}

	switch (spot) {
	case 1:
		if (look) {
			say(2, 0);
		} else {
			walkTo(800, 1351, 4);
			enter(kAlley, Common::Point(2047, 460), 5);
			walkTo(1740, 565, 5);
		}
		break;
	case 2:
		if (look) {
			say(6, 0);
		} else {
			walkTo(752, 1154, 1);
			animate(6, 0, 44);
			_music.stop();
			playMovie("DATAVD02.000");
			startSession();
		}
		break;
	case 3:
		say(look ? 9 : 10, 0);
		break;
	case 4:
		say(look ? 13 : 14, look ? _random.getRandomBit() : 0);
		break;
	case 5:
		if (look) {
			say(16, _random.getRandomBit());
		} else if (_random.getRandomBit()) {
			say(17, 0);
		} else {
			say(17, 1);
			say(17, 2);
		}
		break;
	case 6:
		say(look ? 19 : 20, _random.getRandomBit());
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
