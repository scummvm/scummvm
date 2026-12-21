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

#include "hollywood/runaway/runaway1/presentation.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

const Room kScene6020 = {kAlley, 2048, 720, 25, "RESOURCE.D02", 0, 1, 3};

void RunawayEngine::playAlleyEnding() {
	enter(kAlley, Common::Point(1084, 640), 7);
	if (!running())
		return;
	_animation = 18;
	_frame = 26;
	say(0, 20, true);
	say(0, 21);
	say(0, 22, true);
	// Jonah's last line and footsteps carry on over black.
	animate(18, 45, 51);
	animate(18, 52, 75, -1, lineId(0, 23));
}

void RunawayEngine::drawAlley() {
	if (_animation == 18 && _frame >= 49) {
		_screen.clear(0);
		return;
	}
	drawAnimation(7, 0);
	drawAnimation(6, (_time / kFrameTime) % 48);
	if (_animation == 18) {
		drawAnimation(18, _frame + (_npc && _speaking ? mouthFrame() : 0));
		drawPlayer();
	} else {
		drawActor();
	}
	drawAnimation(4, 0);
	drawAnimation(5, 0);
	if (_animation == 18 && _frame >= 45)
		dimRunawaySurface(*_screen.surfacePtr(), 49 - _frame, 4);
}

void RunawayEngine::alleyAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (item == kAlleyFunnel)
			inventoryLine(51, _random.getRandomBit());
		else if (spot == 7)
			say(28, 0);
		else
			refuse();
		return;
	}

	switch (spot) {
	case 1:
		say(look ? 2 : 1, 0);
		break;
	case 2:
		if (look) {
			say(5, 0);
		} else {
			walkTo(2047, 460, 1);
			enter(kLadder, Common::Point(751, 1351), 7);
			walkTo(650, 1288, 7);
		}
		break;
	case 3:
		say(look ? 8 : 7, 0);
		break;
	case 4:
		if (look) {
			say(11, _random.getRandomNumber(2));
		} else {
			say(10, flags[kTriedAvenue] ? _random.getRandomNumber(2) : 0);
			flags[kTriedAvenue] = 1;
		}
		break;
	case 5:
		if (look || !flags[kTriedDoors]) {
			if (!look)
				walkTo(1481, 492, 7);
			if (!flags[kSeenDoors] || look) {
				say(15, flags[kSeenDoors] ? _random.getRandomBit() : 0);
				flags[kSeenDoors] = 1;
			}
			if (!look) {
				animate(9, 0, 23);
				say(13, 0);
				flags[kTriedDoors] = 1;
			}
		} else {
			say(13, 1 + _random.getRandomBit());
		}
		break;
	case 6:
		if (look) {
			say(20, 0);
		} else if (flags[kSewer]) {
			say(21, 1);
		} else {
			walkTo(1725, 579, 3);
			say(21, 0);
			animate(11, 0, 36, 10);
			say(20, 1);
			say(20, 2);
			flags[kSewer] = 1;
		}
		break;
	case 7:
		if (look) {
			say(26, flags[kDumpster] ? 1 + _random.getRandomBit() : 0);
		} else if (flags[kDumpster]) {
			say(27, 2);
		} else {
			walkTo(941, 424, 1);
			animate(13, 0, 14, 12);
			_animation = 13;
			_companion = 12;
			_frame = 14;
			say(27, 0);
			animate(13, 33, 37, 12);
			take(kSpray, lineId(27, 1));
			animate(13, 13, 1, 12);
			flags[kDumpster] = 1;
		}
		break;
	case 8:
		if (look) {
			say(29, 0);
			if (!flags[kPosters]) {
				say(29, 1);
				say(29, 2);
				flags[kPosters] = 1;
			}
		} else {
			refuse();
		}
		break;
	case 9:
		if (look) {
			say(41, 0);
			if (!flags[kAlleyWindow])
				say(41, 1);
			say(41, 2);
			if (!flags[kAlleyWindow])
				say(41, 3);
			flags[kAlleyWindow] = 1;
		} else {
			say(42, flags[kTriedAlleyWindow]);
			flags[kTriedAlleyWindow] = 1;
		}
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
