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

const Room kScene1040 = {kAngel, 1280, 720, 6, "RESOURCE.A04", 0, 1, 0};

void RunawayEngine::advanceAngel() {
	if (!_npcFrame || _npcFrame == 11)
		_npcFrame = _random.getRandomNumber(2) ? 36 : 12;
	else if (_npcFrame == 59)
		_npcFrame = _random.getRandomNumber(2) ? 36 : 11;
	else if (++_npcFrame == 35)
		_npcFrame = 36;
}

void RunawayEngine::drawAngel() {
	if (!_state.flags[kAngelFell])
		drawAnimation(4, _state.flags[kRiggedAngel] ? 1 : 0);
	drawAnimation(5, (_time / 100) % 20);
	if (_animation == 3)
		drawAnimation(3, _frame);
	else if (_speaking)
		drawAnimation(3, 60 + mouthFrame());
	else
		drawAnimation(3, _npcFrame ? _npcFrame : 11);
}

void RunawayEngine::angelAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	const uint roll = _random.getRandomNumber(99);
	if (item) {
		if (spot == 2) {
			speak(13000 + _random.getRandomNumber(2) * 10);
		} else if (spot == 3 && (item == kStrap || item == kOtherStrap)) {
			if (flags[kRiggedAngel]) {
				say(16, 1 + chapter1Variant(kTriedRiggedAngel, 2, roll < 25 ? 0 : 1));
				return;
			}
			if (flags[kRiggedStone])
				speak(7010);
			else
				say(16, 0);
			playMovie("DATAVA05.000");
			removeItem(item);
			flags[kRiggedAngel] = 1;
			if (flags[kRiggedStone]) {
				say(16, 3);
				endRigging();
			} else {
				speak(6010);
			}
		} else if (item == kRibbon && spot == 3) {
			say(15, flags[kRiggedAngel]);
		} else if (item == kGrinder && spot >= 3 && spot <= 6) {
			say(17, _random.getRandomBit());
		} else if (item == kLongGrinder && spot == 3) {
			say(18, 0);
		} else if (item == kLongGrinder && (spot == 4 || spot == 5)) {
			if (spot == 4 && flags[kRiggedStone] && flags[kRiggedAngel]) {
				// The movie's dialogue begins after the crash.
				if (_restoredContent) {
					say(22, 10);
					say(22, 11);
					say(22, 12);
				}
				playMovie("DATAVA10.000");
				flags[kAngelFell] = 1;
				enterBasement();
			} else {
				const bool front = spot == 4;
				const uint row = front ? 22 : 21;
				const uint last = front ? 2 : 3;
				const bool brief = chapter1Variant(front ? kTriedFrontSteel : kTriedRearSteel, 2, roll < 25 ? 0 : 1);
				say(row, brief ? last : 0);
				if (_restoredContent && !brief) {
					for (uint i = 1; i < last; ++i)
						say(row, i);
				}
			}
		} else if (item == kLongGrinder && spot == 6) {
			speak(20000);
		} else {
			refuse();
		}
		return;
	}
	switch (spot) {
	case 1:
		animate(3, 10, 0);
		enterCrypt();
		break;
	case 2:
		if (look)
			say(3, _random.getRandomBit());
		else if (roll < (flags[kVisitedBasement] ? 25U : 50U))
			speak(12000 + _random.getRandomNumber(3) * 10);
		else
			say(4, flags[kVisitedBasement] && roll >= 50);
		break;
	case 3:
		if (look)
			say(5, !flags[kVisitedBasement] || roll < 40 ? 0 : roll < 70 ? 1 : 2);
		else if (roll < 66)
			say(6, roll < 33 ? 0 : 1);
		else
			speak(13000 + _random.getRandomNumber(2) * 10);
		break;
	case 4:
	case 5:
		if (!look) {
			if (roll < (flags[kVisitedWorkshop] ? 33U : 50U))
				say(8, 0);
			else if (!flags[kVisitedWorkshop] || roll < 66)
				speak(12010);
			else
				say(8, 1);
		} else if (!flags[kVisitedBasement]) {
			say(7, 1);
		} else {
			const uint variant = chapter1Variant(spot == 4 ? kSeenSteel : kSeenRearSteel, 4,
					roll < 30 ? 0 : roll < 50 ? 1 : roll < 70 ? 2 : 3);
			if (spot == 5 && (variant == 0 || variant == 3))
				say(9, variant / 3);
			else
				say(7, variant);
		}
		break;
	case 6:
		cableAction(verb);
		break;
	case 7:
		say(look ? 13 : 14, look ? _random.getRandomBit() : flags[kStatueAction]);
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
