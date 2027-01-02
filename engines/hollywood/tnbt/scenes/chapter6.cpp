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

void NextBigThingEngine::startChapter6() {
	// The chapter has three parts, and the dream of Liz comes between one and the other.
	const byte *flags = _state.flags;
	switch (flags[kChapter6Phase600]) {
	case 0:
		_state.items = {kNoPassNoTickets};
		enter(kLaboratory, 1);
		break;
	case 1:
		_state.items = {kNoPassNoTickets, kRoboticBat};
		enter(kIceCave, 2);
		break;
	default:
		_state.items = {kNoPassNoTickets, kRoboticBat, kReallyBigThing, kNote, kChipExtractor};
		if (flags[kTookTeaBag602] && !flags[kUsedTeaBagWithDoor604])
			_state.items.push_back(kTeaBag);
		enter(kLastScene, 1);
		break;
	}
}

void NextBigThingEngine::updateChapter6Sounds() {
	// The voices and the steps echo in the laboratory and in the caves.
	static const GameAudio::Echo caves = {1.5f, 0, 0.2f};
	const bool underground = _state.room <= kCaveBridge;
	_audio.setEcho(underground ? &caves : nullptr);
	// From one to the other the noise stays the same.
	if (!underground)
		_noises[0].stop();
	else if (!_noises[0].isPlaying() && (_state.room != kLaboratory || _way != 1))
		playNoise(0, _state.room == kLaboratory ? 1 : 0, 0.5f);
	_musics[underground ? kCorridorMusic : kLaboratoryMusic].leave();
	if (_state.room == kCorridor && !_state.flags[kVisitedRoom604])
		playMusic(kCorridorMusic, 8, kMusicVolume);
	else
		resumeMusic(underground ? kLaboratoryMusic : kCorridorMusic, kMusicVolume);
}

void NextBigThingEngine::advanceChapter6Sounds(uint elapsed) {
	// Each of the first two parts has its own piece, and in the last one they take turns.
	const byte part = _state.flags[kChapter6Phase600];
	if (_state.room <= kCaveBridge)
		keepMusic(kLaboratoryMusic, 5 + (part < 2 ? part : _random.getRandomBit()), kMusicVolume, elapsed);
	else if (_state.room != kLastScene)
		keepMusic(kCorridorMusic, 8, kMusicVolume, elapsed);
}

void NextBigThingEngine::chapter6MovieCue(const Common::String &name, uint frame) {
	if (name == "VF01" && frame == 100)
		_musics[kLastMusic].fadeOut(3000);
	else if (name == "VF01" && frame == 2100)
		playMusic(kLaboratoryMusic, 5, kMusicVolume);
	else if (name == "VF07" && frame == 4)
		startLine(_texts.find(TextStore::textId(kCorridor, 95, 10)));
	else if (name == "VF14" && (frame == 5 || frame == 31 || frame == 65))
		playEffect(frame == 5 ? 20 : frame == 31 ? 21 : 22);
}

void NextBigThingEngine::chapter6Goals(byte *goals) const {
	const byte *flags = _state.flags;
	// The first ones are for the second part of the dream.
	if (flags[kVisitedRoom517])
		goals[28] = flags[kUsedDollWithPieceOfApron510] == 4 ? 2 : 1;
	if (flags[kVisitedRoom515])
		goals[29] = flags[kUsedTomTomWithAnneMarie515] == 4 ? 2 : 1;
	if (flags[kVisitedRoom512])
		goals[30] = flags[kVisitedRoom512] == 2 ? 2 : 1;
	if (flags[kVisitedRoom602]) {
		goals[32] = flags[kChapter6Phase600] > 1 ? 2 : 1;
		goals[33] = flags[kConvincedFitz604] ? 2 : 1;
	}
	if (flags[kVisitedRoom608] == 2)
		goals[34] = flags[kChapter6Phase600] > 2 ? 2 : 1;
	if (flags[kVisitedRoom608])
		goals[35] = flags[kUsedSteamGunWithImmaterialMan602] ? 2 : 1;
}

void NextBigThingEngine::chapter6Hint() {
	const byte *flags = _state.flags;
	switch (flags[kChapter6Phase600]) {
	case 0:
		if (!flags[kLastHint]) {
			setHelpGesture(1);
			sayHint(0);
		}
		if (!flags[kAsked601_82_5]) {
			hint(1, 1, 1);
		} else if (!flags[kLoweredCage601]) {
			hint(2, 2);
		} else {
			setHelpGesture(1);
			hint(3, 3, 2);
		}
		break;
	case 1:
		if (!flags[kTookBigThing607]) {
			setHelpGesture(2);
			hint(4, 4, 3);
		} else if (!flags[kConvincedFitz604]) {
			setHelpGesture(1);
			hint(5, 5);
		} else if (!flags[kTookNote607]) {
			hint(6, 6, 3);
		} else if (!flags[kUsedNoteWithHiddenElevator604]) {
			setHelpGesture(2);
			hint(7, 7, 4);
		} else if (!flags[kUsedBraceletWithProfessorFly602]) {
			setHelpGesture(1);
			hint(8, 8, 5, 1);
		} else if (!flags[kTookRobotHead603]) {
			hint(9, 9, 6);
		} else {
			hint(10, 9, 7);
		}
		break;
	case 2:
		hint(11, 11);
		break;
	default:
		if (!flags[kVisitedRoom605]) {
			hint(12, 12, 8);
		} else if (!flags[kTookPipe605]) {
			setHelpGesture(1);
			hint(13, 13, 9);
		} else if (!flags[kTookTeaBag602]) {
			setHelpGesture(2);
			hint(14, 14, 10);
		} else if (!flags[kFilledTeaBag603]) {
			hint(15, 15, 11);
		} else if (!flags[kUsedTeaBagWithDoor604]) {
			// Here and at the end there is a picture from the first time on.
			setHelpGesture(1);
			showHintPicture(countHint(16) % 2 ? 8 : 12);
			sayHint(16);
		} else if (!flags[kTookSteamGun604]) {
			setHelpGesture(1);
			hint(17, 17, 13);
		} else {
			setHelpGesture(2);
			showHintPicture(countHint(18) % 2 ? 14 : 15);
			sayHint(18);
		}
		break;
	}
}

NextBigThingEngine::ItemInfo NextBigThingEngine::chapter6Item(byte item) const {
	static const ItemInfo items[] = {
		{0, 1, 49}, {0, 1, 49}, {1, 50, 98}, {2, 99, 147}, {3, 148, 196}, {4, 197, 245}, {5, 246, 294}, {6, 295, 395},
		{7, 396, 444}, {9, 494, 542}
	};
	assert(item && item <= ARRAYSIZE(items));
	// There is gunpowder in it.
	if (item == kTeaBag && _state.flags[kFilledTeaBag603])
		return {8, 445, 493, 1};
	return items[item - 1];
}

void NextBigThingEngine::examineChapter6(byte item) {
	switch (item) {
	case kNoPassNoTickets:
		inventoryLine(1, 0);
		break;
	case kRoboticBat:
		showItem(item, 2, nextLine(kExaminedRoboticBat600, 2));
		break;
	case kRobotHead:
		showItem(item, 3, 0);
		break;
	case kBracelet:
		// The first time one reads the note that came with it.
		if (nextLine(kExaminedBracelet600, 2))
			showItem(item, 4, 0);
		else
			showItem(item, 3, 2, -1, -1, kStudio);
		break;
	case kReallyBigThing:
		showItem(item, 5, nextLine(kExaminedBigThing600, 2));
		break;
	case kNote:
		showItem(item, 6, _state.flags[kUsedNoteWithHiddenElevator604] ? 1 + nextLine(kExaminedNote600, 2) : 0);
		break;
	case kChipExtractor:
		showItem(item, 7, nextLine(kExaminedChipExtractor600, 2));
		break;
	case kPipe:
		showItem(item, 8, nextLine(kExaminedPipe600, 2));
		break;
	case kTeaBag:
		showItem(item, 9, itemInfo(item).nameVariant);
		break;
	case kSteamGun:
		showItem(item, 10, 0);
		break;
	default:
		break;
	}
}

void NextBigThingEngine::combineChapter6(byte item) {
	const auto together = [&](byte one, byte other) { return (item == one && _held == other) || (item == other && _held == one); };
	if (together(kRoboticBat, kRobotHead)) {
		inventoryLine(12, 0);
	} else if (together(kPipe, kTeaBag)) {
		inventoryLine(15, _state.flags[kFilledTeaBag603]);
	} else if (item == kNoPassNoTickets) {
		refuse();
	} else {
		switch (_held) {
		case kRoboticBat:
			inventoryLine(13, nextLine(kUsedRoboticBat600, 2));
			break;
		case kReallyBigThing:
			inventoryLine(14, nextLine(kUsedBigThing600, 2));
			break;
		case kPipe:
			inventoryLine(16, nextLine(kUsedPipe600, 2));
			break;
		default:
			refuse();
			break;
		}
	}
}

void NextBigThingEngine::playEnding() {
	// After each part of the movie some names go up over its last picture.
	static const uint16 parts[] = {1, 4968, 5210, 5316, 0};
	const uint kNamesChunk = 89, kStepTime = 40;
	stopSounds();
	_room = RoomInfo();
	for (uint i = 0; i < ARRAYSIZE(parts) - 1; ++i) {
		playMovie("VF90", true, parts[i], parts[i + 1]);
		showNames(kNamesChunk + i);
	}
	_musics[kLaboratoryMusic].fadeOut(4500);
	wait(4000);
	while (running() && _light > 0) {
		wait(kStepTime);
		_light = MAX(_light - 0.05f, 0.0f);
	}

	// The game starts again from its first page.
	stopSounds();
	_closeup.free();
	_light = 1;
	_state = State();
	_scene = &kScene101.scene;
	if (chooseDifficulty())
		startChapter1(0);
}

void NextBigThingEngine::showNames(uint chunk) {
	const uint kStepTime = 40, kFirstPiece = 66, kPieceCount = 3;
	const int kStep = 3, kFadeStep = 4;
	const Common::Rect area(kWidth, kHeight);
	ChunkArchive archive;
	Graphics::ManagedSurface names, picture;
	if (!openArchive(archive, "RESOURCE.IFZ") || !loadPicture(archive, chunk, names)) {
		fail("Cannot read the names of the credits");
		return;
	}
	picture.copyFrom(_closeup);
	Music &music = _musics[kLaboratoryMusic];
	const uint32 start = gameTime();
	for (int top = 0; running() && top + kHeight + kStep < names.h && !poll(false); ) {
		if (!music.isPlaying()) {
			// There are three pieces, one after the other.
			const uint piece = music.sample() ? (music.sample() - kFirstPiece + 1) % kPieceCount : 0;
			_audio.play("RESOURCE.S00", kFirstPiece + piece, Audio::Mixer::kMusicSoundType, music);
			music.setPiece(kFirstPiece + piece, 0, 0);
		}
		top = (gameTime() - start) / kStepTime * kStep;
		_closeup.simpleBlitFrom(picture);
		drawNames(_closeup, names, area, MIN(top, names.h - kHeight), kFadeStep);
		tick();
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
