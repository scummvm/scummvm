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

#include "hollywood/tnbt/engine.h"

namespace Hollywood {
namespace NextBigThing {

void NextBigThingEngine::startChapter1(uint boot) {
	const Common::Point start(1267, 957);
	_state.items = {kTapeRecorder, kPressPass};
	if (boot == kParkingLot) {
		if (openRoom(kParkingLot))
			placePlayer(start, 7);
		return;
	}
	_busy = true;
	if (boot) {
		// The number of a room can have the one of a way in after it. 200 is the beginning of chapter 2, and so on.
		if (boot == 200)
			startChapter2();
		else if (boot == 300)
			startChapter3();
		else if (boot == 400)
			startChapter4();
		else if (boot == 500 || boot == 510)
			startChapter5(boot == 510);
		else if (boot == 600)
			startChapter6();
		else
			enter(boot > 999 ? boot / 10 : boot, boot > 999 ? boot % 10 : 1);
		_busy = false;
		return;
	}
	if (!loadChapter(1)) {
		fail("Cannot load the first chapter");
		return;
	}
	// The narrator has a second thought about how to start, unless the player has skipped the movie.
	if (playMovie("VA01", true)) {
		for (uint i = 15; i <= 17; ++i)
			speak(TextStore::textId(104, 50, i));
	}
	_closeup.free();
	// The night starts together with the second movie.
	playNoise(kNightNoise, 0, kNoiseVolume, 0.5f, 4000);
	playMovie("VA02");
	if (!_musics[kNightMusic].isPlaying())
		playMusic(kNightMusic, 5, kMusicVolume);
	if (openRoom(kParkingLot))
		placePlayer(start, 7);
	showGoal(1, TextStore::textId(104, 0, 0));
	_busy = false;
}

// How loud the night, the people and the music of the party are in each room, and where they come from. In the rooms with
// a negative number the night stays as it is.
static const struct PartyPlace {
	uint16 room;
	float night, nightSide, people, music, side;
} partyPlaces[] = {
	{kParkingLot, 0.4f, 0.5f, 0, 0, 0.5f}, {kMansion, 0.4f, 0.5f, 0, 0.2f, 0.5f}, {kHall, -1, 0, 0.4f, 0.8f, 0.2f},
	{kVestibule, 0, 0, 0.4f, 0.8f, 0.5f}, {kCoatCheck, 0.2f, 0, 0.2f, 0.4f, 1}, {kHallway, -1, 0, 0.2f, 0.4f, 0.4f},
	{kOffice, 0.2f, 0, 0, 0, 1}, {kBeverleysOffice, 0.2f, 0, 0, 0, 1}, {kReadingRoom, 0.2f, 0, 0.2f, 0.4f, 1}
};

static const float kRecordVolume = 0.7f;

static const PartyPlace *findPartyPlace(uint room) {
	for (const PartyPlace &place : partyPlaces) {
		if (place.room == room)
			return &place;
	}
	return nullptr;
}

void NextBigThingEngine::updateChapter1Sounds() {
	const PartyPlace *place = findPartyPlace(_state.room);
	if (!place)
		return;
	if (place->night >= 0)
		setNoise(kNightNoise, 0, place->night, place->nightSide);
	setNoise(kPartyNoise, 1, place->people, place->side);
	// Where one cannot hear the party its music goes on all the same.
	Music &music = _musics[kPartyMusic];
	if (!music.isPlaying())
		resumeMusic(kPartyMusic, place->music, place->side);
	else if (place->music)
		music.set(place->music, place->side);
	else
		music.fadeTo(0, kMusicFade);
}

void NextBigThingEngine::keepNightMusic(uint elapsed) {
	if (!_quiet && !_musics[kThemeMusic].isPlaying() && _musics[kNightMusic].isOver(elapsed, _random))
		playMusic(kNightMusic, 5 + _random.getRandomBit(), kMusicVolume, 0.5f, kMusicFade);
}

void NextBigThingEngine::keepPartyMusic() {
	const PartyPlace *place = findPartyPlace(_state.room);
	if (place && !_musics[kPartyMusic].isPlaying())
		playPartyMusic(place->music, place->side);
}

uint NextBigThingEngine::officeRecord() const {
	return _state.flags[kChangedRecord] ? kNewRecord : kOldRecord;
}

void NextBigThingEngine::resumeOfficeRecord() {
	resumeMusic(officeRecord(), kRecordVolume);
}

void NextBigThingEngine::keepOfficeRecord(uint elapsed) {
	keepMusic(officeRecord(), officeRecord() == kOldRecord ? 20 : 21, kRecordVolume, elapsed);
}

void NextBigThingEngine::playPartyMusic(float volume, float side) {
	// The pieces come in one of these orders.
	static const byte orders[][6] = {{10, 11, 13, 14, 12, 15}, {14, 10, 11, 13, 12, 15}, {13, 12, 10, 14, 11, 15}};
	const uint pieces = ARRAYSIZE(orders[0]);
	_partyPiece = _partyPiece % pieces ? _partyPiece : _random.getRandomNumber(ARRAYSIZE(orders) - 1) * pieces;
	playMusic(kPartyMusic, orders[_partyPiece / pieces][_partyPiece % pieces], volume, side);
	++_partyPiece;
}

void NextBigThingEngine::chapter1Goals(byte *goals) const {
	// Each goal is unknown, to do or done.
	const byte *flags = _state.flags;
	goals[1] = flags[kVisitedOffice] ? 2 : 1;
	if (flags[kQuarrelled])
		goals[2] = flags[kChapter1Phase] ? 2 : 1;
	if (flags[kTakenKit])
		goals[3] = flags[kTakenJacket] ? 2 : 1;
	if (flags[kTalkedToRobot])
		goals[4] = flags[kChapter1Phase] == 2 ? 2 : 1;
	if (flags[kVisitedOffice])
		goals[5] = flags[kReadNotebook] ? 2 : 1;
}

void NextBigThingEngine::chapter1Hint() {
	const byte *flags = _state.flags;
	if (flags[kHintChapter] != 1)
		sayHint(0);
	switch (flags[kChapter1Phase]) {
	case 0:
		if (!flags[kVisitedVestibule]) {
			hint(1, 4, 1);
			if (flags[kVisitedMansion])
				sayHint(5);
		} else if (!flags[kVisitedCoatCheck]) {
			setHelpGesture(1);
			hint(3, 12, 3);
		} else if (!flags[kTakenKit]) {
			setHelpGesture(1);
			hint(4, 15, 4);
			sayHint(16);
		} else if (!flags[kTakenGlasses]) {
			setHelpGesture(1);
			hint(5, 19, 2);
		} else if (!flags[kVisitedReadingRoom]) {
			setHelpGesture(2);
			if (hint(6, 22, 3) > 1)
				sayHint(23);
		} else if (!flags[kTakenPigment]) {
			setHelpGesture(1);
			hint(7, 26, 5);
		} else if (!flags[kTakenVest]) {
			setHelpGesture(1);
			hint(8, 29, 5);
		} else if (!flags[kAddedGlasses] || !flags[kAddedPigment] || !flags[kAddedVest]) {
			setHelpGesture(1);
			if (hint(9, 32, !flags[kAddedGlasses] ? 6 : !flags[kAddedPigment] ? 7 : 8) > 1)
				sayHint(33);
		} else if (!flags[kTakenJacket]) {
			setHelpGesture(1);
			const uint count = countHint(10);
			if (count > 2)
				showHintPicture(9);
			sayHint(count > 1 ? 37 : 36);
		} else if (!flags[kTakenTickets]) {
			hint(11, 40, 10);
		} else {
			setHelpGesture(2);
			hint(12, 43, 11, 12);
		}
		break;
	case 1:
		if (!flags[kVisitedHallway]) {
			hint(13, 46, 13);
		} else if (!flags[kTalkedToRobot]) {
			hint(14, 49, 14);
		} else if (!flags[kTakenCan] || !flags[kTakenHipFlask]) {
			setHelpGesture(2);
			hint(15, 52, 15);
			sayHint(flags[kTakenCan] ? 54 : 53);
		} else if (!flags[kFilledCan]) {
			setHelpGesture(1);
			hint(16, 57, 16, 17);
		} else if (!flags[kServedRobot]) {
			setHelpGesture(1);
			hint(17, 60, 14, 17);
		} else if (hint(18, 63, 14) > 2) {
			sayHint(64);
		}
		break;
	default:
		if (!flags[kTakenPencil]) {
			setHelpGesture(1);
			hint(19, 67, 18);
		} else if (!flags[kTakenCrank]) {
			hint(20, 70, 19);
		} else if (!flags[kPlayedMusic]) {
			const uint count = countHint(21);
			if (count > 2)
				showHintPicture(20);
			sayHint(73);
			if (count > 1)
				sayHint(74);
		} else if (!flags[kTakenCaviar]) {
			hint(22, 77, 21);
		} else if (!flags[kTakenNotebook]) {
			setHelpGesture(2);
			hint(23, 80, 22, 23);
		} else {
			setHelpGesture(2);
			hint(24, 83, 24);
		}
		break;
	}
}

NextBigThingEngine::ItemInfo NextBigThingEngine::chapter1Item(byte item) const {
	static const ItemInfo items[] = {
		{0, 1, 49}, {1, 50, 98}, {2, 99, 147}, {3, 148, 196}, {4, 197, 245}, {5, 246, 294}, {6, 295, 343},
		{7, 344, 392}, {8, 393, 441}, {9, 442, 538}, {10, 636, 684}, {11, 685, 733}, {12, 734, 782}, {13, 783, 831}
	};
	assert(item && item <= ARRAYSIZE(items));
	ItemInfo info = items[item - 1];
	const byte *flags = _state.flags;
	if (item == kNotebook && flags[kReadNotebook]) {
		info.firstFrame = 539;
		info.lastFrame = 635;
	} else if (item == kAlienKit) {
		// The kit has a picture and a close-up for each group of things that are in it.
		const uint kCloseUpFrames = 49, group = flags[kAddedGlasses] + flags[kAddedVest] * 2 + flags[kAddedPigment] * 4;
		info.picture += group;
		info.firstFrame += group * kCloseUpFrames;
		info.lastFrame += group * kCloseUpFrames;
	}
	return info;
}

void NextBigThingEngine::examineChapter1(byte item) {
	byte *flags = _state.flags;
	const uint roll = _random.getRandomNumber(99);
	switch (item) {
	case kTapeRecorder:
		if (!flags[kExaminedRecorder] || roll < 25)
			showItem(item, 1, 0, 1);
		else
			showItem(item, 1, roll < 50 ? 0 : roll < 75 ? 2 : 3);
		flags[kExaminedRecorder] = 1;
		break;
	case kPressPass:
		showItem(item, 2, nextLine(kExaminedPass, 2));
		break;
	case kGlasses:
		showItem(item, 3, nextLine(kExaminedGlasses, 2));
		break;
	case kJacket:
		// There is something in the pockets.
		if (!flags[kTakenTickets]) {
			showItem(item, 6, 0);
			addItem(kTickets);
			showItem(kTickets, 6, 1);
			flags[kTakenTickets] = 1;
		} else {
			showItem(item, 6, flags[kTakenTickets] < 3 ? 1 + flags[kTakenTickets]++ : 2 + _random.getRandomBit());
		}
		break;
	case kTickets:
		showItem(item, 7, flags[kChapter1Phase] ? 2 : flags[kVisitedHall] && flags[kTriedTickets] ? 1 : 0);
		break;
	case kCan:
		showItem(item, 8, !flags[kFilledCan] ? 0 : flags[kServedRobot] ? 1 + _random.getRandomBit() : 1);
		break;
	case kHipFlask:
		showItem(item, 9, flags[kFilledCan] && flags[kExaminedFlask] && roll >= 50 ? 1 : 0);
		flags[kExaminedFlask] = flags[kFilledCan];
		break;
	case kNotebook:
		showItem(item, 10, 0, !flags[kExaminedNotebook] || roll < 25 ? 1 : -1);
		flags[kExaminedNotebook] = 1;
		break;
	case kPencil:
		showItem(item, 11, hasItem(kNotebook) ? 1 : 0);
		break;
	case kCaviar:
		showItem(item, 13, nextLine(kExaminedCaviar, 2));
		break;
	case kAlienKit:
		showItem(item, 14, 0, isKitComplete() ? 2 : 1);
		break;
	default:
		showItem(item, item, 0);
		break;
	}
}

void NextBigThingEngine::combineChapter1(byte item) {
	byte *flags = _state.flags;
	if (_held == kAlienKit || item == kAlienKit) {
		switch (_held == kAlienKit ? item : _held) {
		case kGlasses:
			addToKit(kAddedGlasses);
			return;
		case kPigment:
			addToKit(kAddedPigment);
			return;
		case kVest:
			addToKit(kAddedVest);
			return;
		case kTapeRecorder:
		case kPressPass:
			inventoryLine(18, 0);
			return;
		default:
			break;
		}
	}
	switch (_held) {
	case kTapeRecorder:
		if (!flags[kUsedRecorder] || _random.getRandomNumber(99) < 75)
			inventoryLine(22, 0);
		else
			inventoryLine(50, _random.getRandomBit());
		flags[kUsedRecorder] = 1;
		break;
	case kGlasses:
		inventoryLine(23, nextLine(kUsedGlasses, 2));
		break;
	case kPigment:
		inventoryLine(24, _random.getRandomBit());
		break;
	case kCan:
	case kHipFlask:
		if (item != kCan && item != kHipFlask) {
			refuse();
		} else if (flags[kFilledCan]) {
			inventoryLine(19, flags[kServedRobot] ? 2 : 1);
		} else {
			speak(TextStore::textId(0, 2, 1));
			_held = 0;
			showItem(kCan, 19, 0);
			flags[kFilledCan] = 1;
		}
		break;
	case kPencil:
	case kNotebook:
		if (item != kPencil && item != kNotebook) {
			refuse();
		} else {
			// The marks on the paper become words.
			flags[kReadNotebook] = 1;
			showItem(kNotebook, 21, 0);
			endChapter1();
		}
		break;
	case kCrank:
		inventoryLine(25, 0);
		break;
	case kCaviar:
		if (!flags[kUsedCaviar] || _random.getRandomBit())
			inventoryLine(26, 0);
		else
			speak(TextStore::textId(0, 3, 0));
		flags[kUsedCaviar] = 1;
		break;
	default:
		refuse();
		break;
	}
}

void NextBigThingEngine::endChapter1() {
	// The player goes to the storeroom, behind the mansion. The party is over.
	_held = 0;
	toggleInventory();
	_quiet = true;
	_noises[kPartyNoise].stop();
	setNoise(kNightNoise, 0, kNoiseVolume, 0.5f);
	for (Music &music : _musics)
		music.leave();
	showGoal(5, TextStore::textId(100, 21, 1));
	showGoal(5, TextStore::textId(100, 21, 2));
	playMovie("VA14");
	_quiet = false;
	startChapter2();
}

bool NextBigThingEngine::isKitComplete() const {
	const byte *flags = _state.flags;
	return flags[kAddedGlasses] && flags[kAddedPigment] && flags[kAddedVest];
}

void NextBigThingEngine::addToKit(Flag part) {
	const byte item = part == kAddedGlasses ? kGlasses : part == kAddedPigment ? kPigment : kVest;
	if (part == kAddedVest)
		speak(TextStore::textId(0, 2, 0));
	else
		inventoryLine(part == kAddedGlasses ? 15 : 16, 0);
	_held = 0;
	removeItem(item);
	_state.flags[part] = 1;
	if (part == kAddedVest)
		showItem(kAlienKit, 17, 0);
	else
		showItem(kAlienKit, part == kAddedGlasses ? 15 : 16, 1);
	if (isKitComplete()) {
		if (_inventory)
			toggleInventory();
		admireKit();
	}
}

void NextBigThingEngine::admireKit() {
	// The player asks itself for a confirmation.
	leanPlayer(true);
	inventoryLine(51, 0);
	leanPlayer(false);
	inventoryLine(51, 1);
	restPlayer();
	inventoryLine(51, 2);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
