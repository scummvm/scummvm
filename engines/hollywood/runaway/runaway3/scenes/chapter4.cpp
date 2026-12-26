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
		// Direct starts and version 1 cabin saves have no hospital inventory.
		_state.items = {kChips, kFunnel, kFlower, kMachete, kMints, kPill, kBoard, kClips,
			kKey, kWeight, kPlans, kFlashlight};
		flags[kMetGabbo] = flags[kEnteredBedroom] = flags[kMetMarcelo] = flags[kCheckedPillow] = 1;
		flags[kTriedHatch] = flags[kCutElastics] = flags[kMadeBraces] = flags[kGaveMint] = 1;
		flags[kSeenRecreation] = flags[kSeenHollister] = flags[kSeenScales] = flags[kSeenPhotos] = 1;
		flags[kCasinoUnlocked] = flags[kCasinoHatch] = flags[kOfferedBox] = flags[kOfferedBraces] = 1;
		flags[kBoardState] = 3;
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

// Some commands change while the pointer stays on the same object.
// The displayed verb and the response must use the same variant.
void RunawayEngine::updateHospitalCommands() {
	byte *flags = _state.flags;
	if (_state.room == kKurgan || _state.room == kIncinerator) {
		if (flags[kFanAction] < 2 || _time - _commandTime < 6000)
			return;
		static const byte variants[] = {7, 7, 8, 8, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 5, 5, 5, 6, 6};
		byte next;
		do {
			next = variants[_random.getRandomNumber(ARRAYSIZE(variants) - 1)];
		} while (flags[kFanAction] == next);
		flags[kFanAction] = next;
	} else if (_time - _commandTime < 4000) {
		return;
	} else if (_state.room == kTreatment) {
		if (flags[kTriedTreatmentTable])
			flags[kTableAction] ^= 1;
	} else if (_state.room == kOffice) {
		if (flags[kTriedPainting])
			flags[kPaintingAction] ^= 1;
		if (flags[kTriedBennett])
			flags[kBennettAction] = (flags[kBennettAction] + 1) % 4;
	} else {
		return;
	}
	_commandTime = _time;
}

void RunawayEngine::fanAction(Verb verb) {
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
	if (!playMovieRange("DATAVB00.000", 3557, 3612))
		return;
	_closeup.copyFrom(_screen);
	if (ready && step < 0) {
		inventoryLine(24, 10);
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
	talkToPalmer();
}

uint32 RunawayEngine::chapter4Hint(int &image) {
	byte *flags = _state.flags;
	auto hint = [&](byte variant, int frame, bool immediate) {
		const byte id = variant < 40 ? variant - 37 : variant - 72;
		if (immediate || flags[kLastHint] == id)
			image = frame;
		flags[kLastHint] = id;
		return 295000u + variant * 10;
	};

	if (flags[kHospitalPhase] == kMedicated)
		return 2001010 + 10 * _random.getRandomBit();
	Common::Array<Choice> choices;
	if (!flags[kRiggedCable])
		choices.push_back({95, 64, true});
	if (!kurganReady(flags))
		choices.push_back({95, 65, true});
	if (flags[kPoolState] == 1)
		choices.push_back({95, 72, true});
	choices.push_back({95, 73, true});
	int selected = choose(choices, true, false);
	if (selected < 0)
		return 0;
	uint topic = choices[selected].variant;
	if (topic == 65) {
		choices.clear();
		static const byte tasks[] = {4, 1, 3, 2, 0};
		for (uint i = 0; i < ARRAYSIZE(tasks); ++i) {
			if (!kurganTaskDone(flags, tasks[i]))
				choices.push_back({95, 67 + i, true});
		}
		choices.push_back({95, 73, true});
		selected = choose(choices, true, false);
		if (selected < 0)
			return 0;
		topic = choices[selected].variant;
	}
	if (topic == 64 && !flags[kSeenBars])
		return hint(75, 0, true);
	if (topic == 64 || topic == 67) {
		if (!flags[kFoundTreatment])
			return hint(76, 1, true);
		if (!flags[kPoolState])
			return hint(77, 2, true);
		if (flags[kPoolState] == 1)
			return hint(78, -1, false);
		if (topic == 67)
			return hint(83, 5, false);
		if (!flags[kTakenShackles])
			return hint(79, 3, true);
		if (!flags[kAttachedShackles])
			return hint(80, 4, false);
		return flags[kBentBars] ? hint(82, 6, false) : hint(81, 4, false);
	}
	switch (topic) {
	case 68:
		return hint(84, 8, false);
	case 69:
		if (!hasItem(kCandles) && !flags[kBowlState])
			return hint(85, -1, false);
		if (!flags[kFoundTreatment])
			return hint(76, 1, true);
		if (!hasItem(kBowl))
			return hint(86, 3, false);
		return flags[kBowlState] ? hint(89, 9, false) : hint(87, -1, false);
	case 70:
		if (!hasItem(kPen))
			return hint(90, -1, false);
		return hasItem(kPhotocopy) ? hint(92, 10, true) : hint(91, 15, true);
	case 71:
		if (!flags[kSeenOffice] || !flags[kFoundTreatment])
			return hint(76, 1, true);
		if (!hasItem(kVacuum))
			return hint(93, 3, false);
		if (!hasItem(kTube) && !flags[kVacuumState])
			return hint(94, 15, false);
		return flags[kVacuumState] ? hint(96, 12 + _random.getRandomBit(), false) : hint(95, 11, true);
	case 72:
		if (!hasItem(kForceps))
			return hint(97, -1, false);
		if (!hasItem(kIronBar))
			return hint(98, 7, false);
		if (!flags[kPoolDrawer])
			return hint(99, 5, false);
		return hasItem(kHose) ? hint(39, 14, true) : hint(38, -1, false);
	default:
		return 0;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
