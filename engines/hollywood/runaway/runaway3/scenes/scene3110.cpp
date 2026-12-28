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

const Room kScene3110 = {kShed, 1280, 720, 7, "RESOURCE.C11", 0, 1, 3};

void RunawayEngine::drawShed() {
	if (_state.flags[kTakenMask])
		drawAnimation(5, 0);
	if (_state.flags[kTakenRope])
		drawAnimation(6, 0);

	// There is no walking sprite in the overhead view. Each direction has
	// a turn, a neutral frame and a set of talking frames in the same reel.
	uint frame = _animation == 4 ? _frame : _npcFrame ? _npcFrame : 41;
	if (_animation < 0 && _speaking)
		frame += mouthFrame();
	drawAnimation(4, frame);
}

void RunawayEngine::shedAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (spot == 1) {
		if (item) {
			refuseDiscard();
		} else if (look) {
			if (flags[kSeenShedExit] && _random.getRandomBit())
				speak(11010);
			else
				say(2, 0);
			flags[kSeenShedExit] = 1;
		} else {
			animate(4, 174, 199);
			enterChapter3(3014);
		}
		return;
	}

	static const byte turns[] = {0, 0, 60, 128, 0, 84, 84, 106, 60, 60, 60, 106, 128, 106, 128};
	if (spot >= ARRAYSIZE(turns))
		return;
	const int turn = turns[spot];
	if (turn) {
		const int end = turn == 60 ? 63 : turn + 1;
		animate(4, turn, end);
		_npcFrame = end + 1;
	}

	switch (spot) {
	case 2:
		if (item) {
			refuse();
		} else if (look) {
			say(4, 0);
		} else {
			animate(4, 157, 161);
			flags[kTakenMask] = 1;
			take(kDivingMask, lineId(kDivingMask, 0, true));
			animate(4, 161, 157);
		}
		break;
	case 3:
		if (item) {
			refuse();
		} else if (look) {
			say(6, 0);
		} else {
			animate(4, 149, 154);
			flags[kTakenRope] = 1;
			take(kRope, lineId(7, 0));
			animate(4, 154, 149);
			say(7, 1);
			if (flags[kAskedAboutCleaning] == 2)
				say(7, 2);
			say(7, 3);
		}
		break;
	case 4:
		if (item) {
			refuseInsert();
		} else if (look) {
			byte &seen = flags[kSeenCrates];
			if (seen < 3)
				say(8, seen++);
			else
				say(8, _random.getRandomNumber(9) < 3 ? 0 : 1 + _random.getRandomBit());
		} else {
			say(9, flags[kShedCrate]);
			flags[kTriedCrates] = 1;
		}
		break;
	case 5:
		if (item == kArrow || item == kHook || item == kBoot || item == kDivingMask || item == kWireCutters) {
			if (flags[kWashedItem] && _random.getRandomNumber(9) >= 7)
				speak(12000 + _random.getRandomNumber(3) * 10);
			else
				say(13, 0);
			flags[kWashedItem] = 1;
		} else if (item == kShades || item == kMobile || item == kEnvelope || item == kLaptop || item == kNote) {
			say(14, 0);
			if (!flags[kWashedPaper] || _random.getRandomNumber(9) < 3)
				say(14, 1);
			flags[kWashedPaper] = 1;
		} else if (item) {
			inventoryLine(62, _random.getRandomBit());
		} else if (look) {
			byte &seen = flags[kSeenWasher];
			if ((seen < 2 ? seen++ : _random.getRandomBit()) == 0) {
				say(11, 0);
				if (flags[kAskedAboutCleaning] == 2)
					say(11, 1);
			} else {
				say(11, 2);
			}
		} else if (flags[kTriedWasher] && _random.getRandomNumber(9) >= 6) {
			speak(11000 + _random.getRandomNumber(3) * 10);
		} else {
			say(12, 0);
			flags[kTriedWasher] = 1;
		}
		break;
	case 6:
		if (item == kBoot) {
			say(18, 0);
		} else if (item) {
			repeatLine(kDriedItem, 19, 2);
		} else if (look) {
			if (flags[kSeenDryer] == 2 && !_random.getRandomNumber(4))
				say(11, 2);
			else
				repeatLine(kSeenDryer, 16, 2);
		} else {
			say(17, 0);
			if (!flags[kTriedDryer] || _random.getRandomNumber(9) < 3)
				say(17, 1);
			flags[kTriedDryer] = 1;
		}
		break;
	case 7:
		if (item == kWireCutters) {
			refuse();
		} else if (item) {
			useCabinItem(item);
		} else if (look) {
			animate(4, 162, 172);
			uint variant;
			if (flags[kBennettAway] && !(_restoredContent && flags[kGabboAtBridge])) {
				variant = flags[kSeenSheriffPhoto] ? _random.getRandomNumber(2) : 2;
				flags[kSeenSheriffPhoto] = 1;
			} else {
				byte &seen = flags[kSeenShedPhoto];
				variant = seen < 2 ? seen++ : _random.getRandomBit();
			}
			playMovie("DATAVC11.000", 1, lineId(20, variant), 13, 27, 13);
			animate(4, 172, 162);
		} else {
			repeatLine(kTriedShedPhoto, 21, 2);
		}
		break;
	case 8:
		if (item)
			useCabinItem(item);
		else if (look && flags[kSeenWetsuit] == 2)
			say(22, _random.getRandomNumber(9) >= 7);
		else
			repeatLine(look ? kSeenWetsuit : kTriedWetsuit, look ? 22 : 23, 2);
		break;
	case 9:
		if (item == kPaddle) {
			say(26, 0);
		} else if (item) {
			useCabinItem(item);
		} else if (flags[kAskedConference]) {
			say(look ? 24 : 25, look ? 2 : 3);
		} else if (look || !flags[kSeenRaincoat]) {
			byte &seen = flags[kSeenRaincoat];
			say(24, seen < 2 ? seen++ : _random.getRandomNumber(9) >= 6);
		} else {
			repeatLine(kTriedRaincoat, 25, 2);
			if (!_random.getRandomNumber(3))
				say(25, 2);
		}
		break;
	case 10:
		if (item) {
			const bool fits = item == kArrow || item == kGlowStick || item == kBow || item == kWireCutters || item == kPaddle;
			const bool identify = fits || item == kShades || item == kHook || item == kCabinKeys ||
				item == kRope || item == kBoxingGloves || item == kPendant;
			if (!flags[kSeenRodHolder] && identify)
				speak(10000 + _random.getRandomBit() * 10);
			else if (fits)
				repeatLine(kUsedRodHolder, 29, 2);
			else
				refusePlacement();
		} else if (look || !flags[kSeenRodHolder]) {
			byte &seen = flags[kSeenRodHolder];
			say(27, seen < 3 ? seen++ : 1 + _random.getRandomBit());
			if (!look)
				say(28, 0);
		} else if (flags[kTriedRodHolder] && _random.getRandomNumber(9) >= 7) {
			speak(11000 + _random.getRandomNumber(3) * 10);
		} else {
			say(28, 1);
			flags[kTriedRodHolder] = 1;
		}
		break;
	case 11:
		if (item)
			refusePlacement();
		else if (look && flags[kSeenShedTable] == 2)
			say(32, !_random.getRandomNumber(4) ? 1 : 2 * _random.getRandomBit());
		else
			repeatLine(look ? kSeenShedTable : kTriedShedTable, look ? 32 : 33, 2);
		break;
	case 12:
		if (item)
			refuseInsert();
		else
			repeatLine(look ? kSeenBasketInShed : kTriedBasketInShed, look ? 35 : 36, 2);
		break;
	case 13:
		if (item) {
			refusePlacement();
		} else if (look) {
			byte &seen = flags[kSeenShedTools];
			say(38, seen < 2 ? seen++ : _random.getRandomNumber(9) >= 6);
		} else {
			byte &tried = flags[kTriedShedTools];
			if (tried < 2 ? tried++ : _random.getRandomBit())
				speak(18000);
			else
				say(39, 0);
		}
		break;
	case 14:
		if (item == kBoot || item == kLaptop)
			say(item == kBoot ? 43 : 44, 0);
		else if (item)
			refuseInsert();
		else if (look && flags[kRetrievedBoot])
			say(41, 2);
		else
			repeatLine(look ? kSeenShedBoot : kTriedShedBoot, look ? 41 : 42, 2);
		break;
	}
	if (turn) {
		animate(4, _npcFrame - 1, turn);
		_npcFrame = 0;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
