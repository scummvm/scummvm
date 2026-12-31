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

void NextBigThingEngine::startChapter4() {
	// Liz is on the zeppelin of FitzRandolph.
	_state.items = {kGlove};
	enter(kArmchair, 0);
}

void NextBigThingEngine::updateChapter4Sounds() {
	_noises[0].stop();
	if (_state.room == kArmchair) {
		_musics[kZeppelinMusic].leave();
		if (_state.flags[kVisitedRoom421])
			playArmchairMusic();
		return;
	}
	_musics[kArmchairMusic].fadeOut(2000);
	_musics[kWhistleMusic].fadeOut(200);
	if (_state.room == kTrophyRoom) {
		_musics[kZeppelinMusic].leave();
		if (_state.flags[kVisitedRoom405])
			resumeMusic(kTrophyRoomMusic, kMusicVolume);
		else
			playMusic(kTrophyRoomMusic, 12, kMusicVolume);
	} else {
		_musics[kTrophyRoomMusic].leave();
		// While the cook is called there is another music, and then a movie in the lounge.
		if (_way != 4)
			resumeMusic(kZeppelinMusic, kMusicVolume);
	}
}

void NextBigThingEngine::advanceChapter4Sounds(uint elapsed) {
	if (_state.room == kTrophyRoom)
		keepMusic(kTrophyRoomMusic, 12, kMusicVolume, elapsed);
	else if (_state.room != kArmchair)
		keepMusic(kZeppelinMusic, 9 + _random.getRandomNumber(2), kMusicVolume, elapsed);
}

void NextBigThingEngine::playArmchairMusic() {
	playTheme(15, 0.6f, 0, 0, kArmchairMusic);
	playTheme(16, 0, 0, 0, kWhistleMusic);
}

void NextBigThingEngine::chapter4MovieCue(const Common::String &name, uint frame) {
	if (name == "VD02" && frame == 720) {
		playArmchairMusic();
	} else if (name == "VD07" && frame == 1830) {
		// This music is not one of the chapter, because it goes on in chapter 6.
		_audio.play("RESOURCE.S00", 65, Audio::Mixer::kMusicSoundType, _musics[kLastMusic], 0, 0.5f, GameAudio::kLoop);
		_musics[kLastMusic].set(0.7f, 0.5f);
	}
}

void NextBigThingEngine::chapter4Goals(byte *goals) const {
	const byte *flags = _state.flags;
	if (chapter() >= 4) {
		goals[13] = flags[kUsedSkiPoleWithCurtainRing402] ? 2 : 1;
		goals[14] = flags[kOpenedSafe401] ? 2 : 1;
		goals[15] = flags[kTookSpeech401] ? 2 : 1;
	}
	if (flags[kAsked406_92_20])
		goals[16] = flags[kVisitedRoom401_2] ? 2 : 1;
	if (flags[kSeenBox405])
		goals[17] = flags[kUsedPistolWithBox405] ? 2 : 1;
}

void NextBigThingEngine::chapter4Hint() {
	const byte *flags = _state.flags;
	if (!flags[kVisitedRoom401_2]) {
		if (!flags[kAsked406_92_20]) {
			setHelpGesture(2);
			hint(1, 1);
		} else if (!flags[kSeenShelves404]) {
			hint(2, 2, 1);
		} else {
			setHelpGesture(1);
			hint(3, 3);
		}
	} else if (!flags[kTookSpeech401]) {
		if (!flags[kTookSyringe406]) {
			setHelpGesture(2);
			hint(4, 4, 2);
		} else if (!flags[kTookDarts405]) {
			setHelpGesture(2);
			hint(5, 5, 3);
		} else if (!flags[kFilledSyringe400]) {
			setHelpGesture(1);
			hint(6, 6, 4, 5);
		} else {
			setHelpGesture(1);
			hint(7, 7, 6, 7);
		}
	} else if (!flags[kTookPenKnife406]) {
		setHelpGesture(2);
		hint(8, 8, 8);
	} else if (!flags[kTookPistol405]) {
		setHelpGesture(2);
		hint(9, 8, 9);
	} else if (flags[kUsedDarts400] < 2) {
		hint(10, 10, 5);
	} else if (!flags[kSeenBox405]) {
		setHelpGesture(1);
		hint(11, 11, 11);
	} else if (!flags[kUsedPistolWithBox405]) {
		hint(12, 12);
	} else if (!flags[kUsedPulley405]) {
		setHelpGesture(1);
		hint(13, 13, 11);
	} else if (!flags[kTookStrap405]) {
		setHelpGesture(1);
		countHint(14);
		showHintPicture(12);
		sayHint(14);
	} else if (!flags[kTookSkiPole405]) {
		hint(15, 15, 13);
	} else if (!flags[kTookMold406]) {
		setHelpGesture(2);
		hint(16, 4, 2);
		sayHint(16);
	} else if (!flags[kUsedSkiPoleWithMold400]) {
		hint(17, 17, 14, 15);
	} else if (!flags[kUsedSkiPoleWithCurtainRing402]) {
		setHelpGesture(1);
		hint(18, 18, 16, 17);
	} else if (flags[kUsedCart401] < 10) {
		hint(19, 19, 18);
	} else if (!flags[kUsedDessertCartWithSafe401]) {
		hint(20, 20, 18);
	} else if (!flags[kUsedStrapWithSafe401]) {
		setHelpGesture(2);
		hint(21, 21, 19);
	} else if (!flags[kTookParachute406]) {
		setHelpGesture(2);
		hint(22, 22, 20);
	} else if (flags[kUsedParachuteWithSafe401] != 1) {
		setHelpGesture(1);
		hint(23, 23, 21);
	} else {
		setHelpGesture(2);
		hint(24, 24);
	}
}

NextBigThingEngine::ItemInfo NextBigThingEngine::chapter4Item(byte item) const {
	static const ItemInfo items[] = {
		{0, 1, 49}, {1, 50, 98}, {4, 197, 245}, {5, 246, 294}, {7, 344, 392}, {8, 638, 686}, {10, 736, 784},
		{11, 785, 833}, {12, 834, 882}, {13, 883, 931}, {14, 932, 980}
	};
	const byte *flags = _state.flags;
	assert(item && item <= ARRAYSIZE(items));
	if (item == kSyringe && flags[kFilledSyringe400])
		return flags[kFilledSyringe400] == 1 ? ItemInfo(2, 99, 147) : ItemInfo(3, 148, 196);
	if (item == kPistol && flags[kLoadedPistol400])
		return ItemInfo(6, 295, 343);
	// There are fewer and fewer of them.
	if (item == kDarts)
		return ItemInfo(7, 344 + flags[kUsedDarts400] * 49, 392 + flags[kUsedDarts400] * 49);
	if (item == kSkiPole && flags[kUsedSkiPoleWithMold400])
		return ItemInfo(9, 687, 735, flags[kUsedSkiPoleWithCurtainRing402] ? 2 : 1);
	return items[item - 1];
}

void NextBigThingEngine::examineChapter4(byte item) {
	byte *flags = _state.flags;
	switch (item) {
	case kGlove:
		showItem(item, 1, nextLine(kExaminedGlove400, 2));
		break;
	case kSyringe:
		if (flags[kFilledSyringe400] == 1)
			showItem(item, 2, 2);
		else
			showItem(item, 2, (flags[kFilledSyringe400] ? 3 : 0) + _random.getRandomBit());
		break;
	case kMold:
		if (flags[kExaminedMold400] < 2)
			showItem(item, 3, 0, ++flags[kExaminedMold400]);
		else
			showItem(item, 3, 0);
		break;
	case kPistol:
		if (flags[kLoadedPistol400]) {
			showItem(item, 4, 2);
		} else if (!flags[kUsedPistolWithBox405]) {
			showItem(item, 4, _random.getRandomBit());
		} else if (!flags[kExaminedPistol400]) {
			showItem(item, 4, 3);
			flags[kExaminedPistol400] = 1;
		} else {
			showItem(item, 4, _random.getRandomBit() * 3);
		}
		break;
	case kDarts:
		if (!flags[kExaminedDarts400]) {
			showItem(item, 5, 0);
			flags[kExaminedDarts400] = 1;
		} else {
			showItem(item, 5, _random.getRandomBit() * (flags[kTookSpeech401] ? 2 : 1));
		}
		break;
	case kSkiPole:
		showItem(item, 6, itemInfo(item).nameVariant);
		break;
	case kPenKnife:
		showItem(item, 7, nextLine(kExaminedPenKnife400, 2));
		break;
	case kParachute:
		showItem(item, 8, nextLine(kExaminedParachute400, 2));
		break;
	case kStrap:
	case kSpeech: {
		// After the first time she adds the second line only now and then.
		const Flag flag = item == kStrap ? kExaminedStrap400 : kExaminedSpeech400;
		const uint row = item == kStrap ? 9 : 11;
		const bool first = !flags[flag];
		if (nextLine(flag, 2))
			showItem(item, row, 2);
		else
			showItem(item, row, 0, first || !_random.getRandomNumber(3) ? 1 : -1);
		break;
	}
	case kDessertCart:
		showItem(item, 10, nextLine(kExaminedDessertCart400, 2));
		break;
	default:
		break;
	}
}

void NextBigThingEngine::combineChapter4(byte item) {
	byte *flags = _state.flags;
	const auto together = [&](byte one, byte other) { return (item == one && _held == other) || (item == other && _held == one); };
	if (together(kSkiPole, kMold)) {
		inventoryLine(12, 0);
		_held = 0;
		removeItem(kMold);
		flags[kUsedSkiPoleWithMold400] = 1;
		showItem(kSkiPole, 12, 1);
	} else if (together(kPistol, kDarts)) {
		if (flags[kLoadedPistol400]) {
			inventoryLine(13, 0);
			return;
		}
		_held = 0;
		flags[kUsedDarts400] = MIN(5, flags[kUsedDarts400] + 2);
		flags[kLoadedPistol400] = 1;
		showItem(kPistol, 13, flags[kEverLoadedPistol400] ? 2 : 1);
		flags[kEverLoadedPistol400] = 1;
	} else if (together(kSyringe, kDarts)) {
		if (flags[kFilledSyringe400] == 1) {
			refuse();
		} else if (flags[kTookSpeech401]) {
			inventoryLine(15, 2);
		} else {
			inventoryLine(15, 0);
			_held = 0;
			++flags[kUsedDarts400];
			flags[kFilledSyringe400] = 1;
			showItem(kSyringe, 15, 1);
		}
	} else if (item == kGlove && _held != kGlove) {
		inventoryLine(14, nextLine(kUsedGlove400, 2));
	} else {
		refuse();
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
