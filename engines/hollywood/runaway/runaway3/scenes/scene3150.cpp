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

const Room kScene3150 = {kCabinInterior, 1280, 1440, 33, "RESOURCE.C15", 0, 1, 3};

void RunawayEngine::enterCabin(uint entrance) {
	byte *flags = _state.flags;
	switch (entrance) {
	case 3151:
	case 3158:
		enter(kCabinInterior, Common::Point(573, 273), 5);
		walkTo(527, 339, 5);
		if (entrance == 3158) {
			say(92, 60);
			say(92, 61);
		}
		break;
	case 3152:
		enter(kCabinInterior, Common::Point(619, 1152), 4);
		animate(26, 0, 10);
		break;
	case 3153:
		enter(kCabinInterior, Common::Point(152, 340), 1);
		animate(16);
		break;
	case 3154:
		enter(kCabinInterior, Common::Point(152, 340), 3);
		if (!flags[kEnteredCabin]) {
			playMovie("DATAVC01.000");
			say(0, 50);
		}
		animate(28);
		if (!flags[kEnteredCabin]) {
			flags[kEnteredCabin] = 1;
			walkTo(310, 362, 3);
			say(0, 51);
			say(0, 52);
			say(0, 53);
		}
		break;
	case 3155:
	case 3157:
		enter(kCabinInterior, Common::Point(712, 1196), 3);
		animate(11, 10, 0);
		if (entrance == 3157) {
			walkTo(718, 1295, 5);
			_camera.y = 0;
			_state.position = Common::Point(574, 574);
			walkTo(644, 511, 5);
			say(92, 30);
			say(93, 4, true);
			say(92, 31);
			say(93, 31, true);
			say(92, 32);
			walkInView(_state.position, 4);
			say(92, 33);
		}
		break;
	case 3156:
		enter(kCabinInterior, Common::Point(644, 511), 4);
		animate(13, 15, 26);
		break;
	default:
		enter(kCabinInterior, Common::Point(710, 403), 1);
		break;
	}
	flags[kEnteredCabin] = 1;
}

void RunawayEngine::drawCabinInterior() {
	const byte *flags = _state.flags;
	const byte zone = walkZone();
	const int x = _state.position.x;
	const int y = _state.position.y;
	const bool behind = zone == 1 || zone == 3 || zone == 8;
	const bool middle = zone == 2 || zone == 4 || zone == 5 || zone == 9 ||
		(zone == 7 && x > 710 && x < 730) || (y > 720 && y < 1220);

	// Gabbo takes the bat when he leaves the bathroom. Both props share a patch.
	if (!_camera.y) {
		if (flags[kTakenGloves] || flags[kGabboAtBridge])
			drawAnimation(15, flags[kGabboAtBridge] ? (flags[kTakenGloves] ? 2 : 1) : 0);
		if (_animation == 27)
			drawAnimation(25, _frame);
		else if (_animation == 28)
			drawAnimation(25, _frame < 5 ? 15 + _frame : 0);
		if (_animation != 32)
			drawAnimation(31, 0);
	} else if (_animation == 26 || _animation == 30) {
		drawAnimation(26, _animation == 26 ? _frame : 11 + _frame);
	}

	if (_animation == 26)
		drawAnimation(29, MIN<uint>(_frame, 4));
	else
		drawActor();
	if (_animation == 32)
		drawAnimation(31, _frame);
	if (_camera.y) {
		if (behind || middle)
			drawAnimation(9, 0, true);
		if (behind)
			drawAnimation(10, 0, true);
	} else {
		if (behind) {
			drawAnimation(6, 0, true);
			drawAnimation(8, 0, true);
		}
		if (behind || middle) {
			drawAnimation(5, 0, true);
			drawAnimation(7, 0, true);
		}
	}
	drawAnimation(4, 0, true);
}

void RunawayEngine::turnInCabin(bool kitchen) {
	if (kitchen == (_camera.y != 0))
		return;

	// The sitting room and kitchen are opposite views of the same floor.
	if (kitchen) {
		walkInView(Common::Point(396, 563), 5);
		_camera.y = kHeight;
		_state.position = Common::Point(748, 1266);
		_state.facing = 0;
	} else {
		walkInView(Common::Point(480, 1265), 4);
		_camera.y = 0;
		_state.position = Common::Point(590, 560);
		_state.facing = 1;
	}
	_walk.reset(_state.position);
}

void RunawayEngine::searchCabin() {
	say(0, 60);
	_camera.y = 0;
	animate(18, 0, 71, 19);
	animate(20);
	_camera.y = kHeight;
	animate(21, 0, 66, 22);
	animate(23);
	_state.position = Common::Point(912, 1152);
	_state.facing = 5;
	_walk.reset(_state.position);
	_state.flags[kSearchedCabin] = 1;
	say(0, 61);
	say(0, 62);
}

void RunawayEngine::readNewspaper() {
	walkTo(712, 528, 1);
	if (!_state.flags[kReadNewspaper]) {
		say(34, 0);
		playMovie("DATAVC16.000", 1, lineId(34, 1), 0, 0);
		say(34, 2);
		_state.flags[kReadNewspaper] = 1;
	} else {
		static const byte variants[] = {1, 3, 4, 5};
		playMovie("DATAVC16.000", 1, lineId(34, variants[_random.getRandomNumber(3)]), 0, 0);
	}
}

void RunawayEngine::cabinInteriorAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (spot == 20) {
		if (item)
			repeatLine(kTriedCooking, 60, 2);
		else {
			walkTo(93, 500, 5);
			_camera.y = kHeight;
			_state.position = Common::Point(1140, 1265);
			walkTo(1121, 1228, 0);
		}
		return;
	}
	if (spot == 2 || spot == 29) {
		const bool hook = item == kHook && !flags[kTakenCabinKeys];
		const bool paddle = item == kPaddle && !flags[kTakenEnvelope];
		if (hook || paddle || (!item && look)) {
			walkTo(712, 1196, 3);
			if (item)
				say(5, 0);
			animate(11);
			enterChapter3(hook ? 3062 : paddle ? 3063 : 3061);
		} else if (!item) {
			say(4, _random.getRandomBit());
		} else if (item == kArrow || item == kRope || item == kBow || item == kWireCutters) {
			say(7, 0);
		} else {
			refuseInsert();
		}
		return;
	}

	const bool furniture = isCabinFurniture(spot);
	if (item) {
		// The command to put the paddle back has a recorded reply (action
		// 359), but the original binds it to the generic paddle action.
		if (_restoredContent && spot == 23 && item == kPaddle)
			say(59, 0);
		else if (furniture)
			refuseInsert();
		else if (spot == 1 || spot == 3 || spot == 22 || spot == 28)
			refuseDiscard();
		else if (spot == 15 || spot == 16 || spot == 30)
			refusePlacement();
		else
			useCabinItem(item);
		return;
	}
	if (furniture && !look) {
		// The first search covers every piece of furniture in both views.
		if (!flags[kSearchedCabin]) {
			searchCabin();
		} else if (spot == 24) {
			byte &index = flags[kTriedCabinFridge];
			say(47, index < 2 ? index++ : _random.getRandomNumber(9) >= 4);
		} else if (spot == 25) {
			byte &index = flags[kTriedKitchenCabinet];
			if (index < 3)
				say(49, index++);
			else if (_random.getRandomNumber(9) < 4)
				say(49, 2);
			else
				say(47, _random.getRandomBit());
		} else {
			const Flag counter = spot == 4 ? kSearchedDresser : spot == 8 ? kSearchedShelves :
				spot <= 10 ? kSearchedBooks : spot == 11 ? kSearchedCupboards : kSearchedDrawers;
			byte &index = flags[counter];
			const uint variant = index < 3 ? index++ : _random.getRandomNumber(9) < 4 ? 3 : _random.getRandomNumber(2);
			if (spot == 4 || variant >= 2)
				say(13, variant);
			else if ((spot == 9 || spot == 10) && variant == 1)
				say(21, 0);
			else
				say(spot == 8 ? 21 : spot <= 10 ? 23 : spot == 11 ? 25 : 27, variant);
		}
		return;
	}

	switch (spot) {
	case 1:
		if (look)
			say(2, _random.getRandomBit());
		else {
			walkTo(573, 273, 1);
			enterChapter3(3011);
		}
		break;
	case 3:
		if (look) {
			repeatLine(kSeenCabinStairs, 11, 2);
		} else if (!flags[kBennettAway]) {
			if (!flags[kCabinStairs]) {
				say(9, 0);
				say(9, 1);
				if (hasRestoredLines(lineId(90, 0)) && hasRestoredLines(lineId(91, 0))) {
					say(90, 0);
					say(91, 0, true);
				}
				walkTo(644, 511, 4);
				animate(13, 0, 14);
				talkToBennett();
			} else {
				say(9, _random.getRandomBit() * 2);
			}
		} else {
			walkTo(152, 340, 5);
			const bool first = flags[kCabinStairs] < 2;
			if (first)
				say(9, 3);
			animate(17);
			if (first)
				playMovie("DATAVC09.000");
			flags[kCabinStairs] = 2;
			enterChapter3(first ? 3021 : 3022);
		}
		break;
	case 4:
		say(12, _random.getRandomBit());
		break;
	case 5:
		if (look) {
			say(14, 0);
		} else {
			walkTo(410, 350, 0);
			animate(24);
			flags[kTakenGloves] = 1;
			take(kBoxingGloves, lineId(15, 0));
		}
		break;
	case 6:
		if (look) {
			walkTo(410, 350, 0);
			animate(14);
			byte &seen = flags[kSeenBoxingPhoto];
			const byte variant = seen < 3 ? seen++ : _random.getRandomNumber(2);
			playMovie("DATAVC14.000", flags[kTakenGloves] + 1, lineId(16, variant), 0, 0);
			animate(14, 7, 0);
		} else if (flags[kTriedBoxingPhoto] && _random.getRandomBit()) {
			refuse();
		} else {
			say(17, 0);
			flags[kTriedBoxingPhoto] = 1;
		}
		break;
	case 7:
		if (look) {
			say(18, flags[kSeenBat] && _random.getRandomBit());
			flags[kSeenBat] = 1;
		} else {
			repeatLine(kTriedBat, 19, 2);
		}
		break;
	case 8:
		if (!flags[kSearchedCabin] || !_random.getRandomNumber(4))
			say(20, 0);
		else
			say(20, 1 + _random.getRandomBit());
		break;
	case 9:
	case 10:
		if (flags[kSearchedCabin] && !_random.getRandomNumber(4))
			say(20, 0);
		else
			say(22, flags[kSearchedCabin] && _random.getRandomBit());
		break;
	case 11:
		if (!flags[kSearchedCabin]) {
			say(24, 0);
		} else {
			say(24, flags[kSeenCupboards] && _random.getRandomBit() ? 2 + _random.getRandomBit() : 1);
			flags[kSeenCupboards] = 1;
		}
		break;
	case 12:
	case 13:
		if (!flags[kSearchedCabin])
			say(24, 0);
		else if (flags[kSeenDrawers] == 2 && !_random.getRandomNumber(4))
			say(24, 2);
		else
			repeatLine(kSeenDrawers, 26, 2);
		break;
	case 14:
		if (look) {
			repeatLine(kSeenRocker, 28, 2);
		} else if (flags[kUsedRocker] && _random.getRandomNumber(3)) {
			say(29, _random.getRandomBit());
		} else {
			say(29, 2);
			walkTo(710, 403, 1);
			animate(32);
			_state.facing = 5;
			say(29, 3);
			flags[kUsedRocker] = 1;
		}
		break;
	case 15:
	case 30:
		if (look) {
			byte &seen = flags[kSeenSofa];
			if (!flags[kSearchedCabin]) {
				say(30, 0);
				seen = 1;
			} else if (seen < 2) {
				say(30, seen);
				seen = 2;
			} else {
				say(30, _random.getRandomBit() ? 2 : _random.getRandomBit());
			}
		} else {
			const uint roll = _random.getRandomNumber(99);
			if (roll < (flags[kEnteredCabinBedroom] ? 33 : 50))
				say(31, 0);
			else if (flags[kEnteredCabinBedroom] && roll < 66)
				say(31, 1);
			else
				speak(11000 + _random.getRandomNumber(3) * 10);
		}
		break;
	case 16:
		if (look) {
			byte &seen = flags[kSeenArmchair];
			const uint variant = seen < 2 ? seen++ : _random.getRandomBit();
			say(32, flags[kCabinStairs] && !variant ? 2 : variant);
		} else if (flags[kBennettAway]) {
			say(33, 2);
		} else if (!flags[kCabinStairs]) {
			say(33, 0);
		} else {
			if (!flags[kTriedArmchair])
				say(33, 1);
			flags[kTriedArmchair] = 1;
			walkTo(644, 511, 4);
			animate(13, 0, 14);
			talkToBennett();
		}
		break;
	case 17:
	case 18:
		if (look) {
			readNewspaper();
		} else if (!flags[kSearchedCabin]) {
			if (!flags[kReadNewspaper])
				readNewspaper();
			say(35, 0);
		} else {
			// The command changes from taking the paper to doing the
			// sudoku or drawing a moustache on Brian's photograph.
			static const byte replies[] = {1, 0, 2, 3};
			byte &attempt = flags[kTriedPaper];
			say(35, replies[attempt]);
			if (!flags[kPaperAlternatives]) {
				if (attempt == 3)
					flags[kPaperAlternatives] = 1;
				else
					++attempt;
			}
		}
		break;
	case 19:
		if (look) {
			byte &seen = flags[kSeenCabinStove];
			if (!flags[kSearchedCabin])
				say(38, 0);
			else if (seen < 3)
				say(38, ++seen % 3);
			else
				say(38, _random.getRandomNumber(9) < 4 ? 1 : 2 * _random.getRandomBit());
		} else if (_random.getRandomBit()) {
			say(39, 0);
		} else {
			speak(13010 + _random.getRandomBit() * 10);
		}
		break;
	case 22:
		if (look) {
			say(43, 0);
		} else {
			walkTo(619, 1152, 0);
			animate(30);
			enterChapter3(3101);
		}
		break;
	case 23:
		if (look) {
			byte &seen = flags[kSeenUtensils];
			if (!flags[kTakenPaddle])
				say(44, 0);
			else
				say(44, seen < 2 ? 1 - seen++ : _random.getRandomBit());
		} else if (flags[kTakenPaddle]) {
			repeatLine(kTriedUtensils, 45, 2, 2);
		} else {
			walkTo(951, 1154, 0);
			say(45, 0);
			_music.stop();
			playMusicCue(12);
			animate(12);
			flags[kTakenPaddle] = 1;
			take(kPaddle, lineId(45, 1));
		}
		break;
	case 24:
		repeatLine(kSeenCabinFridge, 46, 2);
		break;
	case 25:
		repeatLine(kSeenKitchenCabinet, 48, 3);
		break;
	case 26:
		if (!flags[kOfferedCoffee] && (look || !flags[kBennettAway])) {
			say(50, 0);
			flags[kSeenCoffeeMaker] = 1;
		} else if (look) {
			repeatLine(kAskedCoffee, 50, 2, 1);
		} else {
			byte &attempt = flags[flags[kBennettAway] ? kTriedMakingCoffee : kTriedCoffee];
			say(51, chapter3Command(spot, verb) == 36 ? 0 : flags[kBennettAway] ? 2 : 1);
			if (attempt < 2)
				++attempt;
		}
		break;
	case 28:
		if (look) {
			// The original checks an unset sheriff flag for Gabbo's handiwork.
			if (_restoredContent && flags[kGabboAtBridge]) {
				say(37, !flags[kSeenBathroom] || _random.getRandomNumber(9) < 6 ? 2 : 1);
				flags[kSeenBathroom] = 1;
			} else {
				say(37, _random.getRandomNumber(9) >= 6);
			}
		} else {
			walkTo(152, 340, 7);
			animate(27);
			enterChapter3(3071);
		}
		break;
	default:
		refuse();
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
