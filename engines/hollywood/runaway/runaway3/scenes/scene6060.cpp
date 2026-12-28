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

const Room kScene6060 = {kGoldenChicken, 1280, 720, 9, "RESOURCE.D06", 0, 1, 3};

void RunawayEngine::enterBar() {
	enter(kGoldenChicken, Common::Point(694, 719), 3);
	animate(4, 14, 35);
	if (!_state.flags[kVisitedBar]) {
		say(0, 0);
		_state.flags[kVisitedBar] = 1;
	}
}

void RunawayEngine::drawBar() {
	const bool swapped = _state.flags[kTestedRubble] == 2;
	uint sleeper = (swapped ? 200 : 0) + _npcFrame;
	if (_animation == 4 && _frame >= 55 && _frame <= 172)
		sleeper = MIN<uint>(_frame, 165);
	drawAnimation(4, _animation == 4 ? _frame : 35 + (_speaking ? mouthFrame() : 0));
	drawAnimation(8, 0);
	drawAnimation(5, sleeper);
	if (!swapped)
		drawAnimation(7, 0);
	else if (!_state.flags[kTakenBills] && (_animation != 4 || _frame < 205))
		drawAnimation(6, sleeper);
}

void RunawayEngine::swapTrophy() {
	if (_state.room != kGoldenChicken)
		enterBar();
	playMovie("DATAVD21.000");
	removeItem(kRubble);
	_state.flags[kTestedRubble] = 2;
	enter(kAlley, Common::Point(265, 476), 1);
	say(0, 40);
	take(kTrophy, lineId(0, 41));
}

void RunawayEngine::barAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item == kPlan || item == kTray) {
		rejectChapter6Item(item);
		return;
	}
	switch (spot) {
	case 1:
		if (item) {
			rejectThrow();
		} else if (look) {
			say(2, flags[kSeenBarExit] ? _random.getRandomBit() : 0);
			flags[kSeenBarExit] = 1;
		} else {
			animate(4, 175, 199);
			enter(kAlley, Common::Point(265, 476), 1);
		}
		break;
	case 2:
		if (item == kRubble) {
			if (flags[kTestedRubble]) {
				say(5, 2);
				break;
			}
			say(5, 0);
			animate(4, 55, 172);
			say(5, 1);
			say(5, 2);
			flags[kTestedRubble] = 1;
			if (flags[kLightRubble]) {
				say(5, 3);
				swapTrophy();
			}
		} else if (item == kIronHook) {
			say(4, 1);
		} else if (item == kSpray) {
			say(7, 0);
		} else if (item) {
			say(8, flags[kTriedSwap] ? _random.getRandomBit() : 0);
			flags[kTriedSwap] = 1;
		} else {
			byte &seen = flags[look ? kSeenTrophy : kTriedTrophy];
			say(look ? 3 : 4, seen ? _random.getRandomBit() : 0);
			seen = 1;
		}
		break;
	case 3:
		if (item) {
			say(item == kIronHook ? 17 : 18, 0);
		} else if (look) {
			say(15, 0);
		} else {
			say(16, 0);
			animate(4, 201, 209);
			flags[kTakenBills] = 1;
			take(kBills, lineId(16, 1));
		}
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
