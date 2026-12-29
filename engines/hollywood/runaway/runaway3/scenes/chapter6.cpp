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

void RunawayEngine::startChapter6(int boot) {
	// Brian rejoins the alley with his own inventory after Gina's chapter.
	_state.items.clear();
	_state.items.push_back(kAlleyFunnel);
	byte *flags = _state.flags;
	if (flags[kDumpster])
		_state.items.push_back(kSpray);
	flags[kChapter6Phase] = 1;
	// These are also the prerequisites for a direct start in chapter 6.
	flags[kWindowOpen] = flags[kMarkedScarf] = flags[kFullBucket] = flags[kBucketOnWindow] = 1;
	if (boot == 6) {
		showChapterTitle(6);
		enter(kLadder, Common::Point(652, 1178), 5);
		playMovie("DATAVD06.000");
		say(0, 10);
		say(0, 11);
		return;
	}

	const bool afterRoof = boot == 7013 || boot == kLaundry || boot == kGoldenChicken || boot == kAwning;
	if (boot == kConstruction || boot == kRooftop || afterRoof) {
		flags[kMetFinnegan] = flags[kPitchedStory] = flags[kTakenIronHook] = 1;
		_state.items.push_back(kIronHook);
	}
	if (boot == kRooftop || afterRoof) {
		flags[kVisitedConstruction] = flags[kCraneOpen] = flags[kPlateRaised] = 1;
		flags[kTakenCase] = flags[kCaseContents] = 1;
		flags[kTakenHammer] = flags[kTakenRubble] = 1;
		_state.items.push_back(kBriefcase);
		_state.items.push_back(kBlowtorch);
		_state.items.push_back(kHammer);
		_state.items.push_back(kRubble);
	}
	if (afterRoof) {
		flags[kChapter6Phase] = 2;
		flags[kVisitedRoof] = flags[kStruckSign] = 1;
		removeItem(kAlleyFunnel);
	}
	switch (boot) {
	case kScaffold:
		enter(kScaffold, Common::Point(907, 629), 7);
		break;
	case kAlley:
		enter(kAlley, Common::Point(989, 442), 4);
		break;
	case kLadder:
		enter(kLadder, Common::Point(652, 1178), 5);
		break;
	case kFinnegan:
		flags[kPitchedStory] = 1;
		visitFinnegan();
		break;
	case kConstruction:
		enterConstruction();
		break;
	case kRooftop:
		enterRooftop();
		break;
	case 7013:
		returnToIroningRoom();
		break;
	case kLaundry:
		enterLaundry(true);
		break;
	case kGoldenChicken:
	case kAwning:
		flags[kFoundScarf] = flags[kLaundryUnlocked] = 1;
		flags[kMetJonah] = flags[kImitatedBrian] = flags[kNeedsScript] = 1;
		flags[kJonahTopics] = kJonahActing;
		flags[kAskedAboutJob] = flags[kAskedAboutTrophy] = flags[kAskedAboutTheft] = flags[kKnowsWinner] = 1;
		_state.items.push_back(kPlan);
		if (boot == kAwning) {
			flags[kChapter6Phase] = flags[kCaseContents] = 3;
			flags[kDumpster] = flags[kGotScript] = flags[kPaintedCase] = flags[kTakenSuit] = flags[kIronedSuit] = 1;
			flags[kTestedRubble] = 2;
			flags[kTakenFlyers] = flags[kTakenBills] = flags[kVisitedBar] = flags[kOpenedCans] = 1;
			removeItem(kRubble);
			_state.items.push_back(kSpray);
			_state.items.push_back(kGasMask);
			_state.items.push_back(kSuit);
			_state.items.push_back(kScript);
			_state.items.push_back(kTray);
			_state.items.push_back(kBills);
			_state.items.push_back(kFlyers);
			enterAwning();
		} else {
			enterBar();
		}
		break;
	}
}

uint RunawayEngine::chapter6ItemFrame(byte item) const {
	static const byte frames[] = {0, 0, 1, 2, 3, 5, 6, 7, 8, 10, 12, 13, 14, 15, 17, 18, 19, 20};
	if (item == kBriefcase && _state.flags[kPaintedCase])
		return 4 * 6;
	if (item == kSuit && _state.flags[kIronedSuit])
		return 11 * 6;
	if ((item == kBills || item == kFlyers) && (hasItem(kTenMillion) || _state.flags[kCaseContents] >= 2))
		return (frames[item] + 1) * 6;
	return frames[item] * 6;
}

void RunawayEngine::showBriefcase(uint32 speech, uint delay) {
	// Each colour has closed, open, packed and rigged views in D00.
	static const uint16 shots[] = {445, 543, 883, 689, 981, 1079, 1419, 1225};
	const byte contents = _state.flags[kCaseContents];
	const byte shot = contents + (_state.flags[kPaintedCase] ? 4 : 0);
	const uint hold = contents == 3 ? 96 : contents == 1 ? 72 : 48;
	playMovie("DATAVD00.000", shots[shot], speech, hold, hold * 2 + 1, delay);
}

void RunawayEngine::examineChapter6(byte item) {
	byte *flags = _state.flags;
	if (item == kAlleyFunnel || item == kSpray) {
		examineChapter5(item);
		return;
	}
	if (item == kBriefcase) {
		static const byte variants[] = {0, 1, 6, 9, 0, 3, 7, 9};
		const byte contents = flags[kCaseContents];
		const byte shot = contents + (flags[kPaintedCase] ? 4 : 0);
		const bool hasPlan = flags[kChapter6Phase] >= 2;
		const uint variant = variants[shot] + (contents == 1 && hasPlan ? 1 : 0);
		showBriefcase(lineId(4, variant, true), contents ? 0 : 40);
		if (!contents) {
			flags[kCaseContents] = 1;
			take(kBlowtorch, 1008000 + 10 * _random.getRandomBit());
			_inventory = true;
		} else if (variant == 4 && !flags[kIronedSuit]) {
			inventoryLine(4, 5);
		} else if (contents == 3 && !flags[kPaintedCase]) {
			inventoryLine(4, 10);
		}
		return;
	}
	if (item == kPlan) {
		showPlan(false);
		return;
	}

	// D00 also contains extended shots for the scarf, briefcase and trophy.
	static const uint16 first[] = {0, 1, 99, 195, 0, 1517, 1615, 1761, 1859, 2055, 2251, 2397, 2495, 2593, 2789, 2887, 2985, 3083};
	static const byte rows[] = {0, 1, 2, 3, 4, 5, 37, 7, 6, 8, 9, 10, 11, 12, 13, 14, 15, 35};
	uint start = first[item];
	uint variant = _random.getRandomBit();
	switch (item) {
	case kBlowtorch:
		if (flags[kChapter6Phase] >= 2 && (!flags[kExaminedTorch] || _random.getRandomNumber(29) < 13)) {
			flags[kExaminedTorch] = 1;
			variant = 2;
		}
		break;
	case kTrophy:
		if (!flags[kExaminedTrophy] || _random.getRandomNumber(9) < 4) {
			flags[kExaminedTrophy] = 1;
			playMovie("DATAVD00.000", 3193, lineId(37, 0, true), 72, 155);
			return;
		}
		variant = 0;
		break;
	case kGasMask:
		if (flags[kCaseContents] == 3) {
			playMovie("DATAVD00.000", start, lineId(9, 2, true), 72, 145);
			inventoryLine(9, 3);
			return;
		}
		break;
	case kRubble:
		// The original selects this hint only once the rubble has been traded away.
		if (_restoredContent && flags[kTestedRubble] == 1)
			variant = 2;
		break;
	case kIronHook:
		if (!flags[kExaminedIronHook] || variant) {
			flags[kExaminedIronHook] = 1;
			playMovie("DATAVD00.000", start, lineId(13, 1, true), 48, 97, 0,
			          {lineId(13, flags[kAskedGinaMovie] ? 3 : 2, true)});
			return;
		}
		break;
	case kHammer:
		variant = _random.getRandomNumber(9) < 3 ? 0 : flags[kTestedRubble] == 2 ? 2 : 1;
		break;
	case kTray:
		if (!flags[kExaminedTray])
			variant = 0;
		flags[kExaminedTray] = 1;
		break;
	case kSuit:
		if (flags[kIronedSuit]) {
			start += 98;
			variant += 2;
		}
		break;
	case kFlyers:
	case kBills:
		if (hasItem(kTenMillion) || flags[kCaseContents] >= 2) {
			start += 98;
			++variant;
		}
		break;
	default:
		break;
	}
	if (item == kSilkScarf)
		playMovie("DATAVD00.000", start, lineId(rows[item], variant, true), 124, 249);
	else if (item == kTrophy || item == kGasMask)
		playMovie("DATAVD00.000", start, lineId(rows[item], variant, true), 72, 145);
	else
		playMovie("DATAVD00.000", start, lineId(rows[item], variant, true));
}

void RunawayEngine::rejectThrow() {
	const uint roll = _random.getRandomNumber(44);
	if (roll < 5)
		speak(1017000);
	else if (roll < 15)
		inventoryLine(60, _random.getRandomBit());
	else if (roll < 30)
		inventoryLine(60, roll < 20 ? 2 : 3);
	else if (roll < 35)
		inventoryLine(60, 4 + _random.getRandomBit());
	else
		speak(1011000 + 10 * _random.getRandomNumber(3));
}

void RunawayEngine::rejectPlacement(bool inside) {
	if (!inside) {
		const uint roll = _random.getRandomNumber(59);
		if (roll < 5)
			speak(1017000);
		else if (roll < 25)
			inventoryLine(60, roll < 15 ? 3 + _random.getRandomBit() : 4);
		else if (roll < 35)
			inventoryLine(61, 1);
		else if (roll < 45)
			inventoryLine(62, _random.getRandomBit());
		else
			speak(1012010);
		return;
	}
	const uint roll = _random.getRandomNumber(99);
	if (roll < 10)
		speak(1017000);
	else if (roll < 35)
		inventoryLine(60, roll < 25 ? 3 : 4);
	else if (roll < 45)
		inventoryLine(61, _restoredContent && _state.flags[kChapter6Phase] ? _random.getRandomNumber(2) : 1);
	else if (roll < 75)
		inventoryLine(62, roll >= 60);
	else if (roll < 85)
		speak(1011000 + 10 * _random.getRandomNumber(3));
	else
		speak(1012010);
}

void RunawayEngine::rejectChapter6Item(byte item) {
	switch (item) {
	case kAlleyFunnel:
		inventoryLine(51, 0);
		break;
	case kBlowtorch: {
		const uint roll = _random.getRandomNumber(39);
		if (roll < 15)
			inventoryLine(52, 0);
		else if (roll < 30)
			inventoryLine(52, _state.flags[kChapter6Phase] >= 2 ? 2 : 1);
		else
			speak(1011000 + 10 * _random.getRandomNumber(3));
		break;
	}
	case kSilkScarf:
		inventoryLine(23, 0);
		break;
	case kBriefcase:
		inventoryLine(54, (_state.flags[kCaseContents] >= 2 ? 2 : 0) + _random.getRandomBit());
		break;
	case kSpray:
		if (_random.getRandomBit())
			inventoryLine(55, _random.getRandomBit());
		else
			speak(1010000 + 10 * _random.getRandomBit());
		break;
	case kRubble:
		if (_random.getRandomNumber(3))
			inventoryLine(56, _random.getRandomNumber(2));
		else
			speak(1013000 + 10 * _random.getRandomNumber(2));
		break;
	case kPlan:
	case kBills:
	case kTenMillion:
		if (_random.getRandomNumber(2))
			inventoryLine(item == kPlan ? 57 : 58, _random.getRandomBit());
		else
			speak(1010000 + 10 * _random.getRandomBit());
		break;
	case kIronHook:
		speak(1010000 + 10 * _random.getRandomBit());
		break;
	case kHammer:
		inventoryLine(59, _random.getRandomBit());
		break;
	case kTray:
		if (_random.getRandomBit())
			inventoryLine(64, _random.getRandomNumber(2));
		else
			speak(1011000 + 10 * _random.getRandomNumber(3));
		break;
	default:
		refuse();
		break;
	}
}

Common::U32String RunawayEngine::chapter6ItemCommand(byte spot, byte item) const {
	const uint room = roomNumber(_state.room);
	auto caption = [&](uint object, uint action) {
		return _strings.caption(3, room, object, action);
	};

	// Once opened, the window and the manhole no longer need their tools.
	if (_state.room == kLaundry && spot == 4 && item == kBlowtorch && _state.flags[kLaundryUnlocked])
		return caption(4, 20);
	if (_state.room == kAlley && spot == 6 && item == kIronHook && hasItem(kGasMask))
		return _strings.caption(2, room, 6, kUse);

	const Common::U32String custom = caption(spot, item);
	if (!custom.empty())
		return custom;

	// The room setup copies shared templates into the remaining item slots.
	const bool money = item == kBills || item == kTenMillion;
	const bool tool = item == kIronHook || item == kRubble || item == kHammer;
	switch (_state.room) {
	case kScaffold:
		if (spot == 6 && item == kTenMillion)
			return caption(6, kBills);
		if (spot == 5 && (item == kBriefcase || item == kTrophy || item == kFlyers || item == kSuit || item == kGasMask))
			return caption(spot, 20);
		if (spot == 6 && (item == kBriefcase || item == kTrophy || item == kScript || item == kSuit || item == kGasMask))
			return caption(spot, 20);
		if ((spot == 1 || spot == 2 || spot == 7) && item != kTray)
			return caption(spot, 20);
		break;
	case kAlley:
		if (item == kAlleyFunnel || item == kPlan || item == kTray)
			break;
		if (spot == 5 && item == kHammer)
			return caption(5, kRubble);
		if (spot == 6 && (item == kBlowtorch || item == kSpray || money))
			break;
		if (spot == 9 && (item == kBriefcase || item == kTrophy || item == kGasMask || item == kRubble || item == kHammer))
			return caption(9, kBlowtorch);
		return caption(spot, 0);
	case kLadder:
		if ((spot == 2 || spot == 4 || spot >= 6) && (item == kBlowtorch || item == kSpray || tool))
			return caption(20, item);
		return caption(spot, 20);
	case kLaundry:
		if ((spot >= 7 && spot <= 9) || spot == 11 || spot == 12 || spot >= 16)
			return caption(spot, 20);
		if (item == kTray)
			break;
		if (item == kPlan) {
			// The Spanish template omits the space before the target.
			Common::U32String plan = caption(20, kPlan);
			if (plan.size() >= 2 && plan.lastChar() == '@' && Common::isAlpha(plan[plan.size() - 2]))
				plan.insertChar(' ', plan.size() - 1);
			return plan;
		}
		if (spot == 1 || spot == 5 || spot == 10 || spot == 15) {
			if (money)
				return caption(22, 20);
			if (item == kSpray)
				return caption(22, kSpray);
			if (spot == 15) {
				if (item == kBriefcase)
					return caption(24, 20);
				if (tool || item == kBlowtorch)
					return caption(15, 20);
				break;
			}
			if (spot == 10 && (tool || item == kBlowtorch))
				return caption(10, 20);
			if (item == kBlowtorch)
				return caption(20, kBlowtorch);
			return caption(spot == 5 ? 5 : 23, 20);
		}
		if (spot == 4)
			return caption(4, 20);
		return caption(24, 20);
	case kGoldenChicken:
		if (item != kPlan && item != kTray)
			return spot == 1 ? caption(1, kAlleyFunnel) : caption(2, kRubble);
		break;
	case kConstruction:
		if (item == kTray)
			break;
		if (spot == 3 && item != kIronHook)
			return caption(3, item == kBlowtorch ? 21 : tool ? 22 : 23);
		return caption(spot, 20);
	case kAwning:
		if (item == kPlan || item == kTray)
			break;
		if (spot == 2 && tool)
			return caption(2, kIronHook);
		return caption(spot, 0);
	case kRooftop:
		if (item == kAlleyFunnel || item == kPlan || item == kTray)
			break;
		if (spot >= 6)
			return caption(20, item == kIronHook ? 27 : 28);
		if (spot == 5)
			return caption(20, item == kIronHook ? 36 : 35);
		if (spot == 1 || (spot == 4 && item != kSpray && item != kRubble))
			return caption(spot, 20);
		switch (item) {
		case kGasMask:
		case kSuit: return caption(20, 26);
		case kSpray: return caption(20, 30);
		case kRubble: return caption(20, 31);
		case kBills:
		case kTenMillion: return caption(20, 32);
		case kHammer: return caption(20, 33);
		case kIronHook: return caption(20, 34);
		default: break;
		}
		break;
	default:
		break;
	}
	return Common::U32String();
}

byte RunawayEngine::chapter6CombinationItem(byte item) const {
	// When both objects have a special verb, the order can matter.
	const byte a = MIN(_held, item);
	const byte b = MAX(_held, item);
	if (_held == kAlleyFunnel || _held == kPlan || _held == kTray)
		return _held;
	if (item == kAlleyFunnel || item == kPlan || item == kTray)
		return item;
	if ((a == kBriefcase && b == kSpray) || (a == kRubble && b == kHammer))
		return 0;
	if (a == kBlowtorch && b == kBriefcase)
		return kBriefcase;
	if (a == kBlowtorch)
		return _held == kSilkScarf || _held == kRubble ? _held : a;
	if (a == kSilkScarf) {
		if (_held == kHammer)
			return 0;
		return _held == kSpray || _held == kIronHook ? _held : a;
	}
	if (a == kBriefcase)
		return _held == kRubble || _held == kIronHook || _held == kHammer ? 0 : a;
	if (a == kSpray)
		return _held == kRubble || _held == kIronHook || _held == kHammer ? _held : a;
	if (b == kIronHook || (a == kIronHook && b == kTenMillion))
		return kIronHook;
	if (a >= kRubble)
		return _held;
	return b >= kRubble ? b : 0;
}

void RunawayEngine::combineChapter6(byte item) {
	const byte a = MIN(_held, item);
	const byte b = MAX(_held, item);
	const byte tool = chapter6CombinationItem(item);
	_held = 0;
	byte *flags = _state.flags;
	if (a == kBriefcase && b == kSpray) {
		if (flags[kPaintedCase]) {
			inventoryLine(16, 3);
		} else {
			if (flags[kChapter6Phase] == 1)
				inventoryLine(16, 0);
			else
				speak(1007010);
			flags[kPaintedCase] = 1;
			showBriefcase(1006000);
			if (flags[kChapter6Phase] >= 2) {
				inventoryLine(16, 1);
				if (flags[kIronedSuit])
					inventoryLine(16, 2);
				checkPlan();
			}
		}
	} else if (a == kFlyers && b == kBills) {
		if (hasItem(kTenMillion) || flags[kCaseContents] >= 2) {
			inventoryLine(17, 1);
		} else {
			speak(1007000);
			take(kTenMillion, lineId(17, 0, true));
			_inventory = true;
		}
	} else if ((a == kFlyers || a == kBills) && b == kTenMillion) {
		inventoryLine(17, 1);
	} else if (a == kBriefcase && b == kTenMillion) {
		if (!flags[kCaseContents])
			examineChapter6(kBriefcase);
		inventoryLine(19, 0);
		inventoryLine(19, 1);
		_state.items.push_back(kTray);
		flags[kCaseContents] = 2;
		showBriefcase(1006000);
		removeItem(kTenMillion);
	} else if (a == kBriefcase && (b == kFlyers || b == kBills)) {
		if (flags[kCaseContents] >= 2)
			inventoryLine(54, 2 + _random.getRandomBit());
		else
			inventoryLine(20, hasItem(kTenMillion) ? 1 : 0);
	} else if (a == kRubble && b == kHammer) {
		if (flags[kTestedRubble]) {
			inventoryLine(21, 2);
			_inventory = false;
			swapTrophy();
		} else {
			inventoryLine(21, 0);
			if (!flags[kLightRubble])
				inventoryLine(21, 1);
			if (flags[kLightRubble] < 2)
				++flags[kLightRubble];
		}
	} else if (a == kBlowtorch && b == kSpray) {
		inventoryLine(24, 0);
	} else if (a == kBlowtorch && (b == kScript || b == kFlyers)) {
		inventoryLine(25, 0);
	} else if (a == kBlowtorch && b == kBriefcase) {
		inventoryLine(27, 0);
	} else {
		rejectChapter6Item(tool);
	}
}

bool RunawayEngine::checkPlan() {
	byte *flags = _state.flags;
	// A rigged case already contains the counterfeit money.
	if (!running() || flags[kChapter6Phase] != 2 || !flags[kGotScript] || !flags[kIronedSuit] ||
			!flags[kPaintedCase] || flags[kCaseContents] != 3)
		return false;

	_inventory = false;
	_held = 0;
	_state.facing = 4;
	inventoryLine(53, 0);
	inventoryLine(53, 1);
	enter(kAlley, Common::Point(1084, 640), 7);
	_animation = 18;
	_frame = 0;
	say(0, 10);
	say(0, 11, true);
	say(0, 12);
	animate(18, 18, 26);
	_animation = 18;
	_frame = 26;
	say(0, 13, true);
	say(0, 14);
	say(0, 15);
	animate(18, 45, 51);
	animate(18, 52, 75, -1, lineId(0, 16), true);

	enter(kScaffold, Common::Point(1032, 556), 1);
	_animation = 15;
	_frame = 13;
	for (uint i = 0; i < 6; ++i)
		say(0, i, !(i & 1));
	animate(15, 32, 41);
	animate(9, 39, 47);
	_state.facing = 4;
	say(0, 6);
	walkTo(1180, 700, 3);
	flags[kChapter6Phase] = 3;
	enterAwning();
	return true;
}

void RunawayEngine::showPlan(bool intro) {
	const byte *flags = _state.flags;
	const bool cash = hasItem(kTenMillion) || flags[kCaseContents] >= 2;
	const uint status[] = {
		flags[kGotScript] ? 5U : flags[kAskedAboutJob] ? 4U : flags[kNeedsScript] ? 3U : 2U,
		7U + flags[kIronedSuit] + 2 * flags[kPaintedCase],
		cash ? 14U : flags[kTakenBills] ? 13U : 12U,
		flags[kCaseContents] < 2 ? 7U : flags[kCaseContents] == 2 ? 16U : flags[kPaintedCase] ? 18U : 17U
	};
	static const byte goals[] = {1, 6, 11, 15};
	static const byte done[] = {5, 10, 14, 18};

	if (!playMovieRange("DATAVD00.000", 2495, 2543))
		return;
	if (flags[kChapter6Phase] == 3) {
		// After Jonah gets stage fright the completed plan has its own illustration.
		playMovie("DATAVD00.000", 3181, lineId(11, 0, true), 11, 11);
		playMovieRange("DATAVD00.000", 2544, 2592);
		return;
	}
	_closeup.copyFrom(_screen);
	ChunkArchive plan;
	if (!plan.open(Common::Path("RESOURCE.D00"), 8, true))
		fail("Cannot open the Runaway 3 plan");
	for (uint i = 0; running() && i < ARRAYSIZE(goals); ++i) {
		// The second set of illustrations marks completed parts of the plan.
		RoomGraphic entry;
		if (!entry.load(plan, i + (!intro && status[i] == done[i] ? 4 : 0), RoomGraphic::kWideAnimation)) {
			fail("Cannot load a Runaway 3 plan illustration");
			break;
		}
		for (uint j = 0; running() && j < entry.frameCount(); ++j) {
			entry.draw(_closeup, Common::Point(), j);
			_screen.blitFrom(_closeup);
			present(_screen);
			if (!waitMovie(kFrameTime))
				break;
		}
		if (intro) {
			say(0, 30 + i);
		} else {
			inventoryLine(11, goals[i]);
			inventoryLine(11, status[i]);
		}
	}
	_closeup.free();
	playMovieRange("DATAVD00.000", 2544, 2592);
}

RunawayEngine::Hint RunawayEngine::chapter6Hint() {
	const byte *flags = _state.flags;
	if (_bank == 7) {
		if (!flags[kTakenCans])
			return 598010;
		if (!flags[kPiercedCans])
			return Hint(2050020, 21 + alternateHint(22));
		if (!flags[kTakenCord])
			return 598050;
		return hasItem(kCommunicator) ? 598070 : 598060;
	}
	if (flags[kChapter6Phase] == 3)
		return flags[kPlateRaised] ? Hint(497530, repeatedHint(32) ? 16 : -1) : Hint(497520, 16);
	if (flags[kChapter6Phase] == 2)
		return flags[kFoundScarf] ? 497140 : 497130;

	if (!flags[kCalledFinnegan] && !flags[kMetFinnegan])
		return Hint(497010, 0);
	if (!flags[kMetFinnegan])
		return Hint(497020, 12);
	if (!flags[kSeenIronHook] && !flags[kTakenIronHook])
		return Hint(497030, repeatedHint(13) ? 13 : -1);
	if (!flags[kCraneOpen])
		return Hint(497040, 14 + alternateHint(14));
	if (!flags[kTakenCase])
		return Hint(497050, 16);
	if (!flags[kCaseContents])
		return Hint(497060, 17);
	if (!flags[kVisitedRoof])
		return Hint(497100, 18);
	if (!flags[kStruckSign])
		return Hint(497110, 19);
	return Hint(497120, 19 + alternateHint(19));
}

void RunawayEngine::showPlanHints() {
	const byte *flags = _state.flags;
	if (!repeatedHint(23))
		giveHint(497150);
	Common::Array<Choice> topics;
	if (!flags[kGotScript])
		topics.push_back({97, 20, true});
	if (!flags[kIronedSuit] || !flags[kPaintedCase])
		topics.push_back({97, 21, true});
	if (flags[kCaseContents] < 2)
		topics.push_back({97, 22, true});
	if (flags[kCaseContents] < 3)
		topics.push_back({97, 23, true});
	if (topics.empty())
		return;
	topics.push_back({97, 24, true});
	while (running()) {
		const int answer = choose(topics, false, false);
		if (answer < 0 || topics[answer].variant == 24)
			break;
		giveHint(planHint(topics[answer].variant));
	}
}

RunawayEngine::Hint RunawayEngine::planHint(uint topic) {
	const byte *flags = _state.flags;
	switch (topic) {
	case 20:
		if (!flags[kNeedsScript])
			return 497300;
		if (!flags[kAskedAboutJob])
			return Hint(497310, 12);
		if (!flags[kTakenRubble] || !flags[kTakenHammer])
			return Hint(497320, 16);
		if (!flags[kKnowsWinner])
			return Hint(497330, 12);
		if (!flags[kVisitedBar])
			return Hint(497340, 23);
		if (!flags[kTestedRubble])
			return Hint(2050520, 24 + alternateHint(7, kVolunteerHint));
		if (flags[kTestedRubble] == 1)
			return Hint(2050020, 26 - alternateHint(8, kVolunteerHint));
		return Hint(497350, 12);
	case 21:
		if (!flags[kTakenSuit])
			return Hint(497360, repeatedHint(1, kDisguiseHint) ? 27 : -1);
		if (!flags[kIronedSuit])
			return 497400;
		if (!flags[kDumpster])
			return Hint(497410, repeatedHint(3, kDisguiseHint) ? 23 : -1);
		return 497420;
	case 22:
		if (flags[kTestedRubble] < 2)
			return 497430;
		if (!flags[kTakenBills])
			return Hint(497440, repeatedHint(2, kMoneyHint) ? 28 : -1);
		if (!flags[kTakenFlyers])
			return Hint(497450, 27);
		if (!hasItem(kTenMillion))
			return Hint(2050020, repeatedHint(4, kMoneyHint) ? 29 : -1);
		return Hint(2050020, repeatImage(5, 17, 29, kMoneyHint));
	case 23:
		if (!hasItem(kGasMask))
			return Hint(497460, alternateHint(1, kTrapHint) ? 23 : 15);
		if (flags[kCaseContents] < 2)
			return 497500;
		return Hint(497510, 30);
	default:
		return 0;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
