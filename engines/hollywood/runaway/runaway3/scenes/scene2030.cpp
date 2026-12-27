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

const Room kScene2030 = {kCasino, 1280, 720, 20, "RESOURCE.B03", 0, 1, 3};

void RunawayEngine::drawCasino() {
	if (hasItem(kTube) || _state.flags[kVacuumState])
		drawAnimation(6, 0);
	if (hasItem(kWeight))
		drawAnimation(7, 0);
	uint door = 0;
	if (_animation == 11)
		door = _frame;
	else if (_animation == 12)
		door = _frame + 34;
	else if (_animation == 15 && _frame < 10)
		door = 47 + CLIP<int>((int)_frame - 4, 0, 4);
	drawAnimation(8, door);
	uint hatch = 0;
	if (_animation == 13)
		hatch = _frame > 29 ? MIN<uint>(10, _frame - 29) : 0;
	else if (_animation == 14 && _frame < 5)
		hatch = 5 - _frame;
	drawAnimation(9, hatch);
	if (_animation == 16 || _animation == 18 || _animation == 19)
		drawAnimation(10, _animation == 16 ? MIN<uint>(_frame, 21) : 21);
	if (_animation == 18 || _animation == 19) {
		// Brian imagines a curtain in front of the copier.
		drawAnimation(16, 46);
		drawAnimation(18, _animation == 18 ? _frame : 24);
		if (_animation == 19)
			drawAnimation(19, _frame);
	} else if (_animation == 16 && _frame == 46 && _speaking)
		drawAnimation(16, 46 + mouthFrame());
	else if (_animation == 15 && _frame == 42 && _speaking && !_npc)
		drawAnimation(15, 42 + mouthFrame());
	else
		drawActor();
	drawAnimation(5, 0, true);
}

void RunawayEngine::playCasinoSequence() {
	enter(kCasino, Common::Point(199, 581), 3);
	animate(12);
	if (!_demo) {
		say(0, 0);
		return;
	}
	walkTo(363, 544, 0);
	animate(13);
	playMovie("DATAVB15.000");
	_blackout = true;
	for (uint variant = 71; variant <= 75; ++variant)
		say(3, variant);
	_blackout = false;
}

void RunawayEngine::advanceRepairs() {
	// Brian closes the door and then listens to the voices in the corridor.
	if (_frame < 42) {
		++_frame;
		animationSound(15, _frame, false);
	} else if (_frame >= 71) {
		_frame = _frame == 101 ? 77 : _frame + 1;
	}
}

void RunawayEngine::watchRepairs() {
	enter(kCasino, Common::Point(199, 581), 3);
	_animation = 15;
	_frame = 0;
	_blackout = true;
	say(22, 50, true);
	_blackout = false;
	say(22, 51);
	say(22, 52, true);
	if (_frame < 42)
		animate(15, _frame + 1, 42);
	_animation = 15;
	_frame = 42;
	say(22, 53);
	say(22, 54, true);
	for (uint i = 60; i <= 66; ++i) {
		if (i == 63)
			_frame = 71;
		say(22, i, true);
	}
	if (_frame > 75) {
		animate(15, _frame, 101);
		_frame = 75;
	}
	animate(15, _frame, 71);
	_animation = 15;
	_frame = 42;
	say(22, 67);
	animate(15, 42, 16);
	animate(15, 61, 70);
}

void RunawayEngine::tryCasinoHatch() {
	if (_state.flags[kHospitalPhase] == kPlanningEscape) {
		walkTo(363, 544, 0);
		animate(13);
		enterDucts(1);
		return;
	}
	if (_state.flags[kHospitalPhase] == kMedicated) {
		say(3, 7);
		say(3, _state.flags[kAskedMickey] ? 9 : 8);
		return;
	}
	byte &hatch = _state.flags[kCasinoHatch];
	if (hatch) {
		say(3, hatch == 1 ? 5 : hatch == 2 ? 6 : 5 + _random.getRandomBit());
		if (hatch < 3)
			++hatch;
		return;
	}
	say(3, 0);
	say(3, 1, true);
	say(3, 2);
	walkTo(363, 544, 0);
	animate(13);
	playMovie("DATAVB15.000");
	animate(14);
	_state.facing = 4;
	hatch = 1;
	say(3, 20);
}

void RunawayEngine::copyTattoo() {
	say(6, 1);
	walkTo(363, 544, 0);
	animate(16, 0, 46);
	_animation = 16;
	_frame = 46;
	say(6, 10);
	say(6, 11);
	animate(18, 0, 11);
	animate(18, 12, 24, -1, lineId(6, 12));
	_animation = 18;
	_frame = 24;
	say(6, 13);
	animate(19);
	playEffect(106);
	_animation = 18;
	_frame = 24;
	say(6, 14);
	take(kPhotocopy, lineId(6, 15));
	playEffect(103);
	say(6, 16);
	say(6, 17);
	say(6, 18);
	animate(17);
	_state.facing = 4;
	say(6, 19);
}

void RunawayEngine::casinoAction(byte spot, Verb verb, byte item) {
	const bool look = verb == kLook;
	byte *flags = _state.flags;
	const uint roll = _random.getRandomNumber(99);
	if (item) {
		if (spot == 3 && (item == kWeight || item == kForceps || item == kIronBar || item == kShackles)) {
			say(27, 0);
		} else if (!_restoredContent || flags[kHospitalPhase]) {
			refuse();
		} else if (spot == 4 && item == kWeight) {
			say(30, 0);
		} else if (spot == 6 && item == kMachete) {
			say(28, 0);
		} else if (spot == 1) {
			inventoryLine(77, 2 + _random.getRandomBit());
		} else if (spot == 2) {
			if (roll < 30) {
				inventoryLine(77, 0);
				if (item == kFlower || item == kBox)
					inventoryLine(77, 1);
			} else {
				inventoryLine(77, roll < 60 ? 4 : 5);
			}
		} else if (item == kChips || item == kFunnel) {
			inventoryLine(item == kChips ? 78 : 79, _random.getRandomBit());
		} else {
			refuse();
		}
		return;
	}
	switch (spot) {
	case 1:
		if (look) {
			say(2, flags[kSeenCasinoExit] && roll >= 40);
			flags[kSeenCasinoExit] = 1;
		} else {
			walkTo(199, 581, 7);
			animate(11);
			enter(kCorridor, Common::Point(798, 496), 5);
			animate(10, 0, 13, 11);
		}
		break;
	case 2:
		if (!look) {
			tryCasinoHatch();
		} else if (flags[kCasinoHatch]) {
			say(4, 1);
			say(4, 0);
			say(4, 2);
		} else {
			say(4, 0);
		}
		break;
	case 3:
		if (look) {
			if (!hasItem(kPhotocopy)) {
				say(5, !flags[kSeenCopier] || roll < 50 ? 0 : roll < 75 ? 1 : 2);
				flags[kSeenCopier] = 1;
			} else if (!flags[kLookedAtCopy]) {
				say(5, 3);
				flags[kLookedAtCopy] = 1;
			} else {
				say(5, 0);
				say(5, 4);
			}
		} else if (!flags[kHospitalPhase]) {
			if (roll < 50)
				speak(1019000 + 10 * _random.getRandomBit());
			else
				say(6, 0);
		} else if (hasItem(kPhotocopy)) {
			say(6, 2);
		} else {
			copyTattoo();
		}
		break;
	case 4:
		if (!flags[kSeenScales]) {
			say(7, 0);
			say(7, 1);
			flags[kSeenScales] = 1;
		} else if (look) {
			say(7, roll < 30 ? 0 : roll < 65 ? 2 : 3);
		} else if (_scalesAction) {
			say(8, 0);
		} else {
			say(7, 1);
		}
		break;
	case 5:
	case 9:
		if (look) {
			say(spot == 5 ? 11 : 9, 0);
		} else {
			if (spot == 5)
				walkTo(820, 602, 3);
			else {
				speak(1005000 + 10 * _random.getRandomNumber(2));
				walkTo(783, 558, 0);
			}
			reachForItem(false);
			take(spot == 5 ? kTube : kWeight, lineId(spot == 5 ? 12 : 10, 0));
			reachForItem(true);
		}
		break;
	case 6:
		if (look) {
			say(13, roll < 25 ? 0 : roll < 60 ? 1 : 2);
		} else if (!flags[kTriedCasinoPoster] || roll < 50) {
			say(14, 0);
			if (!flags[kTriedCasinoPoster] || roll < 25)
				say(14, 1);
			flags[kTriedCasinoPoster] = 1;
		} else {
			say(14, 2);
		}
		break;
	case 7:
		if (look) {
			say(15, _random.getRandomNumber(3));
		} else {
			// The original picks a reply but never displays the matching table command.
			const uint action = _restoredContent && !flags[kHospitalPhase] ? _pokerTableAction : _random.getRandomNumber(2);
			if (action < 2)
				say(16, action);
			else
				speak(1024000);
		}
		break;
	case 8:
		if (look)
			say(17, _random.getRandomNumber(2));
		else if (roll < 80)
			say(18, roll >= 40);
		else
			speak(1011000 + 10 * _random.getRandomNumber(3));
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
