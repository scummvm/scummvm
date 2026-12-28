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

const Room kScene2130 = {kBars, 1280, 720, 6, "RESOURCE.B13", 0, 1, 0};

void RunawayEngine::drawBars() {
	const uint frame = _animation == 4 ? _frame : 12 + (_speaking && !_npc ? mouthFrame() : 0);
	drawAnimation(4, frame);
	if (_animation == 4 && _frame >= 82 && _frame <= 119)
		drawAnimation(5, _frame);
	else if (_state.flags[kAttachedShackles])
		drawAnimation(5, 119);
}

void RunawayEngine::barsAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (spot == 2 && item == kShackles) {
			say(5, 0);
			animate(4, 82, 119);
			flags[kAttachedShackles] = 1;
			removeItem(kShackles);
			speak(1006000);
		} else if (spot == 3 && item == kIronBar) {
			say(8, 0);
			playMovie("DATAVB21.000");
			enterGrille();
		} else if (spot == 2 || spot == 3) {
			switch (item) {
			case kMachete: say(9, 0); break;
			case kForceps: say(10, 0); break;
			case kWeight: say(11, 1); break;
			case kIronBar: say(12, 0); break;
			default: speak(1012000 + 10 * _random.getRandomNumber(3)); break;
			}
		} else if (spot == 5 && (item == kKey || item == kForceps || item == kIronBar || item == kMachete)) {
			say(19, 0);
		} else if (spot == 5) {
			speak(1012000 + 10 * _random.getRandomNumber(3));
		} else if (spot == 4) {
			speak(1017000);
		} else if (spot == 1) {
			say(13, 0);
		} else {
			refuse();
		}
		return;
	}
	switch (spot) {
	case 1:
		if (look) {
			say(2, _random.getRandomBit());
		} else {
			animate(4, 221, 232);
			enterKurgan(true);
		}
		break;
	case 2:
		if (!look)
			animate(4, 191, 219);
		say(look ? 3 : 4, _random.getRandomBit());
		break;
	case 3: say(look ? 6 : 7, look ? _random.getRandomBit() : 0); break;
	case 4: say(look ? 15 : 14, _random.getRandomBit()); break;
	case 5:
		if (look)
			say(17, flags[kSeenBarLock] ? 2 : 0);
		animate(4, 43, 80);
		if (!flags[kSeenBarLock])
			say(17, 1);
		else if (!look)
			say(18, 0);
		flags[kSeenBarLock] = 1;
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
