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

const Room kScene2110 = {kOffice, 1280, 720, 10, "RESOURCE.B11", 0, 1, 0};

void RunawayEngine::enterOffice() {
	enter(kOffice, Common::Point(), 0);
	if (!_state.flags[kSeenOffice]) {
		playMovie("DATAVB22.000");
		_state.flags[kSeenOffice] = 1;
	}
}

void RunawayEngine::advanceOffice() {
	if (_animation >= 0)
		return;
	// Alternate between reading, typing and reaching for the coffee.
	if (!_npcFrame) {
		if (_officeDelay)
			--_officeDelay;
		else
			_npcFrame = _random.getRandomBit() ? 1 : 48;
	} else if (_npcFrame == 17 || _npcFrame == 64) {
		_npcFrame = 0;
		_officeDelay = _random.getRandomNumberRng(17, 121);
	} else {
		++_npcFrame;
	}
}

void RunawayEngine::drawOffice() {
	drawAnimation(4, _animation == 9 ? _frame : _animation == 8 ? 24 : 0);
	if (_animation == 8) {
		drawAnimation(8, _frame);
	} else if (_animation == 6) {
		drawAnimation(6, _frame + (_frame == 92 && _speaking ? mouthFrame() : 0));
	} else {
		drawAnimation(6, _npcFrame);
		if (_animation == 5 || _animation == 9)
			drawAnimation(_animation, _frame);
	}
}

void RunawayEngine::takeCoffee() {
	byte &vacuum = _state.flags[kVacuumState];
	if (vacuum != 1) {
		say(22, vacuum ? 10 : _random.getRandomBit());
		return;
	}

	playEffect(181);
	say(22, 2);
	_npcFrame = 0;
	playMovieRange("DATAVB20.000", 1, 82);
	playEffect(184);
	animate(5, 30, 45);
	playMovieRange("DATAVB20.000", 531, 642);
	animate(5, 56, 107);
	animate(6, 68, 81);
	playEffect(183);
	_animation = 6;
	_frame = 92;
	say(22, 50, true);
	animate(6, 111, 131);
	playEffect(78);
	playMovieRange("DATAVB20.000", 84, 185);
	animate(8);
	playMovieRange("DATAVB20.000", 235, 376);
	playMovieRange("DATAVB20.000", 235, 530);
	animate(9, 24, 0);
	say(22, 52);
	playMovieRange("DATAVB20.000", 186, 234);
	vacuum = 2;
	showKurgan(0);
	checkKurgan();
}

void RunawayEngine::officeAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	const bool swapped = flags[kVacuumState] == 2;
	if (item) {
		if (spot == 3 && item == kVacuum)
			takeCoffee();
		else if (spot == 3 && item == kTube)
			say(39, 0);
		else if (spot == 3 && item == kPill)
			say(24, flags[kAskedMickey]);
		else if (spot == 2) {
			switch (item) {
			case kMachete: say(25, 0); break;
			case kShackles: say(26, 0); break;
			case kIronBar: say(7, 2 * _random.getRandomBit()); break;
			case kWeight: say(28, 0); break;
			case kKurganBody: say(36, 0); break;
			case kTube: inventoryLine(74, _random.getRandomBit()); break;
			case kFunnel: inventoryLine(80, _random.getRandomBit()); break;
			case kPen:
			case kPhotocopy: inventoryLine(82, _random.getRandomBit()); break;
			case kVacuum:
				inventoryLine(76, 0);
				if (!flags[kTriedVacuumBennett] || !_random.getRandomNumber(3))
					inventoryLine(76, 1);
				flags[kTriedVacuumBennett] = 1;
				break;
			default: refuse(); break;
			}
		} else {
			say(0, 90 + _random.getRandomNumber(4));
		}
		return;
	}
	switch (spot) {
	case 1:
		if (look)
			say(2, _random.getRandomBit());
		else
			enterDucts(3);
		break;
	case 2:
		if (look) {
			if (swapped) {
				say(5, 5);
			} else {
				byte &seen = flags[kSeenOfficeBennett];
				if (!seen)
					say(5, 0);
				say(5, seen < 4 ? seen + 1 : _random.getRandomNumberRng(1, 4));
				if (seen < 2)
					playMovieRange("DATAVB20.000", 186, 234);
				if (seen < 4)
					++seen;
			}
		} else if (verb == kTalk) {
			say(6, swapped ? 2 : _random.getRandomBit());
		} else {
			say(7, flags[kBennettAction]);
			flags[kTriedBennett] = 1;
		}
		break;
	case 3:
		if (swapped) {
			say(look ? 3 : 4, 3);
		} else if (look) {
			repeatLine(kSeenCoffee, 3, 2);
			if (flags[kSeenCoffee] == 2)
				say(3, 2);
		} else if (!flags[kTriedCoffeeCup]) {
			say(4, 0);
			say(4, 1);
			playMovieRange("DATAVB20.000", 186, 234);
			flags[kTriedCoffeeCup] = 1;
		} else {
			say(4, 2);
		}
		break;
	case 4:
		if (!look)
			say(9, 0);
		else if (swapped)
			say(8, 3);
		else
			repeatLine(kSeenDiplomas, 8, 2);
		break;
	case 5:
		if (look) {
			say(10, swapped ? 3 + _random.getRandomBit() : flags[kSeenFilingCabinet]);
			flags[kSeenFilingCabinet] = 1;
		} else if (!swapped && !flags[kTriedCabinet]) {
			say(11, 0);
			flags[kTriedCabinet] = 1;
		} else {
			say(0, 90 + _random.getRandomNumber(4));
		}
		break;
	case 6:
		if (look) {
			repeatLine(kSeenOfficePainting, 14, 3);
		} else if (!flags[kPaintingAction]) {
			say(15, 0);
			flags[kTriedPainting] = 1;
		} else if (_random.getRandomBit()) {
			say(0, 90 + _random.getRandomNumber(4));
		} else {
			speak(1024000);
		}
		break;
	case 7: say(look ? 16 : 17, look ? _random.getRandomBit() : 0); break;
	case 8:
		if (!look) {
			say(19, 0);
		} else if (!flags[kSeenCamera]) {
			say(18, 0);
			say(18, 1);
			flags[kSeenCamera] = 1;
		} else {
			say(18, 2 + _random.getRandomBit());
		}
		break;
	case 9:
		if (look) {
			repeatLine(kSeenBust, 20, 3);
			if (flags[kSeenBust] == 3)
				say(20, 3);
		} else {
			say(21, 0);
		}
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
