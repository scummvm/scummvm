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

void NextBigThingEngine::startChapter3() {
	// Dan arrives in the temple of Krom-Ha.
	_state.items = {kNoTickets, kTempleBat, kRemoteControl};
	_musics[kTempleMusic].setPiece(2, 0, 0);
	enter(kTheaterBooth, 1);
}

void NextBigThingEngine::updateChapter3Sounds() {
	_noises[0].stop();
	_noises[1].stop();
}

void NextBigThingEngine::advanceChapter3Sounds(uint elapsed) {
	// Two pieces take turns, and each of them has two versions. In the crypt there is no music, until somebody finds the mummy.
	const bool allowed = _state.room == kCrypt ? _state.flags[kOpenedSarcophagus304] :
		!_musics[kCharacterMusic].isPlaying() && !_musics[kLoveMusic].isPlaying() && !_inConversation;
	if (allowed && _state.room != kTheaterBooth)
		keepMusic(kTempleMusic, (_musics[kTempleMusic].sample() < 2 ? 2 : 0) + _random.getRandomBit(), kMusicVolume, elapsed);
}

void NextBigThingEngine::chapter3MovieCue(const Common::String &name, uint frame) {
	if (name == "VC01" && frame == 1800)
		playTheme(6, kMusicVolume, 2500, 0, kCharacterMusic);
	else if (name == "VC03" && frame == 336)
		resumeMusic(kTempleMusic, kMusicVolume, 0.5f, 2500);
	else if (name == "VC06" && frame == 900)
		resumeMusic(kTempleMusic, kMusicVolume, 0.5f, 3000);
}

void NextBigThingEngine::chapter3Goals(byte *goals) const {
	const byte *flags = _state.flags;
	if (flags[kVisitedRoom301]) {
		goals[18] = flags[kFoundPassage300] ? 2 : 1;
		goals[19] = flags[kFoundPassage300] ? 2 : 1;
	}
	if (flags[kVisitedRoom302]) {
		goals[20] = flags[kGaveEverything302] ? 2 : 1;
		goals[21] = flags[kRightAnswers302] == 5 ? 2 : 1;
	}
	if (flags[kVisitedRoom304])
		goals[22] = flags[kOpenedSarcophagus304] ? 2 : 1;
}

void NextBigThingEngine::chapter3Hint() {
	const byte *flags = _state.flags;
	if (!flags[kVisitedRoom302]) {
		hint(2, 2);
	} else if (!flags[kTookCoin301]) {
		setHelpGesture(2);
		hint(3, 3, 1, 13);
	} else if (!flags[kTookStaff303]) {
		setHelpGesture(2);
		hint(4, 4, 2);
	} else if (!flags[kVisitedRoom304]) {
		hint(5, 5, 3);
	} else if (!flags[kOpenedSarcophagus304]) {
		hint(6, 6);
	} else if (!flags[kTookDagger304]) {
		setHelpGesture(2);
		hint(7, 7, 4);
	} else if (!flags[kTookEmergencySign302]) {
		setHelpGesture(1);
		hint(8, 8, 5, 6);
	} else if (!flags[kMetPazzo305]) {
		hint(9, 9);
	} else if (!flags[kSeenTrick305]) {
		hint(10, 10);
	} else if (!flags[kTookMagicWand305]) {
		setHelpGesture(1);
		hint(11, 11, 7);
	} else if (!flags[kVisitedRoom309]) {
		hint(12, 5, 3);
	} else if (!flags[kUsedTopHatWithPyramid309]) {
		hint(13, 12, 8);
	} else if (!flags[kUsedMagicWandWithSpinningTopHat309]) {
		hint(14, 13, 9, 10);
	} else if (!flags[kTookPyramid305]) {
		setHelpGesture(1);
		hint(15, 14, 8);
	} else if (!flags[kGaveEverything302]) {
		hint(16, 15);
	} else if (flags[kRightAnswers302] < 5) {
		setHelpGesture(2);
		hint(17, 16);
	} else if (!flags[kTookBookOfTheDead303]) {
		hint(18, 17, 11, 12);
	} else {
		hint(19, 18, 8);
	}
}

NextBigThingEngine::ItemInfo NextBigThingEngine::chapter3Item(byte item) const {
	static const ItemInfo items[] = {
		{0, 1, 49}, {0, 1, 49}, {1, 50, 98}, {2, 99, 147}, {3, 148, 196}, {4, 197, 341}, {5, 342, 390}, {6, 391, 439},
		{7, 440, 488}, {8, 489, 537}, {9, 635, 683}, {10, 684, 732}
	};
	assert(item && item <= ARRAYSIZE(items));
	// The book opens at a page.
	if (item == kBookOfTheDead && _state.flags[kOpenedBookOfTheDead300])
		return {8, 538, 634};
	return items[item - 1];
}

void NextBigThingEngine::examineChapter3(byte item) {
	byte *flags = _state.flags;
	switch (item) {
	case kNoTickets:
		inventoryLine(0, nextLine(kExaminedNoTickets300, 2));
		break;
	case kTempleBat:
		showItem(item, 2, nextLine(kExaminedBat300, 2));
		break;
	case kCoin:
		if (!flags[kGaveCoin302]) {
			showItem(item, 3, nextLine(kExaminedCoin300, 2));
		} else if (flags[kExaminedCoin300] < 3) {
			showItem(item, 3, 2);
			flags[kExaminedCoin300] = 3;
		} else {
			showItem(item, 3, _random.getRandomNumber(2));
		}
		break;
	case kStaff:
		if (!flags[kGaveStaff302]) {
			showItem(item, 4, nextLine(kExaminedStaff300, 2));
		} else if (flags[kExaminedStaff300] < 3) {
			showItem(item, 4, 2);
			flags[kExaminedStaff300] = 3;
		} else {
			showItem(item, 4, _random.getRandomNumber(2));
		}
		break;
	case kEmergencySign:
		if (!flags[kGaveEmergencySign302]) {
			showItem(item, 5, nextLine(kExaminedEmergencySign300, 2));
		} else if (flags[kExaminedEmergencySign300] < 3) {
			showItem(item, 5, 2);
			flags[kExaminedEmergencySign300] = 3;
		} else {
			showItem(item, 5, _random.getRandomNumber(2));
		}
		break;
	case kPyramid:
		if (!flags[kGavePyramid302]) {
			showItem(item, 6, 0);
		} else if (!flags[kTookBookOfTheDead303]) {
			if (!flags[kExaminedPyramid300]) {
				showItem(item, 6, 1);
				flags[kExaminedPyramid300] = 1;
			} else {
				showItem(item, 6, _random.getRandomBit());
			}
		} else if (flags[kExaminedPyramid300] < 2) {
			showItem(item, 6, 2);
			flags[kExaminedPyramid300] = 2;
		} else {
			showItem(item, 6, _random.getRandomNumber(2));
		}
		break;
	case kTopHat:
		showItem(item, 7, nextLine(kExaminedTopHat300, 2));
		break;
	case kMagicWand:
		showItem(item, 8, nextLine(kExaminedMagicWand300, 2));
		break;
	case kBeetle:
		showItem(item, 9, flags[kExaminedBeetle300], 2);
		flags[kExaminedBeetle300] = 1;
		break;
	case kBookOfTheDead:
		showItem(item, 10, 0);
		break;
	case kRemoteControl:
		if (!flags[kUsedRemoteControlWithTeletransporterBooth305]) {
			showItem(item, 11, 0);
		} else if (!flags[kExaminedRemoteControl300]) {
			showItem(item, 11, 1);
			flags[kExaminedRemoteControl300] = 1;
		} else {
			showItem(item, 11, _random.getRandomBit());
		}
		break;
	case kDagger:
		if (!flags[kGaveDagger302]) {
			showItem(item, 12, nextLine(kExaminedDagger300, 2));
		} else if (flags[kExaminedDagger300] < 3) {
			showItem(item, 12, 2);
			flags[kExaminedDagger300] = 3;
		} else {
			showItem(item, 12, _random.getRandomNumber(2));
		}
		break;
	default:
		break;
	}
}

void NextBigThingEngine::combineChapter3(byte item) {
	const auto together = [&](byte one, byte other) { return (item == one && _held == other) || (item == other && _held == one); };
	if (together(kPyramid, kBookOfTheDead)) {
		_state.flags[kOpenedBookOfTheDead300] = 1;
		showItem(kBookOfTheDead, 14, 0, 1);
		_held = 0;
		_state.flags[kFoundPassage300] = 1;
		enter(kBedroom, 3);
		return;
	}
	if (together(kMagicWand, kBookOfTheDead)) {
		inventoryLine(23, 0);
		return;
	}
	if (together(kDagger, kBookOfTheDead)) {
		inventoryLine(22, 0);
		return;
	}
	if (item == kNoTickets && (_held == kTempleBat || _held == kStaff || _held == kMagicWand || _held == kDagger)) {
		// They are not there.
		inventoryLine(_held == kMagicWand ? 16 : _held == kDagger ? 18 : 15, 0);
		return;
	}
	switch (_held) {
	case kTempleBat: {
		byte &count = _state.flags[kUsedBat300];
		const uint line = count < 3 ? count++ : _random.getRandomBit() ? 0 : 1 + _random.getRandomBit();
		inventoryLine(17, MIN<uint>(line, 1));
		if (line == 2)
			inventoryLine(17, 2);
		break;
	}
	case kMagicWand:
		inventoryLine(20, 0);
		break;
	case kDagger:
		if (item == kBeetle)
			inventoryLine(20, 0);
		else
			inventoryLine(19, nextLine(kUsedDagger300, 2));
		break;
	case kRemoteControl:
		inventoryLine(21, _random.getRandomBit());
		break;
	default:
		refuse();
		break;
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
