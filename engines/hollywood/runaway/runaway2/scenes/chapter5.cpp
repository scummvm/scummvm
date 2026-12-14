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

#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

namespace {

bool scriptedScene(RunawayEngine &, uint) {
	return false;
}

} // End of anonymous namespace

const Room kScene4060 = {
	kFlashback, 1024, 600, 17, {}, nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0, scriptedScene
};

const Room kScene4150 = {
	kInterview, 1024, 600, 8, {}, nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0, scriptedScene
};

const Room kScene4160 = {
	kDive, 1024, 600, 22, {}, nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0, scriptedScene
};

const Room kScene4170 = {
	kLaunch, 1560, 600, 22, {0, 0, 180, 0}, nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0, scriptedScene
};

void RunawayEngine::enterChapterFive(uint entry) {
	switch (_room->id) {
	case kSeaLock: enterSeaLock(entry); break;
	case kWheelhouse: enterWheelhouse(entry); break;
	case kWorkshop: enterWorkshop(entry); break;
	case kDeck: enterDeck(entry); break;
	case kHallway: enterHallway(entry); break;
	case kStairwell: enterStairwell(entry); break;
	case kTank: enterTank(entry); break;
	case kFlashback:
		_position = Common::Point(512, 400);
		movie(56);
		animate(12, 0, 19, true);
		reply(70, 0, 29);
		animate(12, 20, 52, true);
		say(80);
		animate(12, 0, 0);
		reply(70, 1, 29);
		animate(6, 1, 36);
		animate(6, 37, 64, true);
		reply(70, 2, 29);
		animate(8, 73, 84, true);
		say(80, 2);
		animate(4, 0, 25);
		animate(8, 43, 50);
		reply(90, 3, 35);
		say(80, 3);
		animate(6, 65, 69);
		animate(6, 70, 85, true);
		reply(90, 4, 35);
		animate(6, 86, 102);
		say(80, 4);
		animate(4, 50, 72, true);
		reply(90, 5, 35);
		animate(4, 26, 26);
		say(80, 5);

		// The background animation runs independently of the rest of the dialogue.
		animate(10, 0, 0);
		for (uint line = 6; line <= 8; line += 2) {
			animate(6, 102, 85, true);
			reply(90, line, 35);
			animate(4, 37, 44, true);
			reply(70, line, 29);
			animate(4, 45, 49);
			animate(6, 86, 102);
			if (line == 6)
				say(80, 6);
			reply(90, line + 1, 35);
			say(80, line + 1);
		}
		animate(6, 102, 85, true);
		reply(90, 10, 35);
		goTo(flag(kMetRutger) ? 4114 : 4113);
		break;
	case kInterview:
		_position = Common::Point(512, 400);
		movie(33);
		goTo(4093);
		break;
	case kDive:
		_position = Common::Point(512, 400);
		movie(entry);
		switch (entry) {
		case 4161: goTo(4095); break;
		case 4162: case 4163: goTo(4096); break;
		case 4164: goTo(4097); break;
		case 4165: goTo(4098); break;
		case 4166: goTo(4099); break;
		case 4167: goTo(5000); break;
		}
		break;
	case kLaunch:
		_position = Common::Point(552, 400);
		background(15);
		reply(50, 0, 48);
		say(50, 1);
		animate(16, 10, 29);
		animate(16, 30, 84, true);
		reply(50, 2, 48);
		reply(50, 3, 48);
		background(19);
		say(51);
		animate(18, 0, 9);
		animate(18, 10, 45, true);
		reply(51, 1, 48);
		animate(18, 46, 64, true);
		reply(51, 2, 48);
		effect(99);
		delay(1000);
		effect(97);
		say(51, 3);
		setPosition(512, 400, 4);
		background(20);
		delay(2000);
		say(57);
		delay(2000);
		reply(57, 1, 48);
		animate(21, 11, 13);
		animate(21, 16, 47);
		animate(21, 13, 11);
		say(57, 2);
		background(0);
		setPosition(1002, 471, 5);
		animate(7, 0, 13);
		reply(52, 0, 48);
		say(52, 1);
		approach(1002, 471, 1);
		animate(8, 0, 9);
		say(52, 2);
		animate(8, 35, 42);
		effect(118);
		background(9);
		setPosition(1002, 471, 1);
		reply(52, 3, 30);
		approach(1002, 471, 7);
		animate(13, 13, 13);
		reply(52, 4, 48);
		animate(13, 24, 38);
		animate(14, 0, 100);
		movie(57);
		setFlag(kSawToolbox);
		goTo(4094);
		break;
	default: break;
	}
}

bool RunawayEngine::turnToSpeakOnYacht() {
	if (_inventory)
		return true;
	if (_entry == 4080 && !_animation && !_heldAnimation && !flag(kGotArticle)) {
		_npcTalking = true;
		return _npcFrame == 137 && _overlayFrame == 92;
	}
	if (_room->id == kWheelhouse && (_entry != 4091 || flag(kMetSushi))) {
		_npcTalking = true;
		return _npcFrame == 60;
	}
	if (_room->id == kWorkshop && flag(kMetRutger) && _heldAnimation != 7) {
		_npcTalking = true;
		return _npcFrame == 23 || _npcFrame == 89 || _npcFrame == 243;
	}
	if (_room->id == kStairwell && !flag(kCamilleAway) && _commands.front().x == kCamilleColor) {
		_npcTalking = true;
		return _npcFrame == 55;
	}
	if (_room->id == kDeck && _commands.front().x == 35) {
		_npcTalking = true;
		return _npcFrame == 89;
	}
	return true;
}

void RunawayEngine::advanceChapterFive() {
	switch (_room->id) {
	case kHallway: advanceHallway(); break;
	case kStairwell: advanceCamille(); break;
	case kFlashback:
		if ((_animation == 10 || _overlayFrame) && _overlayFrame < 340) {
			switch (++_overlayFrame) {
			case 1: _audio.playAmbientEffect(40); break;
			case 122: _audio.playEffect(44); break;
			case 230: _audio.playEffect(41); break;
			case 339:
				_audio.playAmbientEffect(43);
				_audio.playEffect(42);
				break;
			}
		}
		break;
	case kSeaLock: advanceSeaLock(); break;
	case kWheelhouse: advanceWheelhouse(); break;
	case kWorkshop: advanceSaturn(); break;
	case kDeck: advanceRutger(); break;
	default: break;
	}
	if (_doorDirection)
		advanceYachtDoor();
}

uint RunawayEngine::openDoorFrame() const {
	if (_room->id == kHallway)
		return _overlay == 11 ? 20 : 129;
	return 90;
}

// The keypad, wheel and door keep moving while Brian walks or talks.
// The last part of each bank contains separate frames for locking the door.
void RunawayEngine::advanceYachtDoor() {
	if (_room->id == kHallway && _overlay == 11) {
		_overlayFrame += _doorDirection;
		if (_overlayFrame == 19 && _doorDirection < 0)
			_audio.playEffect(33);
		if (!_overlayFrame || _overlayFrame == 20)
			_doorDirection = 0;
		return;
	}

	const bool hall = _room->id == kHallway;
	const uint open = openDoorFrame();
	const uint wheel = hall ? 74 : 35;
	const uint lock = hall ? 130 : 91;
	const uint last = hall ? 163 : 125;
	const uint sample = hall || (_room->id == kStairwell && _overlay == 5) ? 50 : 51;
	for (uint i = 0; i < 2 && _doorDirection; ++i) {
		if (_doorDirection > 0) {
			if (_overlayFrame == 2)
				_audio.playEffect(sample);
			if (_overlayFrame == wheel)
				_audio.playEffect(54 + randomVariant(2));
			if (hall && _overlayFrame == 40)
				_overlayFrame = wheel;
			else if (++_overlayFrame == open)
				_doorDirection = 0;
		} else if (_overlayFrame >= lock) {
			if (_overlayFrame == lock)
				_audio.playEffect(sample);
			if (_overlayFrame == last) {
				_overlayFrame = hall ? 40 : 0;
				if (!hall)
					_doorDirection = 0;
			} else {
				++_overlayFrame;
			}
		} else {
			if (_overlayFrame == open)
				_audio.playEffect(54 + randomVariant(2));
			if (!--_overlayFrame) {
				_doorDirection = 0;
			} else if (_overlayFrame == wheel) {
				_audio.playEffect(52);
				_overlayFrame = lock;
			}
		}
	}
}

void RunawayEngine::chapterFiveCues(uint first, uint last) {
	// Brian uses the same ladder frames in both directions.
	if (_reverseAnimation && !(_room->id == kTank && _animation == 27))
		return;

	static const AnimationCue cues[] = {
		{kFlashback, 4, 1, 32, 4}, {kFlashback, 4, 7, 32, 4}, {kFlashback, 4, 13, 32, 4}, {kFlashback, 4, 20, 32, 4},
		{kFlashback, 6, 2, 32, 4}, {kFlashback, 6, 6, 32, 4}, {kFlashback, 6, 9, 32, 4}, {kFlashback, 6, 12, 32, 4},
		{kFlashback, 6, 15, 32, 4}, {kFlashback, 6, 19, 32, 4}, {kFlashback, 6, 23, 32, 4}, {kFlashback, 6, 26, 32, 4},
		{kFlashback, 6, 30, 32, 4}, {kFlashback, 6, 33, 32, 4}, {kFlashback, 6, 37, 32, 4}, {kFlashback, 6, 40, 32, 4},
		{kFlashback, 6, 43, 32, 4}, {kFlashback, 6, 47, 32, 4}, {kFlashback, 6, 51, 32, 4}, {kFlashback, 6, 54, 32, 4},
		{kFlashback, 6, 58, 32, 4}, {kFlashback, 6, 62, 32, 4},
		{kSeaLock, 21, 178, 153, 1}, {kSeaLock, 21, 196, 154, 1}, {kSeaLock, 21, 201, 24, 4},
		{kSeaLock, 21, 207, 24, 4}, {kSeaLock, 21, 213, 24, 4}, {kSeaLock, 25, 57, 152, 1},
		{kSeaLock, 43, 40, 105, 1}, {kSeaLock, 43, 42, 105, 1}, {kSeaLock, 43, 89, 107, 1},
		{kSeaLock, 43, 90, 106, 1}, {kSeaLock, 43, 153, 109, 1}, {kSeaLock, 43, 165, 108, 1},
		{kSeaLock, 45, 8, 157, 2}, {kSeaLock, 45, 18, 157, 2}, {kSeaLock, 45, 25, 157, 2},
		{kSeaLock, 45, 33, 157, 2}, {kSeaLock, 45, 42, 157, 2}, {kSeaLock, 45, 52, 157, 2},
		{kSeaLock, 45, 70, 157, 2}, {kSeaLock, 45, 78, 157, 2}, {kSeaLock, 45, 86, 157, 2},
		{kWheelhouse, 12, 6, 36, 4}, {kWheelhouse, 12, 12, 36, 4}, {kWheelhouse, 12, 18, 36, 4},
		{kWheelhouse, 12, 24, 36, 4}, {kWheelhouse, 12, 29, 36, 4}, {kWheelhouse, 12, 33, 133, 1},
		{kWheelhouse, 12, 56, 134, 1}, {kWheelhouse, 12, 74, 132, 1},
		{kWheelhouse, 14, 2, 132, 1}, {kWheelhouse, 14, 6, 134, 1}, {kWheelhouse, 14, 10, 133, 1},
		{kWheelhouse, 14, 66, 36, 4}, {kWheelhouse, 14, 72, 36, 4}, {kWheelhouse, 14, 76, 36, 4},
		{kWheelhouse, 22, 66, 36, 4}, {kWheelhouse, 22, 70, 36, 4}, {kWheelhouse, 22, 88, 36, 4},
		{kWheelhouse, 22, 93, 36, 4}, {kWheelhouse, 24, 29, 36, 4}, {kWheelhouse, 24, 43, 36, 4},
		{kWheelhouse, 24, 44, 139, 1},
		{kDeck, 7, 5, 16, 4}, {kDeck, 7, 11, 16, 4}, {kDeck, 7, 18, 16, 4}, {kDeck, 9, 7, 16, 4},
		{kDeck, 9, 12, 16, 4}, {kDeck, 9, 18, 16, 4}, {kDeck, 9, 21, 16, 4},
		{kHallway, 13, 5, 36, 4}, {kHallway, 13, 10, 36, 4}, {kHallway, 13, 14, 32, 1},
		{kHallway, 13, 19, 33, 1}, {kHallway, 13, 23, 36, 4}, {kHallway, 13, 33, 34, 1},
		{kHallway, 13, 41, 35, 1}, {kHallway, 13, 46, 34, 1}, {kHallway, 15, 6, 36, 4},
		{kHallway, 15, 12, 36, 4}, {kHallway, 15, 16, 36, 4}, {kHallway, 20, 5, 36, 4},
		{kHallway, 20, 10, 36, 4}, {kHallway, 20, 15, 36, 4}, {kHallway, 22, 8, 25, 1},
		{kHallway, 22, 14, 26, 1}, {kHallway, 22, 20, 27, 1}, {kHallway, 22, 26, 28, 1},
		{kHallway, 22, 32, 29, 1}, {kHallway, 22, 38, 36, 4}, {kHallway, 22, 55, 36, 4},
		{kHallway, 22, 61, 36, 4},
		{kHallway, 24, 2, 36, 4}, {kHallway, 24, 15, 36, 4}, {kHallway, 24, 32, 36, 4},
		{kHallway, 24, 54, 140, 1}, {kHallway, 24, 68, 144, 1}, {kHallway, 24, 112, 141, 1},
		{kHallway, 24, 135, 142, 1}, {kHallway, 24, 142, 36, 4}, {kHallway, 24, 149, 36, 4},
		{kHallway, 24, 165, 143, 1}, {kHallway, 24, 186, 36, 4}, {kHallway, 24, 285, 36, 4},
		{kHallway, 28, 8, 36, 4}, {kHallway, 28, 15, 36, 4}, {kHallway, 28, 20, 36, 4},
		{kHallway, 28, 26, 36, 4}, {kHallway, 28, 31, 36, 4}, {kHallway, 28, 36, 36, 4},
		{kHallway, 28, 43, 36, 4}, {kHallway, 28, 49, 4, 4}, {kHallway, 28, 56, 4, 4},
		{kHallway, 28, 62, 4, 4}, {kHallway, 30, 1, 36, 4}, {kHallway, 30, 8, 36, 4},
		{kHallway, 30, 14, 4, 4}, {kHallway, 30, 21, 4, 4}, {kHallway, 30, 28, 4, 4},
		{kHallway, 30, 36, 4, 4},
		{kStairwell, 15, 89, 4, 4}, {kStairwell, 15, 93, 4, 4}, {kStairwell, 17, 7, 4, 4},
		{kStairwell, 17, 15, 4, 4}, {kStairwell, 17, 19, 4, 4}, {kStairwell, 17, 36, 4, 4},
		{kStairwell, 17, 54, 4, 4}, {kStairwell, 19, 2, 4, 4}, {kStairwell, 19, 7, 4, 4},
		{kStairwell, 25, 6, 4, 4}, {kStairwell, 25, 12, 4, 4}, {kStairwell, 25, 18, 44, 4},
		{kStairwell, 25, 24, 44, 4}, {kStairwell, 25, 30, 44, 4}, {kStairwell, 27, 7, 25, 1},
		{kStairwell, 27, 13, 26, 1}, {kStairwell, 27, 18, 27, 1}, {kStairwell, 27, 23, 28, 1},
		{kStairwell, 27, 31, 29, 1}, {kStairwell, 27, 51, 4, 4}, {kStairwell, 27, 59, 4, 4},
		{kStairwell, 29, 5, 44, 4}, {kStairwell, 29, 9, 25, 1}, {kStairwell, 29, 13, 26, 1},
		{kStairwell, 29, 18, 27, 1}, {kStairwell, 29, 23, 28, 1}, {kStairwell, 29, 27, 29, 1},
		{kStairwell, 29, 42, 44, 4}, {kStairwell, 29, 48, 44, 4}, {kStairwell, 29, 54, 4, 4},
		{kStairwell, 29, 65, 4, 4}, {kStairwell, 29, 72, 4, 4}, {kStairwell, 31, 3, 4, 4},
		{kStairwell, 31, 9, 4, 4}, {kStairwell, 31, 15, 4, 4}, {kStairwell, 31, 21, 44, 4},
		{kStairwell, 31, 27, 44, 4}, {kStairwell, 33, 0, 4, 4}, {kStairwell, 33, 6, 4, 4},
		{kStairwell, 35, 1, 4, 4}, {kStairwell, 35, 6, 4, 4},
		{kTank, 21, 8, 4, 4}, {kTank, 21, 14, 4, 4}, {kTank, 21, 21, 4, 4}, {kTank, 21, 27, 4, 4},
		{kTank, 21, 34, 4, 4}, {kTank, 21, 39, 4, 4}, {kTank, 21, 46, 4, 4}, {kTank, 21, 52, 4, 4},
		{kTank, 21, 57, 4, 4}, {kTank, 21, 61, 4, 4}, {kTank, 23, 1, 61, 2}, {kTank, 24, 9, 25, 1},
		{kTank, 24, 13, 26, 1}, {kTank, 24, 18, 27, 1}, {kTank, 24, 23, 28, 1}, {kTank, 24, 27, 29, 1},
		{kTank, 26, 5, 4, 4}, {kTank, 26, 15, 83, 1}, {kTank, 26, 15, 86, 1}, {kTank, 26, 52, 87, 1},
		{kTank, 26, 58, 4, 4}, {kTank, 26, 61, 4, 4}, {kTank, 26, 74, 87, 1}, {kTank, 27, 7, 4, 4},
		{kTank, 27, 12, 4, 4}, {kTank, 27, 19, 4, 4}, {kTank, 27, 26, 4, 4}, {kTank, 27, 34, 4, 4},
		{kTank, 27, 42, 4, 4}, {kTank, 27, 50, 4, 4}, {kTank, 27, 57, 4, 4}, {kTank, 27, 62, 4, 4},
		{kTank, 28, 26, 4, 4}, {kTank, 28, 34, 83, 1}, {kTank, 28, 34, 86, 1}, {kTank, 28, 68, 4, 4},
		{kTank, 28, 73, 84, 1}, {kTank, 28, 83, 85, 1}, {kTank, 28, 89, 4, 4}, {kTank, 28, 93, 4, 4},
		{kTank, 29, 6, 88, 1}, {kTank, 29, 22, 89, 1}, {kTank, 29, 31, 88, 1}, {kTank, 29, 37, 89, 1},
		{kTank, 30, 7, 112, 1}, {kTank, 30, 17, 113, 1}, {kTank, 30, 26, 114, 1},
		{kTank, 31, 4, 4, 4}, {kTank, 31, 11, 4, 4}, {kTank, 31, 16, 4, 4}, {kTank, 31, 22, 4, 4},
		{kTank, 31, 28, 4, 4}, {kTank, 31, 34, 4, 4}, {kTank, 31, 43, 4, 4}, {kTank, 31, 48, 4, 4},
		{kTank, 31, 56, 4, 4}, {kTank, 31, 62, 4, 4}, {kTank, 31, 68, 4, 4}, {kTank, 31, 74, 4, 4},
		{kTank, 31, 79, 4, 4}, {kTank, 31, 85, 4, 4}, {kTank, 31, 92, 4, 4},
		{kTank, 32, 1, 4, 4}, {kTank, 32, 8, 4, 4}, {kTank, 32, 15, 4, 4}, {kTank, 32, 18, 4, 4},
		{kTank, 33, 7, 4, 4}, {kTank, 33, 14, 4, 4}, {kTank, 33, 20, 4, 4}, {kTank, 33, 27, 4, 4},
		{kTank, 33, 33, 4, 4}, {kTank, 33, 39, 4, 4}, {kTank, 33, 46, 4, 4},
		{kTank, 46, 5, 4, 4}, {kTank, 46, 12, 4, 4}, {kTank, 46, 22, 4, 4}, {kTank, 46, 31, 4, 4},
		{kTank, 46, 39, 4, 4}, {kTank, 46, 49, 4, 4}, {kTank, 46, 56, 4, 4}, {kTank, 46, 61, 4, 4},
		{kTank, 46, 65, 4, 4}, {kTank, 46, 80, 4, 4}, {kTank, 46, 98, 4, 4}, {kTank, 46, 102, 4, 4},
		{kTank, 46, 117, 4, 4}, {kTank, 46, 123, 16, 4}, {kTank, 46, 131, 16, 4}, {kTank, 46, 139, 16, 4},
		{kTank, 46, 144, 16, 4},
		{kTank, 47, 13, 4, 4}, {kTank, 47, 19, 4, 4}, {kTank, 47, 25, 94, 1},
		{kTank, 48, 50, 82, 1}, {kTank, 48, 72, 80, 1}, {kTank, 48, 89, 81, 1},
		{kTank, 48, 126, 81, 1}, {kTank, 48, 142, 80, 1}, {kTank, 48, 156, 82, 1}, {kTank, 49, 6, 91, 1},
		{kTank, 51, 29, 65, 1}, {kTank, 51, 35, 66, 1}, {kTank, 51, 43, 4, 4}, {kTank, 51, 50, 4, 4},
		{kTank, 51, 59, 65, 1}, {kTank, 51, 66, 66, 1}, {kTank, 51, 73, 4, 4}, {kTank, 51, 74, 4, 4},
		{kTank, 51, 83, 65, 1}, {kTank, 51, 92, 4, 4}, {kTank, 51, 95, 66, 1}, {kTank, 51, 102, 4, 4},
		{kTank, 51, 102, 16, 4}, {kTank, 51, 107, 67, 1}, {kTank, 51, 114, 67, 1}, {kTank, 51, 122, 4, 4},
		{kTank, 51, 126, 16, 4}, {kTank, 51, 134, 16, 4}, {kTank, 51, 141, 16, 4}, {kTank, 51, 146, 16, 4},
		{kTank, 51, 151, 67, 1}, {kTank, 51, 155, 67, 1}, {kTank, 51, 170, 4, 4}, {kTank, 51, 171, 4, 4},
		{kTank, 52, 0, 83, 1}, {kTank, 52, 0, 86, 1}, {kTank, 52, 58, 87, 1},
		{kLaunch, 8, 6, 88, 1}, {kLaunch, 8, 37, 89, 1}, {kLaunch, 13, 33, 95, 1},
		{kLaunch, 14, 11, 96, 1}, {kLaunch, 14, 31, 101, 1}, {kLaunch, 14, 35, 102, 1},
		{kLaunch, 16, 27, 92, 1}, {kLaunch, 21, 16, 93, 1}, {kLaunch, 21, 45, 98, 1}
	};
	playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

void RunawayEngine::drawChapterFive() {
	const uint tick = _roomTime / 100;
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	switch (_room->id) {
	case kSeaLock: drawSeaLock(); break;
	case kWheelhouse: drawWheelhouse(); break;
	case kWorkshop: drawWorkshop(); break;
	case kDeck: drawDeck(); break;
	case kHallway: drawHallway(); break;
	case kStairwell: drawStairwell(); break;
	case kTank: drawTank(); break;
	case kFlashback: {
		uint joshua = 0, rutger = tick % 37, brian = 0;
		if (anim == 6 && frame <= 64) {
			joshua = frame;
		} else if (anim == 8 && frame >= 73) {
			rutger = frame;
		} else if (anim == 4 && frame <= 25) {
			// Rutger sits up while Brian runs in from the left.
			rutger = frame < 20 ? 85 + frame : 37 + frame - 20;
			brian = frame;
		} else if (anim && anim != 12) {
			rutger = anim == 8 ? frame : 50;
			if (rutger == 50 && _npcSpeaking && _speechColor == 35)
				rutger += mouth;
			brian = anim == 4 ? frame : 26;
			if (brian == 26 && !_npcSpeaking)
				brian += mouth;
			if (anim == 6)
				joshua = frame;
			else if (anim == 4 && frame >= 37 && frame <= 49)
				joshua = 85 + (_npcSpeaking && _speechColor == 29 ? mouth : 0);
			else if (anim != 8)
				joshua = 102;
		}
		drawGraphic(6, joshua);
		drawGraphic(8, rutger);
		drawGraphic(4, brian);
		drawGraphic(10, _overlayFrame);
		drawGraphic(14);
		if (anim == 12)
			drawGraphic(12, frame);
		drawGraphic(15);
		drawGraphic(16);
		break;
	}
	case kLaunch:
		drawGraphic(_backgroundChunk == 9 ? 12 : 6, tick);
		if (_backgroundChunk == 15) {
			drawGraphic(17, anim == 16 ? frame : _npcSpeaking ? mouth : 0);
			drawGraphic(16, anim == 16 ? frame : _npcSpeaking ? 0 : mouth);
		} else if (_backgroundChunk == 19) {
			drawGraphic(18, anim == 18 ? frame : 0);
		} else {
			const bool launched = _backgroundChunk == 9;
			const uint saturn = launched ? 13 : 7;
			uint pose = anim == saturn ? frame : anim == 14 ? 38 : 13;
			if (pose == 13 && _npcSpeaking && _speechColor == 48)
				pose += mouth;
			drawGraphic(saturn, pose);
			if (launched)
				drawGraphic(14, anim == 14 ? frame : 0);
			if (anim == 8)
				drawGraphic(8, frame == 9 && !_npcSpeaking ? 9 + mouth : frame);
			else if (anim != 13 && anim != 14)
				drawBrian();
		}
		drawGraphic(_backgroundChunk == 9 ? 10 : 4, 0, -_camera.x);
		drawGraphic(_backgroundChunk == 9 ? 11 : 5, 0, 536 - _camera.x);
		break;
	default: break;
	}
}

uint RunawayEngine::backgroundChunk() const {
	if (_room->id == kTreasure && flag(kLootedHold))
		return 12;
	if (_room->id != kTank)
		return 0;
	if (flag(kNeedMagnets))
		return flag(kHatchesOpen) ? 42 : 41;
	if (flag(kHatchesOpen))
		return 38;
	if (flag(kCleaning))
		return 40;
	return flag(kTankDrained) ? 39 : 0;
}

// The last prerequisite can come from any of four different rooms.
void RunawayEngine::checkDive(Item acquired) {
	if ((acquired == kHelmet || has(kHelmet)) && (acquired == kArticle || has(kArticle)) &&
			(acquired == kHose || has(kHose)) && (acquired == kNoItem || flag(kTankDrained))) {
		sayGlobal(302);
		goTo(4170);
	} else if (acquired == kArticle) {
		say(29, 16);
		goTo(4102);
	}
}

byte RunawayEngine::chapterFiveHotspot(byte id) const {
	switch (_room->id) {
	case kSeaLock:
		if (id == 15 && !flag(kCleaning)) return 5;
		if (id == 16) return flag(kGotArticle) ? 10 : 8;
		if (id == 17) return flag(kGotArticle) ? 3 : 9;
		if ((id == 8 || id == 9) && flag(kGotArticle)) return 0;
		break;
	case kWorkshop:
		if (!flag(kMetRutger) && id != 1 && id != 5) return 0;
		if (id == 8) return flag(kMagnetRequest) ? 2 : 7;
		if (id == 9 && !flag(kMagnetRequest)) return flag(kTookPad) ? 0 : 4;
		if (id == 4 && (flag(kTookPad) || flag(kMagnetRequest))) return 0;
		if (id == 10 && flag(kMagnetRequest) != 2) return 0;
		if (id == 6 || id == 9 || id == 10) return flag(kMagnetRequest) && !flag(kTookMagnets) ? 6 : 0;
		if (id == 7 && flag(kCleaning)) return 0;
		break;
	case kDeck:
		if (id == 3 && flag(kTookBroom)) return 0;
		if (id == 10) return flag(kTookBroom) ? 6 : 3;
		if (id == 9 && flag(kTookHelmet)) return 0;
		if (id == 11) return flag(kTookHelmet) ? 2 : 9;
		break;
	case kStairwell:
		if (id == 10 && flag(kCamilleAway)) return 0;
		if (id == 11) return flag(kCamilleAway) ? 5 : 10;
		break;
	case kTank:
		if (id == 13 && !flag(kBlockedDoor)) return 1;
		if (id == 15) return flag(kNeedMagnets) ? 0 : 11;
		if (id == 11 && flag(kNeedMagnets)) return 4;
		if (id == 5 && !flag(kSawToolbox)) return 0;
		break;
	default: break;
	}
	return hotspot(id) ? id : 0;
}

const char *RunawayEngine::chapterFiveCaption(byte id, bool use) const {
	if (!use)
		return nullptr;
	if (_room->id == kTank) {
		if (id == 10 && !flag(kUpperWalkway)) return "GO UP STAIRS";
		if (id == 5) return "SEARCH TOOL BOX";
	}
	if (_room->id == kWorkshop && id == 5 && flag(kSawStatue) && !flag(kTookTrident))
		return "TAKE TRIDENT";
	if (_room->id == kWorkshop && id == 3 && flag(kTookMarker))
		return "GET #";
	return nullptr;
}

uint RunawayEngine::chapterFiveFrame(byte id) const {
	switch (id) {
	case kTies: if (flag(kUsedTies)) return 18; break;
	case kTubes: if (flag(kJoinedTubes)) return 19; break;
	case kSand: if (flag(kJugContents) == 2 || has(kHourglass) || has(kWatchFork)) return 20; break;
	case kJugs: if (flag(kJugContents)) return 20 + flag(kJugContents); break;
	}
	return id - 1;
}

const char *RunawayEngine::chapterFiveItem(byte id) const {
	static const char *const names[] = {
		"TELEPATHIC HELMET", "GLASS CASE KEY", "BROOM", "PIECE OF BROOM", "BAG OF PLASTIC TIES",
		"DIVING TUBE", "DIVING TUBES", "MAKESHIFT HOSE", "BAG OF SAND", "WINE JUGS", "HOURGLASS",
		"TRIDENT", "WATCH-FORK", "SKETCH PAD", "SCIENTIFIC ARTICLE", "ELECTRO-MAGNETS", "SAW", "MARKER PEN",
		"OVER HALF-FULL BAG OF PLASTIC TIES", "TWO DIVING TUBES ATTACHED USING PLASTIC TIE",
		"HALF-FULL BAG OF SAND", "EMPTY WINE JUGS", "EMPTY JUG AND JUG WITH SAND"
	};
	return id && id <= kMarker ? names[chapterFiveFrame(id)] : "";
}

void RunawayEngine::inspectChapterFive(Item item) {
	static const uint16 rows[] = {0, 305, 306, 307, 308, 309, 310, 311, 312, 313, 314, 315, 322, 316, 317, 317, 319, 320, 321};
	uint variant = 0;
	switch (item) {
	case kCaseKey: variant = flag(kSawHose); break;
	case kTies: variant = flag(kUsedTies); break;
	case kTubes: variant = flag(kJoinedTubes); break;
	case kSand: variant = flag(kJugContents) == 2 ? 2 : randomVariant(2); break;
	case kJugs: variant = flag(kJugContents) ? 1 + flag(kJugContents) : randomVariant(2); break;
	case kArticle: variant = 2; break;
	case kHose: case kMarker: case kTrident: case kSaw: variant = randomVariant(2); break;
	default: break;
	}
	showItem(item);
	sayGlobal(rows[item], variant);
	hideItem(false);
}

void RunawayEngine::combineChapterFive(Item first, Item second) {
	const Item a = MIN(first, second), b = MAX(first, second);
	if (a == kTies && b == kTubes) {
		if (flag(kJoinedTubes)) {
			sayGlobal(330, 2);
			return;
		}
		sayGlobal(330);
		changeFlag(kJoinedTubes);
		showItem(kTubes);
		sayGlobal(330, 1);
		hideItem(false);
	} else if (a == kSand && b == kJugs) {
		if (flag(kJugContents) != 1) {
			sayGlobal(flag(kJugContents) ? 331 : 301, flag(kJugContents) ? 2 : 0);
			return;
		}
		sayGlobal(331);
		changeFlag(kJugContents, 2);
		showItem(kJugs);
		sayGlobal(331, 1);
		hideItem(false);
	} else if (a == kTies && b == kJugs) {
		sayGlobal(332, flag(kJugContents));
		if (flag(kJugContents) == 2) {
			queueTake(kJugs);
			showItem(kHourglass);
			sayGlobal(332, 3);
			hideItem(false);
		}
	} else if (a == kHourglass && b == kTrident) {
		sayGlobal(335);
		queueTake(kHourglass);
		queueTake(kTrident);
		showItem(kWatchFork);
		sayGlobal(335, 1);
		hideItem(false);
	} else if (a == kSketchPad && b == kMarker) {
		sayGlobal(336);
	} else if (first == kTies) {
		sayGlobal(second == kHourglass || second == kWatchFork ? 333 : 334);
	} else if (first == kSand) {
		sayGlobal(4);
	} else {
		refuseItem();
	}
}

void RunawayEngine::beginYachtDialogue() {
	switch (_room->id) {
	case kWheelhouse:
		enableQuestion(16, !flag(kAskedDean));
		enableQuestion(17, flag(kAskedDean));
		enableQuestion(18, flag(kSawCase) && !has(kCaseKey));
		enableQuestion(21, flag(kTookHelmet) || !flag(kAskedRutger) || randomVariant(2));
		enableQuestion(22, flag(kTriedPassword) && !flag(kPassword));
		enableQuestion(24, has(kCaseKey));
		enableQuestion(30, has(kCaseKey) && flag(kSawCommandPost));
		enableQuestion(43, !flag(kMetDean));
		enableQuestion(46, flag(kMetDean));
		enableQuestion(47, !flag(kMetDean));
		enableQuestion(48, flag(kMetDean));
		enableQuestion(56, flag(kDivePlan) && !flag(kTookHelmet));
		enableQuestion(57, flag(kTookHelmet));
		enableQuestion(62, flag(kAskedCrewSize));
		enableQuestion(77, flag(kNeedMagnets));
		enableQuestion(94, flag(kAskedDivas));
		break;
	case kDeck:
		enableQuestion(randomVariant(2) ? 17 : 18);
		enableQuestion(19, !flag(kAskedHelmet) && !flag(kTookHelmet));
		enableQuestion(20, flag(kAskedHelmet) && !flag(kTookHelmet));
		enableQuestion(41, !flag(kAskedBet));
		enableQuestion(42, flag(kAskedBet));
		if (flag(kDivePlan) && !flag(kTookHelmet)) {
			enableQuestion(flag(kRequestedHelmet) ? 44 : 43);
			enableQuestion((flag(kFirstReply) && !flag(kFirstMessage)) ||
				(flag(kSecondReply) && !flag(kSecondMessage)) ? 22 : 21);
			enableQuestion(83, false);
			enableQuestion(84);
		}
		enableQuestion(81, !flag(kCalledNames));
		enableQuestion(82, flag(kCalledNames));
		break;
	case kWorkshop:
		enableQuestion(10, !flag(kTookHelmet));
		enableQuestion(12, !flag(kDivePlan));
		enableQuestion(16, flag(kDivePlan));
		enableQuestion(31, flag(kAskedHelmet));
		if (flag(kDivePlan) && !flag(kTookHelmet))
			enableQuestion((flag(kFirstReply) && !flag(kFirstMessage)) ||
				(flag(kSecondReply) && !flag(kSecondMessage)) ? 17 : 18);
		break;
	case kStairwell:
		enableQuestion(18, flag(kDivePlan) && !flag(kAskedPaper));
		enableQuestion(22, flag(kAskedPaper) && !flag(kAskedLunch));
		enableQuestion(23, flag(kJugContents));
		break;
	case kSeaLock:
		enableQuestion(flag(kAskedGrassick) ? 25 : 17);
		enableQuestion(flag(kDeanGreeting) ? 22 : 20);
		enableQuestion(flag(kAskedArticle) ? 24 : 23, flag(kAskedPaper));
		enableQuestion(flag(kAskedLunch) ? 52 : 51);
		enableQuestion(27, flag(kDeanGreeting) == 2);
		break;
	default: break;
	}
}

void RunawayEngine::chooseYachtTopic(const Topic &topic) {
	_page = topic.next;
	uint answer = topic.answer;
	// Each successful trip between the two friends changes the next set of replies.
	if (_room->id == kDeck && topic.question == 21)
		_page = flag(kSecondMessage) ? 40 : flag(kFirstMessage) ? 30 : 20;
	if (_room->id == kDeck && topic.question == 22 && flag(kSecondReply))
		answer = 23;
	if (_room->id == kWorkshop && topic.question == 17 && flag(kSecondReply))
		_page = 30;
	if (_room->id == kWorkshop && topic.question == 18)
		answer = flag(kSecondMessage) ? 20 : flag(kFirstMessage) ? 19 : 18;
	if (_room->id == kWheelhouse && topic.question == 40 && flag(kMetDean))
		answer = 255;
	say(80, topic.question);
	if (answer != 255)
		reply(90, answer);
	switch (_room->id) {
	case kDeck: talkToRutger(topic); break;
	case kWorkshop: talkToSaturn(topic); break;
	case kWheelhouse: talkToSushi(topic); break;
	case kStairwell: talkToCamille(topic); break;
	case kSeaLock: talkToDean(topic); break;
	default: break;
	}
	if (_page != 255)
		converse(255);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
