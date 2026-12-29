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

void RunawayEngine::startChapter3(int boot) {
	// Chapter 3 uses its own flags. Keep the hospital flags and set aside
	// Brian's inventory until the end of the cabin investigation.
	_state.hospitalItems = Common::move(_state.items);
	_state.items.clear();
	_state.flags[kLastHint] = _state.flags[kHintImage] = 0;
	_state.items.push_back(kShades);
	_state.items.push_back(kMobile);
	_state.items.push_back(kNote);
	if (boot == 3) {
		// The reply belongs to the incinerator's dialogue bank.
		const int index = _audio.findLine(20500410);
		_npc = true;
		_speaking = index >= 0 && _audio.playLine(index, _subtitle);
		showChapterTitle(3);
		_audio.stopSpeech();
		_speaking = false;
		_subtitle.clear();
		enterChapter3(3154);
		return;
	}

	// Supply the prerequisites for direct entry into later parts of the chapter.
	byte *flags = _state.flags;
	flags[kEnteredCabin] = boot != 3154;
	if (boot == 3014 || boot == 3025 || boot == 3072)
		flags[kGabboAtBridge] = 1;
	if (boot == 3014 || boot == 3158 || (boot >= 3020 && boot <= 3030) || (boot >= 3090 && boot <= 3092) ||
			boot == 3072 || boot == 3120 || boot == 3121) {
		flags[kBennettAway] = flags[kAskedForKeys] = flags[kTakenEnvelope] = flags[kOpenedEnvelope] = 1;
		flags[kTakenCabinKeys] = flags[kVisitedShed] = flags[kTakenCutters] = flags[kTakenMask] = flags[kTakenHook] = 1;
		flags[kSeenBackPorch] = flags[kTakenPaddle] = 1;
		_state.items.push_back(kCabinKeys);
		_state.items.push_back(kDivingMask);
	}
	if (boot == 3020 || boot == 3030)
		flags[kSheriffTopic] = 4;
	if (boot == 3025) {
		flags[kFoundLaptop] = flags[kTakenGloves] = 1;
		_state.items.push_back(kLaptop);
		_state.items.push_back(kBoxingGloves);
	}
	if (boot == 3030)
		flags[kSeenBedsidePhone] = flags[kCallsMade] = 1;
	if (boot == 3090 || boot == 3091 || boot == 3092 || boot == 3120 || boot == 3121)
		flags[kEnteredCabinBedroom] = 1;
	if ((boot >= 3060 && boot <= 3063) || boot == 3155 || boot == 3157)
		flags[kAskedForKeys] = 1;
	if (boot == 3062 || boot == 3063) {
		flags[kTakenPaddle] = flags[kTakenHook] = 1;
		_state.items.push_back(kPaddle);
		_state.items.push_back(kHook);
	}
	if (boot == 3120 || boot == 3121)
		enter(kCabinBedroom, Common::Point(650, 545), 4);
	enterChapter3(boot);
}

void RunawayEngine::enterChapter3(uint entrance) {
	if (!running())
		return;
	byte *flags = _state.flags;
	if (entrance >= 3020 && entrance <= 3025)
		flags[kEnteredCabinBedroom] = 1;
	switch (entrance) {
	case 3021:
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
		enter(kCabinBedroom, Common::Point(537, 565), 5);
		break;
	case 3020:
		enter(kCabinBedroom, Common::Point(650, 545), 4);
		break;
	case 3030:
		phoneCall();
		break;
	case 3060:
	case 3061:
	case 3062:
	case 3063:
		enter(kUnderCabinet, Common::Point(), 0);
		if (entrance == 3061 && !flags[kAskedForKeys]) {
			flags[kAskedForKeys] = 1;
			playMusicCue(11);
			animate(5, 0, 22);
			_animation = 5;
			_frame = 23;
			say(0, 0);
			animate(5, 27);
			playMovieRange("DATAVC02.000", 1, 99);
			say(0, 1);
			animate(5, 10, 0);
			enterCabin(3157);
		} else if (entrance != 3060) {
			animate(5, 0, 10);
			if (entrance == 3062 || entrance == 3063)
				_held = entrance == 3062 ? kHook : kPaddle;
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
		enterBathroom();
		break;
	case 3012:
	case 3013:
		flags[kSeenBackPorch] = 1;
		if (entrance == 3012) {
			enter(kCabinExterior, Common::Point(1160, 264), 3);
			walkTo(1219, 282, 4);
		} else {
			enter(kCabinExterior, Common::Point(1500, 231), 3);
			walkTo(1547, 236, 3);
		}
		break;
	case 3014:
		enter(kCabinExterior, Common::Point(1596, 230), 5);
		walkTo(1582, 233, 5);
		break;
	case 3010:
	case 3011:
		enter(kCabinExterior, Common::Point(1434, 268), entrance == 3010 ? 7 : 3);
		if (entrance == 3011) {
			animate(16);
			walkTo(1462, 278, 3);
		}
		break;
	case 3080:
		talkToBennett();
		break;
	case 3090:
		enter(kCabinHallway, Common::Point(900, 540), 0);
		break;
	case 3091:
		enter(kCabinHallway, Common::Point(88, 574), 1);
		walkTo(395, 522, 3);
		break;
	case 3092:
		enter(kCabinHallway, Common::Point(1528, 585), 7);
		walkTo(1362, 554, 5);
		break;
	case 3100:
	case 3101:
	case 3102:
	case 3103:
		flags[kSeenBackPorch] = 1;
		if (entrance == 3101) {
			enter(kBackPorch, Common::Point(751, 340), 5);
			animate(12);
		} else if (entrance == 3102) {
			enter(kBackPorch, Common::Point(1379, 381), 5);
			walkTo(1080, 411, 5);
		} else if (entrance == 3103) {
			enter(kBackPorch, Common::Point(560, 347), 5);
			walkTo(391, 380, 3);
		} else {
			enter(kBackPorch, Common::Point(220, 515), 3);
		}
		break;
	case 3110:
	case 3111:
		enter(kShed, Common::Point(), 0);
		if (!flags[kVisitedShed] && entrance == 3111) {
			playMovieRange("DATAVC12.000", 1, 175);
			say(0, 0);
		} else {
			animate(4, 0, 17);
			animate(4, 18, 30);
			if (flags[kSeenRaincoat] && !flags[kAskedConference]) {
				byte &visits = flags[kRaincoatVisits];
				if (!visits || visits == 2 || visits == 5)
					say(0, !visits ? 10 : visits == 2 ? 11 : 12);
				if (++visits == 6)
					visits = 3;
			}
		}
		flags[kVisitedShed] = 1;
		break;
	case 3120:
	case 3121:
		talkToSheriff();
		break;
	default:
		enterCabin(entrance);
		break;
	}
}

void RunawayEngine::finishChapter3() {
	if (running())
		startChapter4();
}

bool RunawayEngine::sheriffAvailable() const {
	return isChapter3(_state.room) && _state.flags[kEnteredCabinBedroom] && !_state.flags[kGabboAtBridge];
}

byte RunawayEngine::chapter3Spot(byte spot) const {
	const byte *flags = _state.flags;
	if (_state.room == kCabinInterior) {
		if (((spot == 2 || spot == 29) && !flags[kAskedForKeys]) || (spot == 5 && flags[kTakenGloves]) ||
				(spot == 7 && flags[kGabboAtBridge]))
			return 0;
	} else if (_state.room == kCabinHallway) {
		if (spot == 9 || (spot == 6 && flags[kTakenBow]))
			return 0;
	} else if (_state.room == kBackPorch) {
		if (spot == 8)
			return flags[kTakenHook] ? 0 : 5;
	} else if (_state.room == kShed) {
		if (spot == 2 && flags[kTakenMask])
			return 0;
		if (spot == 3 && flags[kTakenRope])
			return 12;
	} else if (_state.room == kCabinExterior) {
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

// These commands initially advance on each click. After the last reply
// the room timer takes over, even while the cursor is over another object.
void RunawayEngine::advanceCabinCommand(Flag tried, Flag action, byte count) {
	byte *flags = _state.flags;
	if (flags[tried] < count)
		flags[action] = ++flags[tried] % count;
}

void RunawayEngine::updateCabinCommands() {
	byte *flags = _state.flags;
	if (_state.room == kCabinBedroom) {
		if (flags[kTriedMakingBed] == 2)
			flags[kCabinBedAction] ^= 1;
		if (flags[kSeenCabinWindow])
			flags[kCabinWindowAction] ^= 1;
		if (flags[kTriedCabinWardrobe] == 3)
			flags[kCabinWardrobeAction] ^= 1;
		if (flags[kTriedDresser] == 5)
			flags[kDresserAction] = (flags[kDresserAction] + 1) % 5;
		if (flags[kTriedBoxes] == 2)
			flags[kBoxesAction] ^= 1;
	} else if (_state.room == kCabinBathroom) {
		if (flags[kTriedGinaSuitcase] == 2)
			flags[kGinaSuitcaseAction] = (flags[kGinaSuitcaseAction] + 1) % 3;
		if (flags[kSeenPictures] == 4)
			flags[kPicturesAction] = (flags[kPicturesAction] + 1) % 4;
		if (flags[kTriedArmyChest] == 3)
			flags[kArmyChestAction] = (flags[kArmyChestAction] + 1) % 3;
		if (flags[kTriedToilet] == 3)
			flags[kToiletAction] = (flags[kToiletAction] + 1) % 3;
		if (flags[kTriedDiscarding] == 2)
			flags[kDiscardAction] ^= 1;
	} else if (_state.room == kCabinInterior) {
		if (flags[kPaperAlternatives]) {
			static const byte alternatives[] = {0, 1, 1, 2, 3};
			flags[kTriedPaper] = alternatives[_random.getRandomNumber(4)];
		}
		flags[kCoffeeAction] = _random.getRandomNumber(2);
	}
}

uint RunawayEngine::chapter3Command(byte spot, Verb verb) const {
	const byte *flags = _state.flags;
	switch (_state.room) {
	case kCabinHallway:
		if ((spot == 1 || spot == 2) && verb == kGo)
			return 15;
		if (spot == 4 || spot == 5)
			return verb == kLook ? 18 : 16;
		if (spot == 7 && verb == kUse && flags[kTakenArrows])
			return 17;
		break;
	case kBackPorch:
		if (spot == 4)
			return flags[kWellLid] == 2 ? 11 : 10;
		break;
	case kShed:
		if (spot == 4 && verb == kUse)
			return 20 + flags[kShedCrate];
		break;
	case kCabinInterior:
		if (verb == kUse) {
			if (spot == 16)
				return !flags[kBennettAway] && flags[kCabinStairs] ? 31 : 40;
			if (spot == 17 || spot == 18) {
				static const byte commands[] = {39, 39, 32, 33};
				return commands[flags[kTriedPaper]];
			}
			if (spot == 23 && flags[kTakenPaddle])
				return 34;
			if (spot == 26) {
				if (!flags[kBennettAway] && !flags[kOfferedCoffee])
					return 38;
				const bool away = flags[kBennettAway];
				const byte tried = flags[away ? kTriedMakingCoffee : kTriedCoffee];
				if (tried == 1 || (tried == 2 && flags[kCoffeeAction] != (away ? 2 : 0)))
					return 36;
				return away ? 37 : 35;
			}
		}
		break;
	case kCabinExterior:
		if (verb == kUse && (spot == 6 || spot == 7))
			return 20;
		if (verb == kUse && spot == 13)
			return 21 + _sinkholeAction;
		if (spot == 4 && verb == kGo)
			return 3;
		break;
	case kCabinBedroom:
		if ((spot == 2 || spot == 3) && verb == kGo)
			return 20;
		if (spot == 11 && verb == kLook)
			return 26 + flags[kCabinWindowAction];
		if (verb == kUse) {
			switch (spot) {
			case 6:
			case 16: return 21;
			case 7: return flags[kNoticedPendant] && !flags[kTakenPendant] ? 23 : 22;
			case 10: return 24 + flags[kCabinBedAction];
			case 12: return 28 + flags[kCabinWardrobeAction];
			case 13: return 32 + (flags[kSeenDresser] != 0) + flags[kDresserAction];
			case 14: return 30 + flags[kBoxesAction];
			}
		}
		break;
	case kUnderCabinet:
		if (spot == 2 && verb == kUse && flags[kTakenCabinKeys])
			return 10;
		break;
	case kCabinBathroom:
		if (spot == 8 && verb == kLook)
			return 23 + flags[kPicturesAction];
		if (verb == kUse) {
			switch (spot) {
			case 2: return 32 + flags[kArmyChestAction];
			case 4: return 20 + flags[kGinaSuitcaseAction];
			case 9: return flags[kSeenToilet] == 2 ? 29 + flags[kToiletAction] : 27 + flags[kSeenToilet];
			}
		}
		break;
	default:
		break;
	}
	return spot;
}

Common::U32String RunawayEngine::cabinInventoryCommand(byte item) const {
	// Most combinations use a template for the selected item. Some targets
	// replace it with a different verb or reverse the two arguments.
	const bool device = _held == kMobile || _held == kCabinKeys || _held == kLaptop;
	if (item == kDivingMask && (_held == kBoxingGloves || _held == kEnvelope))
		return _strings.caption(6, 0, 25, 26);
	if (item == kEnvelope && (device || _held == kArrow || _held == kHook || _held >= kWireCutters) && _held != kBoxingGloves)
		return _strings.caption(6, 0, 25, 31);
	if (item == kGlowStick && (device || _held == kEnvelope || _held == kBoxingGloves || _held == kPendant))
		return _strings.caption(6, 0, 25, 34);
	if (item == kBow && (device || _held == kWireCutters || _held == kPendant))
		return _strings.caption(6, 0, 25, 37);
	if (item == kBoot && device)
		return _strings.caption(6, 0, 26, 25);
	if ((_held == kMobile && item == kLaptop) || (_held == kLaptop && item == kMobile))
		return _strings.caption(6, 0, 25, 30);
	if (_held == kArrow && item == kRope)
		return _strings.caption(6, 0, 25, 27);
	if (_held == kRope && item == kArrow)
		return _strings.caption(6, 0, 25, 28);
	if (device || (_held == kArrow && item == kBow) || (_held == kEnvelope && (item == kHook || item == kPaddle)))
		return _strings.caption(6, 0, _held, item);

	static const byte verbs[] = {0, 29, 0, 32, 33, 33, 0, 35, 36, 0, 38, 26, 25, 28, 29, 30, 31, 32};
	return _strings.caption(6, 0, _held >= kBoot && _held != kDivingMask ? 26 : 25, verbs[_held]);
}

Common::U32String RunawayEngine::cabinItemCommand(byte spot, byte item) const {
	// The archive stores reusable commands separately from the exact
	// item/target pairs. A command can change after the first interaction.
	const byte *flags = _state.flags;
	const uint room = roomNumber(_state.room);
	Common::U32String custom = _strings.caption(3, room, spot, item);
	if (!custom.empty()) {
		if (_state.room == kCabinBedroom && spot == 15 && item == kBoot)
			custom.replace('#', '@');
		return custom;
	}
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
		if (!command)
			return Common::U32String();
		if (command == 25 && item == kPaddle && spot != 11)
			return _strings.caption(3, room, command, item);
		custom = _strings.caption(3, room, command, command == 30 && item == kBoxingGloves ? item : 25);
		// In these one-argument templates # names the object in the room.
		if (command == 27 || (command == 30 && item == kBoxingGloves) || (command >= 32 && command <= 34))
			custom.replace('#', '@');
		return custom;
	case kCabinHallway:
		if (spot <= 3)
			command = 15;
		else if (spot == 4 || spot == 5)
			command = 16;
		else if (spot == 7 && item != kBow)
			command = 17;
		else if (spot == 8 && (item == kArrow || item == kHook || item == kWireCutters))
			command = 8;
		break;
	case kBackPorch: {
		uint action = 20;
		if (spot == 4) {
			const bool open = flags[kWellLid] == 2;
			if (item == kGlowStick && open)
				action = 21;
			else if (item == kArrow || item == kHook)
				action = open ? (item == kArrow ? 23 : 24) : 22;
			else if (item == kCabinKeys)
				action = open ? 26 : 25;
			else if (item == kDivingMask)
				action = open ? 28 : 27;
			else if (!flags[kWellLid] && item == kWireCutters)
				action = 29;
			else if (!open && item == kBoxingGloves)
				action = 30;
			else if (!open && item == kPaddle)
				action = 31;
			else if (open)
				action = 24;
		}
		return _strings.caption(3, room, spot == 3 ? 2 : spot, action);
	}
	case kShed:
		return _strings.caption(3, room, spot, 20);
	case kCabinInterior:
		if (spot == 1 || spot == 3 || spot == 22 || spot == 28)
			return _strings.caption(3, room, spot, 20);
		if (spot >= 8 && spot <= 10)
			return _strings.caption(3, room, 32, 20);
		if (isCabinFurniture(spot) || spot == 19)
			return _strings.caption(3, room, 31, 20);
		if (spot == 20 || spot == 21 || spot == 27)
			return Common::U32String();
		if ((spot == 2 || spot == 29) && item != kGlowStick && item != kBoot && item != kDivingMask && item != kBoxingGloves)
			return _strings.caption(3, room, spot, 20);
		switch (item) {
		case kPaddle: command = 34; break;
		case kBoxingGloves: command = 35; break;
		case kBoot: command = 36; break;
		case kGlowStick: command = 37; break;
		case kRope: command = 38; break;
		case kArrow: command = 39; break;
		case kHook:
		case kDivingMask: command = 40; break;
		default:
			if (spot == 15 || spot == 16 || spot == 30)
				return _strings.caption(3, room, 32, 20);
			if (spot == 23)
				return _strings.caption(3, room, 33, 20);
			return Common::U32String();
		}
		return _strings.caption(3, room, command, item);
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
			if (spot == 9 && flags[kSeenToilet])
				command = 20 + flags[kDiscardAction];
		}
		break;
	default:
		break;
	}
	return command ? _strings.caption(3, room, command, 25) : Common::U32String();
}

RunawayEngine::Hint RunawayEngine::chapter3Hint() {
	const byte *flags = _state.flags;
	auto hint = [&](byte step, uint variant, int first, int repeat) {
		return Hint(396000 + variant * 10, repeatedHint(step) ? repeat : first);
	};

	if (!flags[kAskedForKeys]) {
		if (!flags[kSeenPadlock] && !flags[kSeenWellLock])
			return hint(1, 0, -1, 0);
		return hint(2, 1, 1, 1);
	}
	if (!flags[kTakenPaddle])
		return hint(3, 2, -1, 2);
	if (!flags[kTakenEnvelope])
		return hint(4, 3, -1, -1);
	if (!flags[kTakenCutters])
		return hint(5, 4, -1, -1);
	if (!flags[kTakenHook])
		return hint(6, 5, 3, 3);
	if (!flags[kTakenCabinKeys])
		return hint(7, 6, -1, 4);
	if (!flags[kVisitedShed])
		return hint(8, 10, 5, 5);
	if (!flags[kTakenMask])
		return hint(9, 11, -1, 6);
	if (!flags[kOpenedEnvelope])
		return Hint(396120, repeatImage(10, 7, 8));
	if (!flags[kBennettAway])
		return Hint(2001000, 1);
	if (!flags[kEnteredCabinBedroom])
		return hint(12, 13, 1, -1);
	if (flags[kSheriffTopic] < 4)
		return hint(13, 14, 9, 9);
	if (!flags[kTakenPendant])
		return hint(14, 15, -1, 10);
	if (!flags[kReadPendant])
		return hint(15, 16, 11, 11);
	if (!flags[kReportedNickname])
		return hint(16, 20, -1, 9);
	if (!flags[kGabboAtBridge])
		return hint(17, 21, 9, 11);
	if (!flags[kWellLid])
		return hint(18, 10, -1, 0);
	if (!flags[kTakenLight])
		return hint(19, 22, -1, 12);
	if (!flags[kLitWell])
		return Hint(396230, repeatImage(20, 0, 13));
	if (!flags[kTakenBow])
		return hint(21, 24, -1, 14);
	if (!flags[kTakenArrows])
		return hint(22, 24, -1, 14);
	if (!flags[kRetrievedBoot])
		return Hint(396250, alternateHint(23) ? 14 : 0);
	if (!flags[kFoundLaptop])
		return hint(24, 26, -1, 15);
	if (!flags[kLaptopConnected])
		return hint(25, 30, -1, 10);
	if (!flags[kTakenGloves])
		return hint(26, 31, 16, 16);
	if (!flags[kReadGloves])
		return Hint(396120, alternateHint(27) ? 8 : 16);
	return hint(28, 32, -1, -1);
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

void RunawayEngine::tryCabinWindow() {
	if (!_state.flags[kExplainedWindow]) {
		for (uint i = 0; i < 8; ++i) {
			if (i == 6)
				walkInView(_state.position, 4);
			inventoryLine(64, i);
		}
		_state.flags[kExplainedWindow] = 1;
	} else {
		const uint remark = _random.getRandomNumber(4);
		inventoryLine(64, remark == 4 ? 6 : remark + 1);
	}
}

void RunawayEngine::useCabinItem(byte item) {
	switch (item) {
	case kPaddle: bedroomItemAction(25); break;
	case kBoxingGloves: bedroomItemAction(30); break;
	case kBoot: bedroomItemAction(31); break;
	case kWireCutters: bedroomItemAction(32); break;
	case kGlowStick: bedroomItemAction(33); break;
	case kRope: bedroomItemAction(34); break;
	case kArrow:
	case kHook: bedroomItemAction(35); break;
	case kDivingMask: bedroomItemAction(36); break;
	default: refuse(); break;
	}
}

void RunawayEngine::examineChapter3(byte item) {
	byte *flags = _state.flags;
	uint variant = 0, delay = 0;
	Common::Array<uint32> following;
	auto next = [&](Flag flag, uint count) {
		byte &index = flags[flag];
		return index < count ? index++ : _random.getRandomNumber(count - 1);
	};

	switch (item) {
	case kShades:
		variant = next(kExaminedShades, 3);
		break;
	case kMobile:
		variant = flags[kExaminedMobile] < 2 ? flags[kExaminedMobile]++ : _random.getRandomNumber(2) == 0;
		break;
	case kEnvelope:
		variant = flags[kOpenedEnvelope] ? 2 : next(kExaminedEnvelope, 2);
		break;
	case kArrow:
		if (flags[kTakenArrows] < 2) {
			variant = next(kExaminedArrow, 2);
		} else {
			variant = !flags[kExaminedSecondArrow] || _random.getRandomBit() ? 2 : _random.getRandomBit();
			flags[kExaminedSecondArrow] = 1;
		}
		break;
	case kHook:
		if (!flags[kTakenCabinKeys]) {
			variant = _random.getRandomBit();
		} else {
			variant = !flags[kExaminedHook] || _random.getRandomNumber(4) < 2 ? 2 : _random.getRandomBit();
			flags[kExaminedHook] = 1;
		}
		break;
	case kCabinKeys:
		// The original checks a flag that neither of Bennett's explanations sets.
		if (_restoredContent && flags[kKnowsKeySource]) {
			variant = !flags[kExaminedKeys] || _random.getRandomBit() ? 2 : _random.getRandomBit();
			flags[kExaminedKeys] = 1;
		} else {
			variant = _random.getRandomBit();
		}
		break;
	case kGlowStick:
		if (flags[kExaminedLight] == 2) {
			variant = 1;
			following.push_back(lineId(item, 2, true));
			flags[kExaminedLight] = 3;
		} else if (flags[kExaminedLight] < 2) {
			variant = flags[kExaminedLight]++;
		} else {
			variant = _random.getRandomNumber(3) == 0;
		}
		break;
	case kRope:
		variant = flags[kExaminedRope] && _random.getRandomBit();
		flags[kExaminedRope] = 1;
		break;
	case kBow:
		variant = flags[kExaminedBow] && _random.getRandomBit();
		flags[kExaminedBow] = 1;
		break;
	case kBoot:
		if (!flags[kFoundLaptop]) {
			inventoryLine(11, 0);
			playMovie("DATAVC00.000", 883, lineId(11, 1, true));
			flags[kFoundLaptop] = 1;
			_state.items.push_back(kLaptop);
			return;
		}
		variant = 2 + (flags[kExaminedBoot] && _random.getRandomBit());
		flags[kExaminedBoot] = 1;
		break;
	case kDivingMask:
		if (flags[kBennettAway] && flags[kOpenedEnvelope]) {
			variant = !flags[kExaminedMaskAfterBennett] || _random.getRandomNumber(9) >= 7 ? 2 : _random.getRandomBit();
			flags[kExaminedMaskAfterBennett] = 1;
		} else {
			variant = next(kExaminedMask, 2);
		}
		break;
	case kBoxingGloves:
		if (flags[kReadGloves])
			variant = 2;
		else if (flags[kExaminedGloves] < 2)
			variant = flags[kExaminedGloves]++;
		else
			variant = _random.getRandomNumber(9) >= 7;
		break;
	case kPendant:
		delay = 33;
		if (flags[kReportedNickname] || flags[kGabboAtBridge])
			variant = _random.getRandomBit() ? 2 + _random.getRandomBit() : 0;
		else
			following.push_back(lineId(item, 1, true));
		flags[kReadPendant] = 1;
		break;
	case kPaddle:
		if (!flags[kTakenEnvelope])
			variant = next(kExaminedPaddle, 2);
		else
			variant = _random.getRandomBit() ? 2 : _random.getRandomBit();
		break;
	case kNote:
		delay = 20;
		if (!flags[kSeenChapmanNote]) {
			for (uint i = 1; i <= 8; ++i)
				following.push_back(lineId(item, i, true));
			flags[kSeenChapmanNote] = 1;
		} else {
			// Reread one passage, with a choice of introductions and an optional comment.
			const uint reading = _random.getRandomNumber(5);
			const uint passage = 4 + _random.getRandomNumber(2);
			if (reading < 2) {
				following.push_back(lineId(item, 1, true));
				following.push_back(lineId(item, passage, true));
			} else if (reading < 4) {
				variant = _random.getRandomBit();
				following.push_back(lineId(item, passage, true));
			} else {
				variant = passage;
			}
			if (reading & 1)
				following.push_back(lineId(item, 9, true));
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
	playMovie("DATAVC00.000", start, lineId(item, variant, true), hold, 2 * hold + 1, delay, following);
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
	} else if (a == kEnvelope && b == kGlowStick) {
		if (!flags[kOpenedEnvelope])
			inventoryLine(27, 0);
		else
			useCabinItem(kGlowStick);
	} else if (a == kGlowStick && b == kBoxingGloves) {
		// The original tests the envelope here, long before Gina can get the light.
		if (!flags[_restoredContent ? kReadGloves : kOpenedEnvelope])
			inventoryLine(28, 0);
		else
			useCabinItem(kGlowStick);
	} else if (a == kArrow && b == kBow) {
		inventoryLine(32, 0);
	} else if ((a == kCabinKeys && b == kLaptop) || (a == kMobile && b == kCabinKeys)) {
		speak(12000 + 10 * _random.getRandomNumber(3));
	} else if ((_held == kMobile || _held == kCabinKeys) && item == kBoot) {
		useCabinItem(kBoot);
	} else if (_held == kBow || ((_held == kMobile || _held == kCabinKeys) && item == kBow)) {
		inventoryLine(65, _random.getRandomBit());
	} else if (_held == kShades) {
		if (_random.getRandomNumber(9) < 6)
			inventoryLine(21, 0);
		else
			speak(10000 + 10 * _random.getRandomBit());
	} else if (_held == kEnvelope || (_held == kNote && item == kEnvelope)) {
		if (item == kArrow || item == kRope || item == kLaptop || item == kBow || item == kBoot || item == kBoxingGloves) {
			inventoryLine(24, flags[kTriedPacking] && _random.getRandomNumber(9) >= 6);
			flags[kTriedPacking] = 1;
		} else if (_random.getRandomBit()) {
			inventoryLine(62, 2 * _random.getRandomBit());
		} else {
			speak(11000 + 10 * _random.getRandomNumber(3));
		}
	} else if (_held == kArrow || _held == kHook) {
		const uint roll = flags[kTriedPiercing] ? _random.getRandomNumber(69) : 0;
		if (roll < 55)
			inventoryLine(59, roll >= 40);
		else
			speak(11000 + 10 * _random.getRandomNumber(3));
		flags[kTriedPiercing] = 1;
	} else if (_held == kLaptop) {
		speak(11000 + 10 * _random.getRandomNumber(3));
	} else if (_held == kNote && (!flags[kTriedWrapping] || _random.getRandomNumber(29) < 13)) {
		inventoryLine(40, 0);
		flags[kTriedWrapping] = 1;
	} else if (_held == kPendant || _held == kNote) {
		if (_random.getRandomBit())
			speak(11000 + 10 * _random.getRandomNumber(3));
		else
			speak(13000 + 10 * _random.getRandomNumber(2));
	} else {
		useCabinItem(_held);
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
