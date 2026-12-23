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

#include "common/debug.h"
#include "common/system.h"
#include "common/translation.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

void RunawayEngine::startChapter3(int boot) {
	_state.items.push_back(kShades);
	_state.items.push_back(kMobile);
	_state.items.push_back(kNote);
	byte *flags = _state.flags;

	// Direct entries also allow testing the two close-ups and the later bathroom visit.
	switch (boot) {
	case 3021:
		flags[kBennettAway] = 1;
		enter(kCabinBedroom, Common::Point(220, 245), 7);
		animate(9, 0, 28);
		_animation = 9;
		_frame = 29;
		say(0, 0);
		animate(9, 47, 55);
		walkInView(_state.position, 4);
		say(0, 1);
		say(0, 2);
		break;
	case 3022:
		enter(kCabinBedroom, Common::Point(1231, 400), 0);
		animate(8, 16);
		break;
	case 3023:
		enter(kCabinBedroom, Common::Point(35, 268), 3);
		walkTo(155, 280, 3);
		break;
	case 3024:
		enter(kCabinBedroom, Common::Point(780, 585), 0);
		walkTo(765, 550, 0);
		break;
	case 3025:
		flags[kBennettAway] = flags[kGabboAtBridge] = flags[kFoundLaptop] = 1;
		_state.items.push_back(kLaptop);
		_state.items.push_back(kDivingMask);
		_state.items.push_back(kBoxingGloves);
		enter(kCabinBedroom, Common::Point(537, 565), 5);
		break;
	case 3020:
		flags[kBennettAway] = flags[kAskedSheriff] = 1;
		enter(kCabinBedroom, Common::Point(650, 545), 4);
		break;
	case 3030:
		flags[kSeenBedsidePhone] = flags[kCallsMade] = 1;
		phoneCall();
		break;
	case 3060:
	case 3061:
	case 3062:
	case 3063:
		enter(kUnderCabinet, Common::Point(), 0);
		if (boot == 3061) {
			animate(5, 0, 22);
			_animation = 5;
			_frame = 23;
			say(0, 0);
			animate(5, 27);
			playMovieRange("DATAVC02.000", 1, 99);
			say(0, 1);
		} else if (boot == 3062 || boot == 3063) {
			_held = boot == 3062 ? kHook : kPaddle;
			_state.items.push_back(kPaddle);
			_state.items.push_back(kHook);
		}
		break;
	case 3070:
		enter(kCabinBathroom, Common::Point(868, 455), 3);
		break;
	case 3071:
		enter(kCabinBathroom, Common::Point(1345, 575), 5);
		walkTo(1065, 535, 7);
		break;
	case 3072:
		flags[kGabboAtBridge] = 1;
		enterBathroom();
		break;
	case 3012:
	case 3013:
		flags[kSeenBackPorch] = 1;
		if (boot == 3012) {
			enter(kCabinExterior, Common::Point(1160, 264), 3);
			walkTo(1219, 282, 4);
		} else {
			enter(kCabinExterior, Common::Point(1500, 231), 3);
			walkTo(1547, 236, 3);
		}
		break;
	case 3014:
		// Returning from the shed after Gabbo has moved to the bridge.
		flags[kTakenCabinKeys] = flags[kVisitedShed] = flags[kTakenCutters] = 1;
		flags[kBennettAway] = flags[kGabboAtBridge] = flags[kSeenBackPorch] = 1;
		_state.items.push_back(kCabinKeys);
		enter(kCabinExterior, Common::Point(1596, 230), 5);
		walkTo(1582, 233, 5);
		break;
	default:
		enter(kCabinExterior, Common::Point(1434, 268), boot == kCabinExterior ? 7 : 3);
		if (boot != kCabinExterior) {
			animate(16);
			walkTo(1462, 278, 3);
		}
		break;
	}
}

void RunawayEngine::chapter3Exit(uint entrance) {
	// Keep the current room playable until the connecting rooms are available.
	debug("Runaway 3: unimplemented entrance %u", entrance);
	if (running())
		_system->displayMessageOnOSD(_("This part of the game is not yet supported."));
}

byte RunawayEngine::chapter3Spot(byte spot) const {
	const byte *flags = _state.flags;
	if (_state.room == kCabinExterior) {
		const bool gabbo = flags[kGabboAtBridge];
		switch (spot) {
		case 2: return flags[kSeenPadlock] && !flags[kTakenCabinKeys] ? 11 : 2;
		case 3:
		case 4: return flags[kSeenBackPorch] ? spot : 0;
		case 5: return gabbo ? 12 : 5;
		case 6: return gabbo ? 6 : flags[kSeenBackPorch] ? 4 : 0;
		case 7: return flags[kBennettAway] ? 0 : 7;
		case 9: return 0;
		case 13: return gabbo ? 13 : 0;
		case 14: return gabbo ? 6 : 1;
		case 15: return flags[kBennettAway] ? 2 : 7;
		}
	} else if (_state.room == kCabinBedroom) {
		if ((spot == 4 && !flags[kLaptopConnected]) || (spot == 6 && flags[kLaptopConnected]))
			return 0;
	} else if (_state.room == kUnderCabinet) {
		if (spot == 3 && flags[kTakenEnvelope])
			return 0;
	} else if (_state.room == kCabinBathroom) {
		if (!flags[kGabboAtBridge] && (spot == 2 || spot == 5 || spot == 10))
			return 0;
	}
	return spot;
}

uint RunawayEngine::chapter3Command(byte spot, Verb verb) const {
	const byte *flags = _state.flags;
	switch (_state.room) {
	case kCabinExterior:
		if (verb == kUse && (spot == 6 || spot == 7))
			return 20;
		if (verb == kUse && spot == 13)
			return 22;
		if (spot == 4 && verb == kGo)
			return 3;
		break;
	case kCabinBedroom:
		if (spot == 3 && verb == kGo)
			return 20;
		if (spot == 11 && verb == kLook)
			return flags[kSeenCabinWindow] ? 27 : 26;
		if (verb == kUse) {
			switch (spot) {
			case 7: return flags[kNoticedPendant] && !flags[kTakenPendant] ? 23 : 22;
			case 10: return 24 + flags[kTriedMakingBed] % 2;
			case 12: return 28 + (flags[kTriedCabinWardrobe] == 2);
			case 13: return 32 + (flags[kSeenDresser] != 0) + flags[kTriedDresser] % 5;
			case 14: return 30 + flags[kTriedBoxes] % 2;
			}
		}
		break;
	case kUnderCabinet:
		if (spot == 2 && verb == kUse && flags[kTakenCabinKeys])
			return 10;
		break;
	case kCabinBathroom:
		if (spot == 8 && verb == kLook)
			return 23 + flags[kSeenPictures] % 4;
		if (verb == kUse) {
			switch (spot) {
			case 2: return 32 + (flags[kTakenLight] ? flags[kTriedArmyChest] : 0);
			case 4: return 20 + flags[kTriedGinaSuitcase];
			case 9: return flags[kSeenToilet] == 2 ? 29 + flags[kTriedToilet] : 27 + flags[kSeenToilet];
			}
		}
		break;
	default:
		break;
	}
	return spot;
}

Common::U32String RunawayEngine::cabinItemCommand(byte spot, byte item) const {
	// The archive stores reusable commands separately from the exact
	// item/target pairs. A command can change after the first interaction.
	const byte *flags = _state.flags;
	const uint room = roomNumber(_state.room);
	uint command = 0;
	switch (_state.room) {
	case kCabinExterior:
		switch (spot) {
		case 2:
		case 11:
			if (item == kWireCutters && !flags[kVisitedShed])
				return _strings.caption(3, room, 20, item);
			return _strings.caption(3, room, 2, (item == kCabinKeys ? 27 : 25) + flags[kVisitedShed]);
		case 3:
		case 4: command = 26; break;
		case 5:
		case 12: command = flags[kTalkedUnderBridge] ? 28 : 27; break;
		case 6:
		case 7: command = 25; break;
		default: command = spot; break;
		}
		break;
	case kCabinBedroom:
		command = bedroomItemCommand(spot, item);
		if (command == 25 && item == kPaddle && spot != 11)
			return _strings.caption(3, room, command, item);
		if (command == 30 && item == kBoxingGloves)
			return _strings.caption(3, room, command, item);
		break;
	case kUnderCabinet:
		if (spot == 2)
			return _strings.caption(3, room, spot, flags[kTakenCabinKeys] ? 21 : item == kPaddle ? 20 : 22);
		return _strings.caption(3, room, spot, 20);
	case kCabinBathroom:
		if (item == kDivingMask && (spot == 4 || spot == 5 || spot == 6 || spot >= 8))
			command = 22;
		else if (item == kGlowStick && (spot == 4 || spot == 5 || spot == 6 || spot == 8 || spot == 10))
			command = 29;
		else if (spot == 4 || spot == 8) {
			switch (item) {
			case kBoot: command = 26; break;
			case kBoxingGloves: command = 27; break;
			case kWireCutters: command = 28; break;
			case kHook:
			case kArrow: command = 28; break;
			case kRope: command = spot == 4 ? 30 : 0; break;
			default: command = spot == 4 ? 24 : 0; break;
			}
		} else {
			static const byte commands[] = {0, 31, 24, 23, 24, 25, 32, 33, 0, 21, 25};
			if (spot < ARRAYSIZE(commands))
				command = commands[spot];
			if (spot == 9 && flags[kSeenToilet] && !flags[kTriedDiscarding])
				command = 20;
		}
		break;
	default:
		break;
	}
	return command ? _strings.caption(3, room, command, 25) : Common::U32String();
}

uint32 RunawayEngine::chapter3Hint(int &image) {
	byte *flags = _state.flags;
	auto hint = [&](byte step, int first, int repeat) {
		image = flags[kLastHint] == step + 1 ? repeat : first;
		flags[kLastHint] = step + 1;
		return 396000 + step * 10;
	};

	if (flags[kFoundLaptop]) {
		if (!flags[kLaptopConnected])
			return hint(30, -1, 10);
		return flags[kReadGloves] ? hint(32, 16, 16) : hint(31, 16, 16);
	}
	if (flags[kGabboAtBridge])
		return flags[kTakenLight] ? hint(23, -1, 13) : hint(22, -1, 12);
	if (_state.room == kCabinBedroom || flags[kTakenPendant]) {
		if (!flags[kTakenPendant])
			return hint(15, -1, 10);
		if (!flags[kReadPendant])
			return hint(16, 11, 11);
		return flags[kReportedNickname] ? hint(21, 9, 11) : hint(20, -1, 9);
	}
	if (flags[kTakenCabinKeys])
		return hint(10, 5, 5);
	if (hasItem(kHook))
		return hint(6, -1, 4);
	if (flags[kTakenEnvelope])
		return flags[kTakenCutters] ? hint(5, 3, 3) : hint(4, -1, -1);
	if (_state.room == kUnderCabinet || hasItem(kPaddle))
		return hint(3, -1, -1);
	return flags[kSeenPadlock] || flags[kSeenBackPorch] ? hint(1, 1, 1) : hint(0, -1, 0);
}

// The cabin has distinct sets of replies for throwing something away,
// putting it into a container and leaving it on another object.
void RunawayEngine::refuseDiscard() {
	const uint roll = _random.getRandomNumber(44);
	if (roll < 5)
		speak(17000);
	else if (roll < 15)
		inventoryLine(61, _random.getRandomBit());
	else if (roll < 20)
		inventoryLine(61, 2);
	else if (roll < 30)
		inventoryLine(61, 3);
	else if (roll < 35)
		inventoryLine(61, 4 + _random.getRandomBit());
	else
		speak(11000 + _random.getRandomNumber(3) * 10);
}

void RunawayEngine::refuseInsert() {
	const uint roll = _random.getRandomNumber(49);
	if (roll < 5)
		speak(17000);
	else if (roll < 15)
		inventoryLine(61, 3 + _random.getRandomBit());
	else if (roll < 25)
		inventoryLine(62, 0);
	else if (roll < 35)
		inventoryLine(62, 1 + _random.getRandomBit());
	else
		speak(11000 + _random.getRandomNumber(3) * 10);
}

void RunawayEngine::refusePlacement() {
	const uint roll = _random.getRandomNumber(49);
	if (roll < 5)
		speak(17000);
	else if (roll < 10)
		inventoryLine(61, 3);
	else if (roll < 16)
		inventoryLine(61, 4);
	else if (roll < 20)
		inventoryLine(62, 1);
	else if (roll < 30)
		inventoryLine(63, _random.getRandomBit());
	else if (roll < 36)
		speak(11000 + _random.getRandomNumber(3) * 10);
	else
		speak(12010);
}

void RunawayEngine::examineChapter3(byte item) {
	byte *flags = _state.flags;
	uint variant = 0, extra = 0;
	auto next = [&](Flag flag, uint count) {
		byte &index = flags[flag];
		return index < count ? index++ : _random.getRandomNumber(count - 1);
	};

	switch (item) {
	case kShades:
		variant = next(kExaminedShades, 3);
		break;
	case kMobile:
		variant = next(kExaminedMobile, 2);
		break;
	case kEnvelope:
		variant = flags[kOpenedEnvelope] ? 2 : next(kExaminedEnvelope, 2);
		break;
	case kArrow:
		variant = flags[kTiedArrow] ? 2 : next(kExaminedArrow, 2);
		break;
	case kHook:
		variant = flags[kTakenCabinKeys] ? 2 : _random.getRandomBit();
		break;
	case kCabinKeys:
		variant = _random.getRandomNumber(2);
		break;
	case kGlowStick:
		if (flags[kExaminedLight] == 2) {
			variant = extra = 1;
			flags[kExaminedLight] = 3;
		} else {
			variant = next(kExaminedLight, 2);
		}
		break;
	case kRope:
		variant = next(kExaminedRope, 2);
		break;
	case kBow:
		variant = next(kExaminedBow, 2);
		break;
	case kBoot:
		if (!flags[kFoundLaptop]) {
			inventoryLine(11, 0);
			playMovie("DATAVC00.000", 883, lineId(11, 1, true));
			flags[kFoundLaptop] = 1;
			_state.items.push_back(kLaptop);
			return;
		}
		variant = 2 + _random.getRandomBit();
		break;
	case kDivingMask:
		variant = next(kExaminedMask, 2);
		break;
	case kBoxingGloves:
		variant = flags[kReadGloves] ? 2 : next(kExaminedGloves, 2);
		break;
	case kPendant:
		if (flags[kReportedNickname] || flags[kGabboAtBridge])
			variant = _random.getRandomBit() ? 2 + _random.getRandomBit() : 0;
		else
			extra = 1;
		flags[kReadPendant] = 1;
		break;
	case kPaddle:
		variant = flags[kTakenEnvelope] ? 2 : next(kExaminedPaddle, 2);
		break;
	case kNote:
		if (!flags[kSeenChapmanNote]) {
			extra = 8;
			flags[kSeenChapmanNote] = 1;
		} else {
			variant = _random.getRandomBit() ? 3 : 6;
			extra = 2;
		}
		break;
	default:
		variant = _random.getRandomBit();
		break;
	}

	// The close-up reel has an extra shot of the pendant, separate from its icon.
	static const uint16 first[] = {
		0, 1, 99, 197, 295, 491, 589, 687, 785, 883, 981, 1177, 1275, 1373, 1475, 1671, 1769, 1867
	};
	const uint start = item == kArrow && flags[kTiedArrow] ? 393 : first[item];
	const uint hold = item == kWireCutters ? 50 : 48;
	playMovie("DATAVC00.000", start, lineId(item, variant, true), hold, 2 * hold + 1, extra);
}

void RunawayEngine::combineChapter3(byte item) {
	const byte a = MIN(_held, item);
	const byte b = MAX(_held, item);
	byte *flags = _state.flags;
	if (a == kArrow && b == kRope) {
		speak(5000);
		flags[kTiedArrow] = 1;
		removeItem(kRope);
		playMovie("DATAVC00.000", 393, 6010);
	} else if (a == kDivingMask && b == kBoxingGloves) {
		inventoryLine(18, 0);
		flags[kReadGloves] = 1;
	} else if (a == kEnvelope && b == kDivingMask) {
		for (uint i = 0; i < 3; ++i)
			inventoryLine(19, i);
		flags[kOpenedEnvelope] = 1;
	} else if (a == kMobile && b == kLaptop) {
		inventoryLine(22, 0);
	} else if (a == kEnvelope && b == kNote) {
		inventoryLine(62, _random.getRandomBit() ? 0 : 2);
	} else if (a == kEnvelope && b == kGlowStick) {
		inventoryLine(27, 0);
	} else if (a == kGlowStick && b == kBoxingGloves) {
		inventoryLine(28, 0);
	} else if (a == kArrow && b == kBow) {
		inventoryLine(32, 0);
	} else if (a == kEnvelope || b == kEnvelope) {
		inventoryLine(24, _random.getRandomBit());
	} else if (a == kDivingMask || b == kDivingMask) {
		inventoryLine(21, 0);
	} else {
		refuse();
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
