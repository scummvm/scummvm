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
	const uint room = entrance / 10 * 10;
	enter((SceneId)room, entrance);
}

void RunawayEngine::finishChapter3() {
	if (running())
		startChapter4();
}

bool RunawayEngine::sheriffAvailable() const {
	return isChapter3(_state.room) && _state.flags[kEnteredCabinBedroom] && !_state.flags[kGabboAtBridge];
}

// These commands initially advance on each click. After the last reply
// the room timer takes over, even while the cursor is over another object.
void RunawayEngine::advanceCabinCommand(Flag tried, Flag action, byte count) {
	byte *flags = _state.flags;
	if (flags[tried] < count)
		flags[action] = ++flags[tried] % count;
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

void RunawayEngine::bedroomItemAction(uint command) {
	const uint roll = _random.getRandomNumber(9);
	switch (command) {
	case 25: // Swat a fly with the paddle.
		if (roll < 7)
			inventoryLine(52, _random.getRandomBit());
		else
			speak(10000 + _random.getRandomBit() * 10);
		return;
	case 30: // Punch the target with the boxing gloves.
		if (roll < 6) {
			inventoryLine(53, _random.getRandomNumber(_restoredContent ? 2 : 1));
			return;
		}
		break;
	case 31: // Kick the target with the boot.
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
	case 32: // Use the wire cutters.
		if (roll < 5) {
			speak(10000 + _random.getRandomBit() * 10);
			return;
		}
		break;
	case 33: // Light the target with the light stick.
	case 35: // Stick the arrow or fish hook into the target.
		inventoryLine(command == 33 ? 57 : 59, _random.getRandomBit());
		return;
	case 34: // Tie up the target with the rope.
		if (roll < 6) {
			inventoryLine(58, 0);
			return;
		}
		break;
	case 36: // Examine the target through the diving goggles.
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

void RunawayEngine::useCabinItem(byte item) {
	switch (item) {
	case kPaddle: // Swat a fly with the spatula.
		bedroomItemAction(25);
		break;
	case kBoxingGloves: // Punch with the boxing gloves.
		bedroomItemAction(30);
		break;
	case kBoot: // Kick with the boot.
		bedroomItemAction(31);
		break;
	case kWireCutters: // Cut with the wire cutters.
		bedroomItemAction(32);
		break;
	case kGlowStick: // Illuminate with the light stick.
		bedroomItemAction(33);
		break;
	case kRope: // Tie with the rope.
		bedroomItemAction(34);
		break;
	case kArrow: // Stick the arrow into an object.
	case kHook: // Stick the fish hook into an object.
		bedroomItemAction(35);
		break;
	case kDivingMask: // Look through the diving goggles.
		bedroomItemAction(36);
		break;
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
