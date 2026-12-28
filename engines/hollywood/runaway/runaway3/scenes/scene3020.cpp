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

const Room kScene3020 = {kCabinBedroom, 1380, 720, 18, "RESOURCE.C02", 0, 1, 3};

bool RunawayEngine::placeCabinLaptop() {
	// The desk mask restores pixels from the background while Gina sits
	// down or picks up the phone. Include the open laptop in those pixels.
	RoomGraphic laptop;
	if (!laptop.load(_archive, 15, RoomGraphic::kWideAnimation))
		return false;
	laptop.draw(_background, Common::Point());
	return true;
}

void RunawayEngine::drawCabinBedroom() {
	const bool laptop = _state.flags[kLaptopConnected];
	if (_state.flags[kTakenPendant])
		drawAnimation(13, 0);

	const bool atDesk = _animation == 10;
	const bool sitting = atDesk && _frame >= 26 && _frame <= 119;
	const bool calling = atDesk && _frame >= 120;
	if (!sitting)
		drawAnimation(11, 26);
	drawActor();
	if (sitting)
		drawAnimation(11, _frame);
	if (!atDesk || calling)
		drawAnimation(laptop ? 16 : 4, 0, true);
	uint phone = 5;
	if (calling) {
		if (_frame <= 144)
			phone = MAX<uint>(126, _frame) - 121;
		else
			phone = _frame < 158 ? 30 + _frame - 149 : 5;
	}
	drawAnimation(12, phone);
	drawAnimation(5, 0, true);
	drawAnimation(6, 0, false, _camera.x);
}

void RunawayEngine::useCabinLaptop(bool connect) {
	byte *flags = _state.flags;
	walkTo(537, 565, 5);
	if (connect) {
		animate(10, 0, 24, 14);
		if (!placeCabinLaptop()) {
			fail("Cannot draw the Runaway 3 laptop");
			return;
		}
		flags[kLaptopConnected] = 1;
		removeItem(kLaptop);
		say(17, 0);
		playMovieRange("DATAVC06.000", 1, 1267);
	} else {
		animate(10, 26, 55);
	}

	// Each column of guesses advances independently. Reading the gloves
	// replaces the third column with the actual password.
	static const byte guesses[] = {0, 4, 6, 8, 10, 12, 14, 16, 18, 20};
	static const byte lengths[] = {7, 14, 9, 10, 6, 9, 9, 15, 6, 15};
	static const byte replies[] = {0, 4, 6, 8, 10, 6, 14, 16, 18, 20};
	static const byte errors[] = {1, 1, 7, 9, 11, 7, 1, 1, 19, 9};
	static const Flag counters[] = {kTriedLaptopName, kTriedLaptopFamily, kTriedLaptopDate};
	const bool known = flags[kReadGloves];
	if (known)
		flags[kTriedLaptopDate] = 3;
	if (flags[kTriedLaptopName] == 3 && flags[kTriedLaptopFamily] == 3 && flags[kTriedLaptopDate] == 3) {
		say(8, 0);
		flags[kTriedLaptopName] = flags[kTriedLaptopFamily] = 0;
		if (!known)
			flags[kTriedLaptopDate] = 0;
	}

	playMovieRange("DATAVC06.000", 1267, 1267);
	_closeup.copyFrom(_screen);
	if (!flags[kReadPasswordPrompt]) {
		say(17, 52);
		say(17, 53);
		flags[kReadPasswordPrompt] = 1;
	}
	bool unlocked = false;
	while (running()) {
		Common::Array<Choice> options;
		byte entries[3];
		for (uint column = 0; column < 3; ++column) {
			const byte attempts = flags[counters[column]];
			if (attempts == 3 && !(known && column == 2))
				continue;
			const byte entry = column == 2 ? (known ? 6 : 7 + attempts) : 3 * column + attempts;
			entries[options.size()] = entry;
			options.push_back(Choice(83, guesses[entry]));
		}
		if (options.empty()) {
			say(84, 30 + _random.getRandomBit());
			break;
		}
		options.push_back(Choice(83, 22));
		const int selected = choose(options, false, false);
		if (selected < 0 || (uint)selected == options.size() - 1)
			break;
		const byte entry = entries[selected];
		say(82, replies[entry]);
		playMovieRange("DATAVC06.000", 1268, 1267 + lengths[entry]);
		if (entry == 6) {
			unlocked = true;
			break;
		}
		++flags[counters[entry < 6 ? entry / 3 : 2]];
		playEffect(80);
		waitMovie(300);
		playEffect(85);
		playMovieRange("DATAVC06.000", 1292, 1321);
		playMovie("DATAVC06.000", 1322, lineId(82, errors[entry]), 66, 67);
	}
	_closeup.free();
	if (unlocked) {
		playMovie("DATAVC07.000");
		finishChapter3();
	} else {
		animate(10, 92, 119);
	}
}

// These commands are shared by several targets. The item overrides the
// target's usual verb, except for combinations with a dedicated action.
uint RunawayEngine::bedroomItemCommand(byte spot, byte item) const {
	if (spot == 1)
		return 20;
	if (spot == 2 || spot == 3)
		return 21;
	if (spot == 11)
		return 25;
	if (spot == 13)
		return 23;
	switch (item) {
	case kPaddle:
		if (spot != 10 && spot != 15)
			return 25;
		break;
	case kBoxingGloves:
		if (spot != 4 && spot != 10)
			return 30;
		break;
	case kEnvelope:
		if (spot == 6 || spot == 8 || spot == 9 || spot == 16)
			return 30;
		break;
	case kBoot:
		if (spot != 15)
			return 31;
		break;
	case kWireCutters:
		if (spot == 5 || spot == 6 || spot == 14 || spot == 15 || spot == 16)
			return 32;
		break;
	case kGlowStick:
		return 33;
	case kRope:
		if (spot != 10 && spot != 12)
			return 34;
		break;
	case kArrow:
	case kHook:
		if (spot != 6 && spot != 7 && spot != 16)
			return 35;
		break;
	case kDivingMask:
		return 36;
	case kCabinKeys:
		if (spot == 12 || spot == 14)
			return 27;
		break;
	case kLaptop:
	case kMobile:
		if (spot == 16)
			return 29;
		break;
	default:
		break;
	}
	switch (spot) {
	case 7: return 22;
	case 9: return 23;
	case 10: return 24;
	case 12: return 26;
	case 14: return 28;
	default: return 0;
	}
}

void RunawayEngine::bedroomItemAction(uint command) {
	const uint roll = _random.getRandomNumber(9);
	switch (command) {
	case 25: // Swat a fly with the paddle.
		if (roll < 7)
			inventoryLine(52, _random.getRandomBit());
		else
			speak(10000 + _random.getRandomBit() * 10);
		return;
	case 30:
		if (roll < 6) {
			inventoryLine(53, _random.getRandomNumber(_restoredContent ? 2 : 1));
			return;
		}
		break;
	case 31:
		if (roll >= 8) {
			inventoryLine(55, 0);
			if (!_state.flags[kTriedKicking] || _random.getRandomBit())
				inventoryLine(55, 1);
			_state.flags[kTriedKicking] = 1;
			return;
		}
		if (roll >= 5) {
			inventoryLine(53, 0);
			return;
		}
		break;
	case 32:
		if (roll < 5) {
			speak(10000 + _random.getRandomBit() * 10);
			return;
		}
		break;
	case 33:
	case 35:
		inventoryLine(command == 33 ? 57 : 59, _random.getRandomBit());
		return;
	case 34:
		if (roll < 6) {
			inventoryLine(58, 0);
			return;
		}
		break;
	case 36:
		if (roll < 5) {
			inventoryLine(60, 1 + _random.getRandomBit());
			return;
		}
		if (roll >= 8) {
			inventoryLine(60, 0);
			return;
		}
		break;
	default:
		refuse();
		return;
	}
	speak(11000 + _random.getRandomNumber(3) * 10);
}

void RunawayEngine::cabinBedroomAction(byte spot, Verb verb, byte item) {
	static const Common::Point targets[] = {
		{1230, 590}, {765, 715}, {170, 300}, {375, 410}, {457, 605}, {265, 430}, {1030, 320},
		{1125, 335}, {1090, 335}, {450, 245}, {865, 295}, {220, 170}, {1063, 340}, {925, 303},
		{775, 265}, {375, 600}
	};
	if (spot && spot <= ARRAYSIZE(targets) && (item || verb != kGo))
		walkInView(_state.position, runawayFacingTo(_state.position, targets[spot - 1]));

	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item) {
		const uint command = bedroomItemCommand(spot, item);
		if (spot == 4 && (item == kBoxingGloves || item == kCabinKeys))
			say(item == kBoxingGloves ? 9 : 10, 0);
		else if (spot == 5 && (item == kLaptop || item == kMobile))
			say(item == kLaptop ? 13 : 14, 0);
		else if (spot == 6 && item == kLaptop)
			useCabinLaptop(true);
		else if (spot == 6 && item == kMobile)
			say(18, 0);
		else if (spot == 7 && item == kPendant)
			speak(11000 + _random.getRandomNumber(3) * 10);
		else if (spot == 10 && item == kWireCutters)
			bedroomItemAction(32);
		else if (spot == 10 && (item == kRope || item == kDivingMask))
			say(item == kRope ? 30 : 31, 0);
		else if (spot == 11 && !flags[kTriedWindowItem]) {
			say(36, 0);
			flags[kTriedWindowItem] = 1;
		} else if ((spot == 12 || spot == 14) && item == kCabinKeys)
			say(39, 0);
		else if (spot == 15 && item == kBoot)
			speak(12000 + _random.getRandomNumber(3) * 10);
		else if (spot == 15 && (item == kPaddle || item == kBow))
			say(item == kPaddle ? 50 : 52, 0);
		else if (spot == 16 && (item == kMobile || item == kLaptop))
			say(item == kMobile ? 65 : 66, 0);
		else if (spot <= 3 || spot == 11)
			refuseDiscard();
		else if (command == 30 && item == kEnvelope)
			inventoryLine(54, 0);
		else if (command >= 30 || (command == 25 && item == kPaddle))
			bedroomItemAction(command);
		else if (spot == 9 || spot == 13 || spot == 14)
			refuseInsert();
		else if (spot == 7 || spot == 10 || spot == 12)
			refusePlacement();
		else
			refuse();
		return;
	}

	switch (spot) {
	case 1:
		if (!look) {
			walkTo(1231, 400, 4);
			animate(7);
			enterChapter3(3153);
		} else if (!flags[kSeenStairs]) {
			say(2, 0);
			say(2, 1);
			flags[kSeenStairs] = 1;
		} else {
			say(2, 2 + _random.getRandomBit());
		}
		break;
	case 2:
	case 3:
		if (look) {
			say(5, _random.getRandomNumber(2));
		} else {
			walkTo(spot == 2 ? 773 : 0, spot == 2 ? 621 : 293, spot == 2 ? 4 : 5);
			enterChapter3(spot == 2 ? 3091 : 3092);
		}
		break;
	case 4:
		if (look)
			say(7, 0);
		else
			useCabinLaptop(false);
		break;
	case 5:
		if (look) {
			say(11, flags[kCallsMade] ? _random.getRandomNumber(2) : 0);
			flags[kSeenBedsidePhone] = 1;
		} else {
			walkTo(537, 565, 5);
			if (!flags[kCallsMade]) {
				if (!flags[kSeenBedsidePhone])
					say(11, 0);
				flags[kSeenBedsidePhone] = 1;
				say(12, 0);
			}
			animate(10, 120, 144);
			if (flags[kCallsMade] < 3)
				++flags[kCallsMade];
			phoneCall();
		}
		break;
	case 6:
		if (!look) {
			say(16, flags[kFoundLaptop] ? _random.getRandomBit() : 0);
		} else if (!flags[kSeenTransformer]) {
			say(15, 0);
			if (!flags[kFoundLaptop])
				say(15, 1);
			flags[kSeenTransformer] = 1;
		} else {
			say(15, _random.getRandomBit() ? 2 : 0);
		}
		break;
	case 7:
		if (flags[kTakenPendant]) {
			if (!look) {
				say(20, 3 + _random.getRandomBit());
			} else if (!flags[kReadTrophy]) {
				say(19, 1);
				walkInView(_state.position, 4);
				say(19, 2);
				flags[kReadTrophy] = 1;
			} else {
				say(19, 3 + _random.getRandomBit());
			}
		} else if (look) {
			say(19, 0);
			flags[kNoticedPendant] = 1;
		} else if (!flags[kNoticedPendant]) {
			say(20, 0);
			walkTo(1017, 338, 0);
			say(20, 1);
			flags[kNoticedPendant] = 1;
		} else {
			walkTo(1017, 338, 0);
			playPlayerFrames(94, 96);
			flags[kTakenPendant] = 1;
			take(kPendant, lineId(20, 2));
			playPlayerFrames(96, 94);
		}
		break;
	case 8:
		if (!look && flags[kTriedBedroomPhoto] == 2 && _random.getRandomNumber(4) < 2)
			speak(11000 + _random.getRandomNumber(3) * 10);
		else
			repeatLine(look ? kSeenBedroomPhoto : kTriedBedroomPhoto, look ? 23 : 24, look ? 3 : 2);
		break;
	case 9:
		if (look) {
			repeatLine(kSeenSmallBox, 25, 2);
		} else if (!flags[kTriedSmallBox]) {
			say(26, 0);
			say(26, 1);
			flags[kTriedSmallBox] = 1;
		} else if (flags[kTriedSmallBox] == 1) {
			say(41, 2);
			flags[kTriedSmallBox] = 2;
		} else {
			const uint roll = _random.getRandomNumber(9);
			if (roll < 3)
				say(26, 2);
			else if (roll < 6)
				speak(15000 + _random.getRandomBit() * 10);
			else
				say(26, 0);
		}
		break;
	case 10:
		if (look) {
			const bool repeat = flags[kSeenCabinBed];
			say(28, repeat ? 1 : 0);
			if (repeat)
				say(28, 2);
			flags[kSeenCabinBed] = 1;
		} else {
			if (flags[kCabinBedAction])
				say(29, 1);
			else
				say(29, flags[kTriedMakingBed] == 2 && _random.getRandomNumber(9) >= 6 ? 2 : 0);
			advanceCabinCommand(kTriedMakingBed, kCabinBedAction, 2);
		}
		break;
	case 11:
		if (look && !flags[kCabinWindowAction]) {
			say(34, 0);
			if (!flags[kSeenCabinWindow] || _random.getRandomBit())
				say(34, 1);
			if (!flags[kSeenCabinWindow]) {
				flags[kSeenCabinWindow] = 1;
				_commandTime = _time;
			}
		} else if (look) {
			say(34, 2 + _random.getRandomBit());
		} else if (flags[kTriedWindowItem] && !flags[kTriedCabinWindow]) {
			say(35, 0);
			flags[kTriedCabinWindow] = 1;
		} else {
			tryCabinWindow();
		}
		break;
	case 12:
		if (look) {
			repeatLine(kSeenCabinWardrobe, 37, 3);
		} else {
			byte &attempt = flags[kTriedCabinWardrobe];
			if (flags[kCabinWardrobeAction])
				say(38, 2);
			else
				say(38, attempt < 2 ? attempt : _random.getRandomNumber(9) >= 6);
			if (attempt < 3) {
				++attempt;
				flags[kCabinWardrobeAction] = attempt == 2;
			}
		}
		break;
	case 13:
		if (!flags[kSeenDresser]) {
			say(41, 0);
			say(41, 1);
			flags[kSeenDresser] = 1;
			_commandTime = _time;
			if (!look)
				say(42, 0);
		} else if (look) {
			say(41, flags[kSeenDresser] == 1 ? 2 : 1 + _random.getRandomBit());
			flags[kSeenDresser] = 2;
		} else {
			say(42, flags[kDresserAction] + 1);
			advanceCabinCommand(kTriedDresser, kDresserAction, 5);
		}
		break;
	case 14:
		if (look) {
			say(44, _random.getRandomNumber(2));
		} else {
			if (!flags[kBoxesAction] && flags[kTriedBoxes] == 2 && _random.getRandomNumber(9) >= 6)
				speak(15000 + _random.getRandomBit() * 10);
			else
				say(45, flags[kBoxesAction]);
			advanceCabinCommand(kTriedBoxes, kBoxesAction, 2);
		}
		break;
	case 15:
		repeatLine(look ? kSeenFootball : kTriedBall, look ? 48 : 49, look ? 3 : 2);
		break;
	case 16:
		say(look ? 63 : 64, look ? _random.getRandomBit() : 0);
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
