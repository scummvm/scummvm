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

void NextBigThingEngine::startChapter2() {
	// Dan is looking for Liz.
	_state.items = {kHat, kNoPressPass, kBaseballCard};
	enter(kStoreroom, 1);
}

void NextBigThingEngine::updateChapter2Sounds() {
	// The way from the front door to the storeroom is a movie, and the music changes there.
	if (_state.room == kStoreroom && _way == 3)
		return;
	const uint music = _state.room == kFlysShip ? kShipMusic : _state.room == kStoreroom ? kStoreroomMusic : kDayMusic;
	for (uint i = kDayMusic; i <= kStoreroomMusic; ++i) {
		if (i != music)
			_musics[i].leave();
	}
	resumeMusic(music, music == kShipMusic ? 0.7f : kMusicVolume);
}

void NextBigThingEngine::playDayNoises() {
	_noises[2].stop();
	setNoise(0, 0, kNoiseVolume, 0.5f);
	setNoise(1, 1, kNoiseVolume, 0.5f);
}

void NextBigThingEngine::playPoetTheme(uint32 start) {
	_musics[kDayMusic].leave();
	if (_musics[kThemeMusic].isPlaying())
		_musics[kThemeMusic].fadeTo(0.4f, 1000);
	else
		playTheme(18, 0.4f, 1000, start);
}

void NextBigThingEngine::leaveTheme() {
	_musics[kThemeMusic].fadeOut(4000);
	resumeMusic(kDayMusic, kMusicVolume, 0.5f, 4000);
}

void NextBigThingEngine::chapter2MovieCue(const Common::String &name, uint frame) {
	static const struct {
		const char *movie;
		uint16 frame;
		byte piece;
	} endings[] = {{"VB04", 382, 11}, {"VB09", 900, 13}, {"VB19", 835, 14}, {"VB21", 559, 100}, {"VB23", 272, 12}};
	for (const auto &ending : endings) {
		if (name == ending.movie && frame == ending.frame)
			playMusic(kMovieMusic, ending.piece, 1);
	}
	if (name == "VB05" && frame == 305) {
		resumeMusic(kStoreroomMusic, kMusicVolume);
	} else if (name == "VB08" && frame == 400) {
		_musics[kDayMusic].fadeTo(kMusicVolume, 3000);
	} else if (name == "VB11" && frame == 215) {
		_noises[0].fadeOut(1500);
		_noises[1].fadeOut(1500);
	} else if (name == "VB15" && frame == 180) {
		playPoetTheme(23418);
	} else if (name == "VB16" && frame == 460) {
		playPoetTheme(134415);
	} else if (name == "VB17" && frame == 400) {
		playPoetTheme(214159);
	} else if (name == "VB18" && frame == 120) {
		_musics[kThemeMusic].fadeOut(4000);
	} else if (name == "VB18" && frame == 336) {
		_noises[2].fadeOut(2500);
	}
}

void NextBigThingEngine::chapter2Goals(byte *goals) const {
	const byte *flags = _state.flags;
	if (chapter() < 2)
		return;
	if (chapter() >= 2) {
		if (!flags[kChapter2Phase])
			goals[6] = 1;
		else
			goals[6] = 2;
	}
	if (chapter() < 3) {
		if (flags[kVisitedRoom208] == 1)
			goals[7] = 1;
	} else {
		goals[7] = 2;
	}
	if (flags[kFlyTests204] == 4)
		goals[8] = 2;
	else if (flags[kVisitedRoom204] == 1)
		goals[8] = 1;
	if (flags[kUsedCameraWithFalconSpirit201] == 1)
		goals[9] = 2;
	else if (flags[kFlyTests204] > 0)
		goals[9] = 1;
	if (flags[kUsedLeafWithScale204] == 1)
		goals[10] = 2;
	else if (flags[kFlyTests204] > 1)
		goals[10] = 1;
	if (flags[kTalkedToProfessorFly204] == 4)
		goals[11] = 2;
	else if (flags[kFlyTests204] > 2)
		goals[11] = 1;
	if (chapter() < 3) {
		if (flags[kChapter2Phase] == 2)
			goals[12] = 1;
	} else {
		goals[12] = 2;
	}
}

void NextBigThingEngine::chapter2Hint() {
	const byte *flags = _state.flags;
	switch (flags[kChapter2Phase]) {
	case 0:
		if (!flags[kTookBelt206]) {
			setHelpGesture(1);
			hint(1, 0, 1);
		} else if (!flags[kUsedBeltWithTobby202]) {
			hint(2, 1, 2, 3);
		} else if (!flags[kTookBat201]) {
			setHelpGesture(2);
			hint(3, 2, 4);
		} else if (!flags[kTookClaw202]) {
			hint(4, 3, 5, 6);
		} else if (!flags[kTookRope203]) {
			setHelpGesture(1);
			hint(5, 4, 7, 15);
		} else {
			setHelpGesture(1);
			hint(6, 5, 8);
		}
		break;
	case 1:
		if (!flags[kVisitedRoom204]) {
			setHelpGesture(2);
			hint(7, 10);
		} else if (flags[kVisitedRoom203] < 2) {
			setHelpGesture(1);
			hint(8, 21);
		} else if (!flags[kUsedBatWithFalconSpirit201_2]) {
			setHelpGesture(1);
			const uint count = countHint(9);
			if (count > 1)
				showHintPicture(6);
			sayHint(11);
			if (count > 2)
				sayHint(12);
		} else if (!flags[kTookCamera204]) {
			hint(10, 13, 10);
		} else if (!flags[kUsedCameraWithFalconSpirit201]) {
			hint(11, 14, 11, 12);
		} else if (!flags[kUsedLeaf208]) {
			setHelpGesture(1);
			hint(12, 15, 13);
		} else if (!flags[kAsked204_92_5] && !flags[kAsked204_92_9]) {
			setHelpGesture(2);
			hint(13, 16, 23);
		} else if (!flags[kUsedLeafWithScale204]) {
			setHelpGesture(2);
			hint(14, 20, 14);
		} else if (!flags[kUsedClawWithBlackboard203]) {
			hint(15, 22, 15, 16);
		} else if (!flags[kTookSaltOrLemon202]) {
			setHelpGesture(2);
			hint(16, 23, 17);
		} else if (!flags[kTookSaltAndLemon200]) {
			setHelpGesture(2);
			hint(17, 24, 18);
		} else if (!flags[kUsedSaltAndLemonWithPoetOfPain203]) {
			hint(18, 25, 19, 20);
		} else if (!flags[kTookSoulExtractor201]) {
			setHelpGesture(1);
			hint(19, 30, 21);
		} else if (!flags[kUsedSoulExtractorWithPoetOfPain203]) {
			setHelpGesture(2);
			hint(20, 25, 19, 22);
		} else {
			const uint count = countHint(21);
			if (count > 1)
				showHintPicture(23);
			sayHint(31);
			if (count > 1) {
				sayHint(32);
				if (count > 2)
					sayHint(33);
			}
		}
		break;
	default:
		if (!flags[kAsked204_92_23]) {
			setHelpGesture(2);
			const uint count = countHint(22);
			sayHint(34);
			if (count > 1)
				sayHint(35);
		} else if (!flags[kUsedSprays208]) {
			setHelpGesture(1);
			hint(23, 40);
		} else if (!flags[kUsedSprayCansWithTeletransporterBooth206]) {
			setHelpGesture(2);
			const uint count = countHint(24);
			if (count > 1)
				showHintPicture(24);
			sayHint(41);
			if (count > 1)
				sayHint(42);
		} else {
			setHelpGesture(2);
			hint(25, 43);
			sayHint(44);
		}
		break;
	}
}

NextBigThingEngine::ItemInfo NextBigThingEngine::chapter2Item(byte item) const {
	static const ItemInfo items[] = {
		{0, 1, 49}, {1, 50, 98}, {2, 99, 147}, {3, 148, 196}, {5, 246, 294}, {6, 295, 343}, {7, 344, 392}, {8, 393, 440},
		{9, 441, 489}, {10, 490, 538}, {11, 539, 587}, {12, 588, 636}, {13, 637, 685}, {14, 0, 0}
	};
	assert(item && item <= ARRAYSIZE(items));
	// The bat breaks, and there is something in the salt or lemon.
	if (item == kBat && _state.flags[kUsedBatWithFalconSpirit201])
		return {4, 197, 245};
	if (item == kSaltOrLemon && _state.flags[kTookSaltAndLemon200])
		return {10, 686, 734};
	return items[item - 1];
}

void NextBigThingEngine::examineChapter2(byte item) {
	byte *flags = _state.flags;
	uint roll = 0;
	switch (item) {
	case kHat:
		showItem(item, 1, _random.getRandomBit());
		break;
	case kBaseballCard:
		if (!flags[kExaminedBaseballCard200]) {
			showItem(item, 2, 0, 1, 2);
			flags[kExaminedBaseballCard200] = 1;
		} else if (_random.getRandomNumber(99) < 33) {
			showItem(item, 2, 1);
		} else {
			showItem(item, 2, 3 + _random.getRandomBit());
		}
		break;
	case kBelt:
		if (!flags[kChapter2Phase])
			showItem(item, 3, 0);
		else
			showItem(item, 3, 1 + _random.getRandomBit());
		break;
	case kBat:
		if (!flags[kUsedBatWithFalconSpirit201_2]) {
			showItem(item, 4, _random.getRandomBit());
		} else if (!flags[kExaminedBat200]) {
			showItem(item, 4, 2);
			flags[kExaminedBat200] = 1;
		} else {
			showItem(item, 4, _random.getRandomNumber(2));
		}
		break;
	case kClaw:
		if (!flags[kUsedClawWithBlackboard203]) {
			showItem(item, 5, _random.getRandomBit());
		} else if (!flags[kExaminedClaw200]) {
			showItem(item, 5, 2);
			flags[kExaminedClaw200] = 1;
		} else if (_random.getRandomNumber(99) < 50) {
			showItem(item, 5, 2);
		} else {
			showItem(item, 5, _random.getRandomBit());
		}
		break;
	case kRope:
		showItem(item, 6, nextLine(kExaminedRope200, 2));
		break;
	case kLizsRecorder:
		showItem(item, 7, _random.getRandomBit());
		break;
	case kCamera:
		if (!flags[kUsedCameraWithFalconSpirit201]) {
			showItem(item, 8, 0);
		} else if (!flags[kExaminedCamera200] || _random.getRandomNumber(99) < 70) {
			showItem(item, 8, 1);
			flags[kExaminedCamera200] = 1;
		} else {
			showItem(item, 8, 0);
		}
		break;
	case kLeaf:
		showItem(item, 9, nextLine(kExaminedLeaf200, 2));
		break;
	case kSaltOrLemon:
		if (!flags[kTookSaltAndLemon200]) {
			showItem(item, 10, 0);
			take(kSaltAndLemon, -1);
			flags[kTookSaltAndLemon200] = 1;
		} else {
			showItem(item, 10, 1 + _random.getRandomBit());
		}
		break;
	case kSaltAndLemon:
		showItem(item, 11, _random.getRandomBit());
		break;
	case kSoulExtractor:
		showItem(item, 12, _random.getRandomBit());
		break;
	case kNoPressPass:
		roll = _random.getRandomNumber(2);
		if (flags[kExaminedNoPressPass200] < 3) {
			roll = flags[kExaminedNoPressPass200];
			++flags[kExaminedNoPressPass200];
		}
		switch (roll) {
		case 0:
			inventoryLine(14, 0);
			break;
		case 1:
			inventoryLine(14, 1);
			if (flags[kUsedBatWithFalconSpirit201_2])
				inventoryLine(14, 2);
			break;
		case 2:
			inventoryLine(14, 3);
			break;
		}
		break;
	case kSprayCans:
		if (!flags[kUsedSprayCansWithTeletransporterBooth206]) {
			showItem(item, 13, _random.getRandomBit());
		} else if (!flags[kExaminedSprayCans200]) {
			showItem(item, 13, 2);
			flags[kExaminedSprayCans200] = 1;
		} else {
			showItem(item, 13, _random.getRandomNumber(2));
		}
		break;
	default:
		break;
	}
}

void NextBigThingEngine::combineChapter2(byte item) {
	if (item == kNoPressPass) {
		// It is not there.
		switch (_held) {
		case kBelt:
		case kRope:
			inventoryLine(16, 0);
			return;
		case kBat:
			inventoryLine(17, 0);
			return;
		case kClaw:
			inventoryLine(19, 0);
			return;
		case kCamera:
			inventoryLine(18, 0);
			return;
		default:
			break;
		}
	}
	switch (_held) {
	case kHat:
	case kCamera:
		if (item == kHat || item == kCamera)
			inventoryLine(25, 0);
		else if (_held == kCamera && item == kBelt)
			inventoryLine(55, _random.getRandomBit());
		else
			refuse();
		break;
	case kLeaf:
	case kSaltAndLemon:
		if (item == kLeaf || item == kSaltAndLemon)
			inventoryLine(24, 0);
		else
			refuse();
		break;
	case kBat:
	case kClaw:
		inventoryLine(53, 0);
		break;
	case kBelt:
	case kRope:
		inventoryLine(54, _random.getRandomBit());
		break;
	case kSoulExtractor:
		inventoryLine(52, _random.getRandomBit());
		break;
	case kSprayCans:
		inventoryLine(55, _random.getRandomBit());
		break;
	default:
		refuse();
		break;
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
