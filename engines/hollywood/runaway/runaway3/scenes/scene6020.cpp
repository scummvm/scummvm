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
	drawAnimation(7, _state.flags[kLaundryUnlocked] ? 46 : 0);
	drawAnimation(6, (_time / kFrameTime) % 48);
	if (_animation == 15) {
		drawAnimation(14, MIN<uint>(_frame, 20));
		drawAnimation(15, _frame, false, -340);
	} else if (_animation == 18) {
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
	if (flags[kChapter6Phase] && (item || spot == 1 || spot == 3 || (spot == 5 && flags[kLaundryUnlocked]) ||
			(spot == 6 && hasItem(kGasMask)))) {
		chapter6AlleyAction(spot, verb, item);
		return;
	}
	if (item) {
		useAlleyItem(spot, item);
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
			say(11, MIN<uint>(2, _random.getRandomNumber(3)));
		} else if (flags[kChapter6Phase] == 3) {
			walkTo(826, 379, 0);
			enterAwning();
		} else {
			say(10, _random.getRandomNumber(2));
			flags[kTriedAvenue] = 1;
		}
		break;
	case 5:
		if (look || !flags[kSeenDoors]) {
			say(15, _random.getRandomBit());
			flags[kSeenDoors] = 1;
		}
		if (look)
			break;
		if (flags[kTriedDoors] && _random.getRandomNumber(3)) {
			say(13, 1 + _random.getRandomBit());
		} else {
			walkTo(1481, 492, 7);
			animate(9, 0, 23);
			say(13, 0);
			flags[kTriedDoors] = 1;
		}
		break;
	case 6:
		if (look) {
			say(20, flags[kSewer]);
			if (flags[kSewer] && !_random.getRandomNumber(3))
				say(20, 2);
		} else if (flags[kSewer] && _random.getRandomNumber(3)) {
			say(21, 1);
		} else {
			walkTo(1725, 579, 3);
			if (!flags[kSewer])
				say(21, 0);
			animate(11, 0, 36, 10);
			say(20, 1);
			say(20, 2);
			flags[kSewer] = 1;
		}
		break;
	case 7:
		if (look) {
			const uint roll = flags[kDumpster] ? _random.getRandomNumber(9) : 9;
			say(26, roll < 4 ? 1 : (roll < 7 ? 2 : 0));
		} else if (flags[kDumpster]) {
			if (_random.getRandomBit())
				say(27, 2);
			else
				speak(1014000 + 10 * _random.getRandomBit());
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
		if (!look) {
			speak(1011000 + 10 * _random.getRandomNumber(3));
		} else if (flags[kPosters]) {
			say(29, 1 + _random.getRandomBit());
		} else {
			say(29, 0);
			say(29, 1);
			say(29, 2);
			flags[kPosters] = 1;
		}
		break;
	case 9:
		if (look && flags[kAlleyWindow] && flags[kTestedRubble] == 2) {
			if (_random.getRandomBit()) {
				say(8, 3);
				if (flags[kTakenBills])
					say(8, 4);
			} else {
				say(41, 4);
			}
		} else if (look) {
			if (!flags[kAlleyWindow] || !flags[kKnowsWinner])
				say(41, 0);
			if (!flags[kAlleyWindow])
				say(41, 1);
			say(41, 2);
			if (flags[kKnowsWinner] && flags[kTestedRubble] != 2)
				say(41, 3);
			flags[kAlleyWindow] = 1;
		} else {
			say(42, flags[kTriedAlleyWindow]);
			flags[kTriedAlleyWindow] = 1;
		}
		break;
	}
}

void RunawayEngine::chapter6AlleyAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item == kPlan || item == kTray || item == kAlleyFunnel) {
		rejectChapter6Item(item);
		return;
	}
	if (item && spot != 5 && spot != 6) {
		if (spot == 8) {
			rejectChapter6Item(item);
		} else if (spot == 9) {
			if (item == kBlowtorch || item == kBriefcase || item == kTrophy || item == kGasMask || item == kRubble || item == kHammer)
				say(42, 1);
			else
				rejectThrow();
		} else {
			useAlleyItem(spot, item);
		}
		return;
	}

	switch (spot) {
	case 1:
		if (look || !flags[kSeenUpperAlley]) {
			say(2, flags[kSeenUpperAlley] ? 2 + _random.getRandomBit() : 1);
			flags[kSeenUpperAlley] = 1;
		}
		if (!look) {
			walkTo(0, 453, 7);
			enter(kScaffold, Common::Point(1033, 719), 7);
			walkTo(907, 629, 7);
		}
		break;
	case 3:
		if (!flags[kMetJonah] || !flags[kKnowsWinner]) {
			say(look ? 8 : 7, flags[kMetJonah] ? _random.getRandomBit() : 0);
		} else if (look) {
			const uint variant = flags[kVisitedBar] ? 1 + 2 * _random.getRandomBit() : 2;
			say(8, variant);
			if (variant == 3 && flags[kTakenBills])
				say(8, 4);
		} else if (flags[kTakenBills]) {
			say(7, 3 + _random.getRandomBit());
		} else {
			if (!flags[kVisitedBar])
				say(7, 2);
			walkTo(265, 476, 1);
			animate(15, flags[kVisitedBar] ? 31 : 1, 40);
			enterBar();
		}
		break;
	case 5:
		if (item && item != kIronHook && item != kBlowtorch && item != kHammer && item != kRubble) {
			rejectThrow();
		} else if (item && flags[kChapter6Phase] >= 2) {
			say(16, 2);
		} else if (item == kIronHook) {
			if (!flags[kTriedHookOnDoors]) {
				say(16, 0);
				walkTo(1481, 492, 7);
				animate(9, 24, 64);
				_state.facing = 4;
				flags[kTriedHookOnDoors] = 1;
			}
			say(16, 1);
		} else if (item) {
			say(item == kBlowtorch ? 17 : 18, 0);
		} else if (look) {
			say(15, 1 + _random.getRandomNumber(2));
		} else {
			walkTo(1481, 492, 7);
			if (!flags[kEnteredLaundry])
				say(14, 0);
			animate(9, 65, 99);
			enterLaundry(false);
		}
		break;
	case 6:
		if (item == kBlowtorch || item == kSpray || item == kRubble || item == kBills || item == kTenMillion) {
			rejectChapter6Item(item);
		} else if (hasItem(kGasMask) && (!item || item == kIronHook)) {
			say(look ? 20 : 21, look ? 3 * _random.getRandomBit() : 2);
		} else if (item == kIronHook) {
			speak(1007000 + 10 * _random.getRandomBit());
			walkTo(1725, 579, 3);
			animate(11, 39, 117, 10);
			say(22, 0);
			animate(11, 118, 125, 10);
			take(kGasMask, lineId(22, 1));
			animate(11, 130, 147, 10);
		} else {
			if (item == kHammer) {
				say(24, 0);
			} else {
				say(25, flags[kTriedSewerItem] ? _random.getRandomBit() : 0);
				flags[kTriedSewerItem] = 1;
			}
		}
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
