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

const Room kScene3070 = {kCabinBathroom, 1380, 720, 14, "RESOURCE.C07", 0, 1, 3};

void RunawayEngine::enterBathroom() {
	enter(kCabinBathroom, Common::Point(868, 455), 4);
	playMusicCue(14);
	animate(13, 0, 5);
	_animation = 13;
	_frame = 5;
	say(0, 0);
	animate(13, 39, 49, -1, lineId(0, 1), true);
	animate(13, 50, 58);
	animate(12, 24, 50);
	animate(13, 60, 63);
	_animation = 13;
	_frame = 63;
	say(0, 2);
	animate(13, 63, 60, -1, lineId(0, 3), true);
	_animation = 13;
	_frame = 58;
	say(0, 4);
	animate(13, 82, 98);
	playMovie("DATAVC13.000", 1, lineId(0, 5), 0, 0);
	playEffect(41);
	playMovieRange("DATAVC13.000", 1, 72);
	animate(9, 0, 9);
	_animation = 9;
	_frame = 9;
	say(0, 6);
	say(0, 7, true);
	animate(9, 28);
}

void RunawayEngine::drawCabinBathroom() {
	if (_state.flags[kGabboAtBridge])
		drawAnimation(11, 0);
	else
		drawAnimation(5, 0);
	drawAnimation(7, _animation == 6 ? _frame : 0);
	if (_animation == 12) {
		drawAnimation(13, 58);
		drawAnimation(12, _frame);
	} else if (_animation == 13) {
		const bool talking = _speaking && !_npc && (_frame == 5 || _frame == 63);
		drawAnimation(13, _frame + (talking ? mouthFrame() : 0));
		if (_frame <= 49)
			drawAnimation(12, _speaking && _npc ? mouthFrame() : 0);
	} else if (_animation == 9 && _frame == 9 && _speaking && !_npc) {
		drawAnimation(9, 9 + mouthFrame());
	} else {
		drawActor();
	}
	drawAnimation(4, 0, true);
}

void RunawayEngine::cabinBathroomAction(byte spot, Verb verb, byte item) {
	static const Common::Point targets[] = {
		{1340, 550}, {895, 450}, {580, 290}, {1120, 465}, {515, 460}, {220, 465}, {1078, 480},
		{850, 250}, {160, 585}, {805, 410}
	};
	if (spot && spot <= ARRAYSIZE(targets) && (item || verb != kGo))
		walkInView(_state.position, runawayFacingTo(_state.position, targets[spot - 1]));

	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item) {
		const bool tool = item == kArrow || item == kHook || item == kWireCutters;
		const bool mask = item == kDivingMask;
		switch (spot) {
		case 1:
			refuseDiscard();
			return;
		case 2:
		case 7:
			refuseInsert();
			return;
		case 3:
			if (item == kHook || mask || item == kPaddle)
				say(item == kHook ? 10 : mask ? 11 : 12, 0);
			else
				say(13, _random.getRandomBit());
			return;
		case 4:
			if (mask || item == kCabinKeys)
				say(mask ? 16 : 17, 0);
			else if (tool || item == kBoot || item == kBoxingGloves) {
				if (_random.getRandomNumber(4))
					say(18, _random.getRandomBit());
				else
					speak(12000 + _random.getRandomNumber(3) * 10);
			} else if (item == kGlowStick || item == kRope)
				say(item == kGlowStick ? 22 : 23, 0);
			else
				refuseInsert();
			return;
		case 5:
		case 10:
			if (item == kWireCutters)
				say(28, 0);
			else if (tool)
				say(spot == 5 ? 27 : 54, 0);
			else if (mask || item == kGlowStick)
				say(29, 0);
			else
				refuseDiscard();
			return;
		case 6:
			if (mask)
				say(34, 0);
			else
				refuseInsert();
			return;
		case 8:
			if (mask || item == kGlowStick)
				say(41, 0);
			else if (tool || item == kBoot || item == kBoxingGloves) {
				if (_random.getRandomNumber(29) < 14)
					say(43, 0);
				else
					speak(15000 + _random.getRandomBit() * 10);
			} else if (_random.getRandomNumber(29) < 14)
				speak(13000 + _random.getRandomNumber(2) * 10);
			else
				speak(11000 + _random.getRandomNumber(3) * 10);
			return;
		case 9:
			if (!flags[kSeenToilet]) {
				say(47, 0);
				flags[kSeenToilet] = 1;
				if (!mask) {
					refuseDiscard();
					return;
				}
			}
			if (mask) {
				say(49, 0);
			} else {
				if (flags[kDiscardAction] && flags[kTriedDiscarding] == 2 && _random.getRandomBit())
					refuseDiscard();
				else
					say(50, flags[kDiscardAction]);
				if (flags[kTriedDiscarding] < 2) {
					++flags[kTriedDiscarding];
					flags[kDiscardAction] = 1;
				}
			}
			return;
		}
		refuse();
		return;
	}

	switch (spot) {
	case 1:
		if (verb == kGo) {
			walkTo(1366, 578, 3);
			enterChapter3(3154);
		} else if (look) {
			// The fly is gone once Gina has used the kitchen paddle.
			byte &seen = flags[kSeenBathDoor];
			if (flags[kTakenPaddle]) {
				say(2, 1);
			} else if (seen < 2) {
				say(2, 0);
				++seen;
			} else {
				say(2, _random.getRandomBit());
			}
		} else {
			say(3, _random.getRandomBit());
		}
		break;
	case 2:
		if (!look && flags[kTakenLight]) {
			const byte attempt = flags[kArmyChestAction];
			if (attempt == 2)
				speak(11000);
			else
				say(6, 2 + attempt);
			advanceCabinCommand(kTriedArmyChest, kArmyChestAction, 3);
			break;
		}
		walkTo(868, 455, 1);
		animate(8);
		if (look) {
			byte &seen = flags[kSeenArmyChest];
			const uint variant = seen < 2 ? seen++ : _random.getRandomBit();
			playMovie("DATAVC13.000", 1, lineId(5, variant), 0, 0);
		} else {
			playMovie("DATAVC13.000", 1, lineId(6, 0), 0, 0);
			flags[kTakenLight] = 1;
			take(kGlowStick, lineId(6, 1));
		}
		animate(8, 12, 0);
		break;
	case 3:
	case 6:
		if (!look) {
			byte &attempt = flags[kTriedShower];
			const uint answer = attempt < 2 ? attempt++ : MIN<uint>(2, _random.getRandomNumber(10) / 3);
			if (answer == 0) {
				say(9, 0);
			} else if (answer == 1) {
				say(9, 1);
				say(9, 2);
			} else if (spot == 3) {
				say(9, 3);
			} else {
				say(33, 0);
			}
		} else if (spot == 3) {
			say(8, flags[kSeenBathtub] ? _random.getRandomNumber(3) : 0);
			flags[kSeenBathtub] = 1;
		} else {
			walkTo(254, 470, 0);
			animate(6);
			_animation = 6;
			_frame = 20;
			byte &seen = flags[kSeenShower];
			const uint variant = seen < 3 ? seen++ : _random.getRandomBit() ? 0 : 1 + _random.getRandomBit();
			say(32, variant == 2 ? 3 : variant);
			animate(6, 20, 0);
			if (seen == 2) {
				_state.facing = 4;
				say(32, 2);
			}
		}
		break;
	case 4:
		if (!look) {
			const byte attempt = flags[kGinaSuitcaseAction];
			if (attempt == 2)
				speak(15000 + _random.getRandomBit() * 10);
			else
				say(15, attempt);
			advanceCabinCommand(kTriedGinaSuitcase, kGinaSuitcaseAction, 2);
		} else if (!flags[kSeenGinaSuitcase]) {
			for (uint i = 0; i <= 2; ++i)
				say(14, i);
			flags[kSeenGinaSuitcase] = 1;
		} else {
			say(14, _random.getRandomBit());
		}
		break;
	case 5:
	case 10:
		if (!look) {
			byte &tried = flags[kSearchedHoles];
			if (tried < 3)
				say(26, tried++);
			else
				say(26, _random.getRandomNumber(9) < 6 ? 0 : 1 + _random.getRandomBit());
		} else if (spot == 5) {
			byte &seen = flags[kSeenBathHole];
			say(25, seen < 2 ? seen++ : _random.getRandomNumber(9) >= 6);
		} else if (!flags[kLookedInHole]) {
			walkTo(774, 446, 0);
			animate(10);
			_animation = 10;
			_frame = 12;
			say(52, 0);
			say(52, 1);
			animate(10, 12, 0);
			flags[kLookedInHole] = 1;
		} else if (flags[kLookedInHole] == 1) {
			say(53, 0);
			flags[kLookedInHole] = 2;
		} else if (_random.getRandomNumber(9) < 4) {
			if (_restoredContent && _random.getRandomBit())
				say(52, 2);
			else
				say(53, 0);
		} else {
			say(26, _random.getRandomNumber(2));
		}
		break;
	case 7:
		if (look) {
			repeatLine(kSeenBathStove, 36, 3);
		} else {
			say(37, flags[kTriedBathStove] && _random.getRandomBit());
			flags[kTriedBathStove] = 1;
		}
		break;
	case 8:
		if (look) {
			say(39, flags[kPicturesAction]);
			advanceCabinCommand(kSeenPictures, kPicturesAction, 4);
		} else if (_random.getRandomBit()) {
			say(40, _random.getRandomBit());
		} else {
			speak(15000 + _random.getRandomBit() * 10);
		}
		break;
	case 9:
		if (!flags[kSeenToilet]) {
			say(47, 0);
			flags[kSeenToilet] = 1;
			if (look) {
				say(47, 1);
				break;
			}
		}
		if (look && flags[kSeenToilet] == 1) {
			for (uint i = 2; i <= 4; ++i)
				say(47, i);
			flags[kSeenToilet] = 2;
		} else if (look) {
			if (_random.getRandomBit()) {
				say(47, 5 + _random.getRandomBit());
			} else {
				say(47, 2);
				if (_random.getRandomBit()) {
					say(47, 3);
					say(47, 4);
				}
			}
		} else if (flags[kSeenToilet] == 2) {
			say(48, (flags[kToiletAction] + 2) % 3);
			advanceCabinCommand(kTriedToilet, kToiletAction, 3);
		} else {
			say(48, flags[kTriedToiletLid] && _random.getRandomBit());
			flags[kTriedToiletLid] = 1;
		}
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
