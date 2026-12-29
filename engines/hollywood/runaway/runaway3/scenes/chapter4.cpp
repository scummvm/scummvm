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

void RunawayEngine::startChapter4() {
	byte *flags = _state.flags;
	if (_state.hospitalItems.empty()) {
		// Direct starts in chapters 3 and 4 have no hospital inventory.
		_state.items = {kChips, kFunnel, kFlower, kMachete, kMints, kPill, kBoard, kClips,
			kKey, kWeight, kPlans, kFlashlight};
		flags[kGabboState] = kMetGabbo;
		flags[kBedroomState] = kEnteredBedroom;
		flags[kRecreationState] = kSeenRecreation;
		flags[kCheckedPillow] = 1;
		flags[kMarceloState] = kMetMarcelo;
		flags[kTriedHatch] = flags[kCutElastics] = flags[kMadeBraces] = flags[kGaveMint] = 1;
		flags[kSeenHollister] = flags[kSeenScales] = flags[kSeenPhotos] = 1;
		flags[kCasinoUnlocked] = flags[kCasinoHatch] = flags[kOfferedBox] = flags[kOfferedBraces] = 1;
		flags[kBoardState] = 3;
		flags[kPingPongAction] = 2;
		flags[kChuckState] = flags[kQuickleState] = 2;
	} else {
		_state.items = Common::move(_state.hospitalItems);
	}
	flags[kLastHint] = flags[kHintImage] = 0;
	flags[kHospitalPhase] = kPlanningEscape;
	stopRoomAudio();
	showChapterTitle(4);
	enter(kGabbo, Common::Point(), 0);
	playMovie("DATAVB30.000");
	_gabboView = 2;
	_npcFrame = 33;
	_gabboDelay = 1;
	for (uint i = 0; i <= 5; ++i) {
		say(20, i);
		say(21, i, true);
		if (i == 1)
			say(21, 29, true);
	}
	for (uint i = 6; i <= 12; ++i)
		say(20, i);
	say(21, 13, true);
	say(21, 14, true);
	if (!hasItem(kKurganBody))
		_state.items.push_back(kKurganBody);
	gabboDialogue();
}

void RunawayEngine::fanAction(Verb verb, byte item) {
	if (item) {
		// The original flower and plans actions play unrelated inventory rows 16 and 17.
		if (_restoredContent && item == kFlower)
			inventoryLine(86, 0);
		else if (_restoredContent && item == kPlans && _state.room == kKurgan)
			inventoryLine(87, 0);
		else
			refuse();
		return;
	}
	if (verb == kLook) {
		const uint roll = _random.getRandomNumber(99);
		inventoryLine(90, roll < 40 ? roll / 20 : 2 + (roll - 40) / 15);
		return;
	}
	byte &action = _state.flags[kFanAction];
	if (action < 2) {
		inventoryLine(91, action);
		++action;
		_commandTime = _time;
	} else if (action == 4 || action == 5) {
		speak(1012000 + 10 * (action - 3));
	} else {
		inventoryLine(91, action < 4 ? action : action == 6 ? 4 : action - 7);
	}
}

static bool kurganTaskDone(const byte *flags, uint task) {
	switch (task) {
	case 0: return flags[kVacuumState] == 2;
	case 1: return flags[kCutNail];
	case 2: return flags[kCopiedTattoo];
	case 3: return flags[kBowlState] == 2;
	case 4: return flags[kOpenedHatch];
	default: return false;
	}
}

static bool kurganReady(const byte *flags) {
	for (uint i = 0; i < 5; ++i) {
		if (!kurganTaskDone(flags, i))
			return false;
	}
	return true;
}

void RunawayEngine::showKurgan(int step) {
	// B00 has three cels for each entry in Brian's checklist. The five
	// entries follow the movie's order, which differs from the voice rows.
	static const byte variants[] = {4, 2, 3, 1, 0};
	const bool ready = kurganReady(_state.flags);
	// Only a manual examination has speech over the opening shot.
	if (step < 0) {
		const uint last = ready ? 56 : 55;
		if (!playMovie("DATAVB00.000", 3557, ready ? 224100 : 1002000, last - 1, last))
			return;
	} else if (!playMovieRange("DATAVB00.000", 3557, 3612)) {
		return;
	}
	_closeup.copyFrom(_screen);
	if (ready && step < 0) {
		if (_state.flags[kHospitalPhase] == kPlanningEscape)
			inventoryLine(24, 11);
		else
			inventoryLine(24, _state.flags[kAskedMickey] ? 21 : 20);
	} else {
		ChunkArchive list;
		if (!list.open(Common::Path("RESOURCE.B00"), 5, true))
			fail("Cannot open the Runaway 3 checklist");
		for (uint i = 0; running() && i < ARRAYSIZE(variants); ++i) {
			if (step >= 0 && !ready && i != (uint)step)
				continue;
			RoomGraphic entry;
			if (!entry.load(list, i, RoomGraphic::kWideAnimation)) {
				fail("Cannot load a Runaway 3 checklist entry");
				break;
			}
			entry.draw(_closeup, Common::Point(), 0);
			inventoryLine(24, variants[i]);
			const bool done = kurganTaskDone(_state.flags, i);
			entry.draw(_closeup, Common::Point(), done ? 2 : 1);
			if (done)
				speak(1006000);
			else
				inventoryLine(24, 5);
		}
		if (ready)
			inventoryLine(24, 10);
	}
	_closeup.free();
	playMovieRange("DATAVB00.000", 3615, 3670);
}

void RunawayEngine::checkKurgan() {
	if (!running() || !kurganReady(_state.flags))
		return;
	if (!_state.flags[kRiggedCable]) {
		inventoryLine(93, 0);
		inventoryLine(24, 11);
		return;
	}

	for (uint i = 0; i <= 2; ++i)
		inventoryLine(92, i);
	enter(kCasino, Common::Point(363, 544), 4);
	animate(14);
	say(0, 10);
	walkTo(199, 581, 7);
	animate(11);
	say(0, 11, true);
	playMovie("DATAVB24.000");
	_state.flags[kHospitalPhase] = kMedicated;
	_state.flags[kPingPongAction] = 1;
	talkToPalmer();
}

void RunawayEngine::showHospitalHints() {
	const byte *flags = _state.flags;
	if (flags[kHospitalPhase] == kMedicated) {
		giveHint(2001010 + 10 * _random.getRandomBit());
		return;
	}

	// Once two tasks are done the remaining ones fit on the main menu.
	static const byte tasks[] = {4, 1, 3, 2, 0};
	Common::Array<Choice> remaining;
	for (uint i = 0; i < ARRAYSIZE(tasks); ++i) {
		if (!kurganTaskDone(flags, tasks[i]))
			remaining.push_back({95, 67 + i, true});
	}
	Common::Array<Choice> choices;
	if (!flags[kRiggedCable])
		choices.push_back({95, 64, true});
	if (remaining.size() > 3)
		choices.push_back({95, 65, true});
	else
		choices.push_back(remaining);
	if (flags[kPoolState] == 1)
		choices.push_back({95, 72, true});
	if (choices.empty())
		return;
	choices.push_back({95, 73, true});
	remaining.push_back({95, 74, true});

	bool submenu = false;
	while (running()) {
		const Common::Array<Choice> &options = submenu ? remaining : choices;
		const int answer = choose(options, true, false);
		if (answer < 0 || options[answer].variant == 73)
			break;
		const uint topic = options[answer].variant;
		if (topic == 65 || topic == 74)
			submenu = topic == 65;
		else
			giveHint(chapter4Hint(topic));
	}
}

RunawayEngine::Hint RunawayEngine::chapter4Hint(uint topic) {
	const byte *flags = _state.flags;
	if (topic == 64 && !flags[kSeenBars])
		return Hint(295750, 0);
	if (topic == 64 || topic == 67) {
		if (!flags[kFoundTreatment])
			return Hint(295760, 1);
		if (!flags[kPoolState])
			return Hint(295770, 2);
		if (flags[kPoolState] == 1)
			return 295780;
		if (topic == 67)
			return Hint(295830, repeatedHint(1, kHeadHint) ? 5 : -1, 2050000);
		if (!flags[kTakenShackles])
			return Hint(295790, 3);
		if (!flags[kAttachedShackles])
			return Hint(295800, repeatedHint(6, kEscapeHint) ? 4 : -1);
		if (!flags[kBentBars])
			return Hint(295810, repeatedHint(7, kEscapeHint) ? 5 : -1);
		return Hint(295820, repeatImage(8, 6, 7, kEscapeHint));
	}
	switch (topic) {
	case 68:
		return Hint(295840, repeatedHint(1, kNailHint) ? 8 : -1);
	case 69:
		if (!hasItem(kCandles) && !flags[kBowlState])
			return 295850;
		if (!flags[kFoundTreatment])
			return Hint(295760, 1);
		if (!hasItem(kBowl))
			return Hint(295860, repeatedHint(2, kWaxHint) ? 3 : -1);
		if (!flags[kBowlState])
			return Hint(295870, -1, 295880);
		return Hint(295890, repeatedHint(4, kWaxHint) ? 9 : -1);
	case 70:
		if (!hasItem(kPen))
			return 295900;
		return hasItem(kPhotocopy) ? Hint(295920, 10) : Hint(295910, 15);
	case 71:
		if (!flags[kSeenOffice] || !flags[kFoundTreatment])
			return Hint(295760, 1);
		if (!hasItem(kVacuum))
			return Hint(295930, repeatedHint(3, kReportsHint) ? 3 : -1);
		if (!hasItem(kTube) && !flags[kVacuumState])
			return Hint(295940, repeatedHint(4, kReportsHint) ? 15 : -1);
		return flags[kVacuumState] ? Hint(295960, 12 + alternateHint(6, kReportsHint)) : Hint(295950, 11);
	case 72:
		if (!hasItem(kForceps))
			return 295970;
		if (!hasItem(kIronBar))
			return Hint(295980, repeatedHint(2, kPoolHint) ? 7 : -1);
		if (!flags[kPoolDrawer])
			return Hint(295990, repeatedHint(3, kPoolHint) ? 5 : -1);
		return hasItem(kHose) ? Hint(295390, 14) : Hint(295380);
	default:
		return 0;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
