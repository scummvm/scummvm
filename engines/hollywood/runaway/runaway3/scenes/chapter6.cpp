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
	if (boot == 6) {
		showChapterTitle(6);
		enter(kLadder, Common::Point(652, 1178), 5);
		playMovie("DATAVD06.000");
		say(0, 10);
		say(0, 11);
		return;
	}

	// Direct entries to the laundry and bar start after the rooftop visit.
	if (boot == kLaundry || boot == kGoldenChicken) {
		flags[kChapter6Phase] = 2;
		flags[kMetFinnegan] = flags[kPitchedStory] = 1;
		_state.items.push_back(kBriefcase);
		_state.items.push_back(kHammer);
		_state.items.push_back(kRubble);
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
	case kLaundry:
		enterLaundry(true);
		break;
	case kGoldenChicken:
		flags[kFoundScarf] = flags[kLaundryUnlocked] = 1;
		flags[kMetJonah] = flags[kAskedActing] = flags[kImitatedBrian] = flags[kNeedsScript] = 1;
		flags[kAskedAboutJob] = flags[kAskedAboutTrophy] = flags[kAskedAboutTheft] = flags[kKnowsWinner] = 1;
		_state.items.push_back(kPlan);
		enterBar();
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

void RunawayEngine::examineChapter6(byte item) {
	byte *flags = _state.flags;
	if (item == kAlleyFunnel || item == kSpray) {
		examineChapter5(item);
		return;
	}
	if (item == kBriefcase) {
		// Closed, open, packed with banknotes, and rigged with chloroform.
		static const uint16 shots[] = {445, 543, 883, 689, 981, 1079, 1419, 1225};
		static const byte variants[] = {0, 1, 6, 9, 0, 3, 7, 9};
		const byte contents = flags[kCaseContents];
		const byte shot = contents + (flags[kPaintedCase] ? 4 : 0);
		const uint hold = contents == 3 ? 96 : contents == 1 ? 72 : 48;
		const bool hasPlan = flags[kChapter6Phase] == 2;
		const uint variant = variants[shot] + (contents == 1 && hasPlan ? 1 : 0);
		playMovie("DATAVD00.000", shots[shot], lineId(4, variant, true), hold, hold * 2 + 1);
		if (!contents) {
			flags[kCaseContents] = 1;
			_state.items.push_back(kBlowtorch);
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
	case kTrophy:
	case kHammer:
		variant = 0;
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
			variant = 2;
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

void RunawayEngine::combineChapter6(byte item) {
	const byte a = MIN(_held, item);
	const byte b = MAX(_held, item);
	_held = 0;
	byte *flags = _state.flags;
	if (a == kBriefcase && b == kSpray) {
		if (flags[kPaintedCase]) {
			inventoryLine(16, 3);
		} else {
			flags[kPaintedCase] = 1;
			inventoryLine(16, flags[kChapter6Phase] == 1 ? 0 : flags[kTakenSuit] ? 2 : 1);
		}
	} else if (a == kFlyers && b == kBills) {
		if (hasItem(kTenMillion) || flags[kCaseContents] >= 2) {
			inventoryLine(17, 1);
		} else {
			take(kTenMillion, lineId(17, 0, true));
		}
	} else if (a == kBriefcase && b == kTenMillion) {
		if (!flags[kCaseContents])
			examineChapter6(kBriefcase);
		inventoryLine(19, 0);
		flags[kCaseContents] = 2;
		removeItem(kTenMillion);
		take(kTray, lineId(19, 1, true));
	} else if (a == kBriefcase && (b == kFlyers || b == kBills)) {
		inventoryLine(20, b == kBills ? 0 : 1);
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
	} else if (a == kBlowtorch && b == kBriefcase) {
		inventoryLine(27, 0);
	} else {
		refuse();
	}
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

uint32 RunawayEngine::chapter6Hint(int &image) {
	byte *flags = _state.flags;
	if (flags[kChapter6Phase] == 2) {
		if (!flags[kFoundScarf])
			return 497130;
		if (!flags[kLaundryUnlocked])
			return 497140;
		return 497150;
	}
	if (!flags[kCalledFinnegan] && !flags[kMetFinnegan]) {
		image = 0;
		return 497010;
	}
	if (!flags[kPitchedStory]) {
		image = 12;
		return 497020;
	}
	if (!flags[kTakenIronHook]) {
		if (flags[kLastHint] == 13)
			image = 13;
		flags[kLastHint] = 13;
		return 497030;
	}
	if (!hasItem(kBriefcase)) {
		image = 14 + flags[kHintImage];
		flags[kHintImage] ^= 1;
		return 497040;
	}
	image = flags[kCaseContents] ? 18 : 17;
	return flags[kCaseContents] ? 497100 : 497060;
}

uint32 RunawayEngine::choosePlanHint(int &image) {
	const byte *flags = _state.flags;
	Common::Array<Choice> topics;
	if (!flags[kGotScript])
		topics.push_back({97, 20, true});
	if (!flags[kIronedSuit] || !flags[kPaintedCase])
		topics.push_back({97, 21, true});
	if (flags[kCaseContents] < 2)
		topics.push_back({97, 22, true});
	if (flags[kCaseContents] < 3)
		topics.push_back({97, 23, true});
	topics.push_back({97, 24, true});
	const int answer = choose(topics, false, false);
	if (answer < 0)
		return 0;
	switch (topics[answer].variant) {
	case 20:
		if (!flags[kNeedsScript])
			return 497300;
		image = 12;
		if (!flags[kAskedAboutJob])
			return 497310;
		if (!flags[kKnowsWinner])
			return 497330;
		if (!flags[kVisitedBar]) {
			image = 23;
			return 497340;
		}
		if (flags[kTestedRubble] < 2) {
			image = 24 + flags[kTestedRubble];
			return flags[kTestedRubble] ? 2050020 : 2050520;
		}
		return 497350;
	case 21:
		if (!flags[kTakenSuit])
			return 497360;
		if (!flags[kIronedSuit])
			return 497400;
		return flags[kDumpster] ? 497420 : 497410;
	case 22:
		if (flags[kTestedRubble] < 2)
			return 497430;
		if (!flags[kTakenBills])
			return 497440;
		if (!flags[kTakenFlyers]) {
			image = 27;
			return 497450;
		}
		image = hasItem(kTenMillion) ? 17 : 29;
		return 2050020;
	case 23:
		if (!hasItem(kGasMask)) {
			image = 23;
			return 497460;
		}
		if (flags[kCaseContents] < 2)
			return 497500;
		image = 30;
		return 497510;
	default:
		return 0;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
