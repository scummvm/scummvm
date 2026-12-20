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

const Room kScene2070 = {kGabbo, 1280, 720, 9, "RESOURCE.B07", 2, 0, 0};

void RunawayEngine::drawGabbo() {
	// Each camera angle has its own pair of actor tracks.
	if (_animation == 3 || _animation == 5) {
		drawAnimation(_animation, _frame);
		drawAnimation(_animation + 1, _animation == 3 ? 33 : 0);
	} else {
		drawAnimation(7, _animation == 7 ? _frame : 0);
		drawAnimation(8, _npcFrame + (_npcFrame == 33 && _speaking && _npc ? mouthFrame() : 0));
	}
}

void RunawayEngine::talkToGabbo() {
	walkTo(127, 587, 7);
	animate(15, 0, 29, 16);
	enter(kGabbo, Common::Point(), 0);
	animate(7, 117, 124);
	say(50, 0);
	while (running() && _npcFrame < 33 && !poll(false))
		tick();
	_npcFrame = 33;
	if (!_state.flags[kMetGabbo] || !_random.getRandomNumber(3)) {
		say(50, 1, true);
		say(50, 2);
		say(50, 3, true);
		say(50, 5, true);
		say(50, 6);
	} else {
		say(50, 7, true);
	}
	const uint angle = _random.getRandomNumber(1);
	if (running() && !loadBackground(kScene2070, angle)) {
		fail("Cannot load Gabbo's room");
		return;
	}
	animate(3 + 2 * angle, 91, 116);
	enter(kCorridor, Common::Point(127, 587), 3);
	animate(17, 0, 13, 18);
	if (!_state.flags[kMetGabbo])
		say(0, 0);
	_state.flags[kMetGabbo] = 1;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
