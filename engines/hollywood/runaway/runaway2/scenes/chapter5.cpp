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

#include "hollywood/runaway/runaway1/presentation.h"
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
		fadeRoom(500, false);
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
		fadeRoom(500, true);
		reply(50, 0, 48);
		say(50, 1);
		animate(16, 10, 29);
		animate(16, 30, 84, true);
		reply(50, 2, 48);
		fadeRoom(500, false, true);
		reply(50, 3, 48);
		background(19);
		fadeRoom(500, true);
		say(51);
		animate(18, 1, 8);
		animate(18, 9, 44, true);
		reply(51, 1, 48);
		animate(18, 45, 64, true);
		reply(51, 2, 48);
		fadeRoom(500, false, true);
		effect(99);
		delay(1000);
		effect(97);
		say(51, 3);
		setPosition(512, 400, 4);
		background(20);
		fadeRoom(500, true);
		delay(2000);
		say(57);
		delay(2000);
		reply(57, 1, 48);
		animate(21, 11, 47);
		animate(21, 15, 11);
		say(57, 2);
		fadeRoom(500, false);
		background(0);
		setPosition(1002, 471, 5);
		animate(7, 0, 0, true);
		fadeRoom(500, true);
		animate(7, 1, 13);
		reply(52, 0, 48);
		say(52, 1);
		approach(1002, 471, 1);
		animate(8, 0, 9);
		say(52, 2);
		animate(8, 8, 8);
		animate(8, 35, 41);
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
			case 1: _audio.playEffect(40); break;
			case 122: _audio.playEffect(44); break;
			case 230: _audio.playEffect(41); break;
			case 339:
				_audio.playEffect(43);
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
}

uint RunawayEngine::openDoorFrame() const {
	if (_room->id == kHallway)
		return _overlay == 11 ? 20 : 129;
	return 90;
}

// The keypad, wheel and door keep moving while Brian walks or talks.
// The last part of each bank contains separate frames for locking the door.
void RunawayEngine::updateYachtDoor(uint elapsed) {
	const bool hall = _room->id == kHallway;
	const bool lift = hall && _overlay == 11;
	const bool toHall = _room->id == kStairwell && _overlay == 5;
	const uint interval = lift ? 80 : 40;
	const uint ticks = (_roomAnimTick % interval + elapsed) / interval;
	const uint open = openDoorFrame();
	const uint wheel = hall ? 74 : 35;
	const uint lock = hall ? 130 : 91;
	const uint last = hall ? 163 : 125;
	const auto playDoor = [&](uint sound, byte volume) {
		if (hall)
			_audio.playAt(sound, 1453, 100, 435, volume);
		else if (_room->id == kStairwell)
			_audio.playAt(sound, toHall ? 275 : 718, 100, toHall ? 440 : 332, volume);
		else
			_audio.playAt(sound, 159, 100, 255, volume);
	};
	for (uint i = 0; i < ticks && _doorDirection; ++i) {
		if (_overlayFrame == (_doorDirection > 0 ? open : 0)) {
			_doorDirection = 0;
		} else if (lift) {
			if (_overlayFrame == 19 && _doorDirection < 0)
				_audio.playEffect(33);
			_overlayFrame += _doorDirection;
		} else if (_doorDirection > 0) {
			if (hall && !_overlayFrame)
				_audio.playEffect(30);
			if (!hall && _overlayFrame == 2)
				playDoor(toHall ? 50 : 51, 255);
			if (_overlayFrame == wheel)
				playDoor(54 + randomVariant(2), 102);
			if (hall && _overlayFrame == 40)
				_overlayFrame = wheel;
			else
				++_overlayFrame;
		} else if (_overlayFrame >= lock) {
			if (hall && _overlayFrame == lock)
				playDoor(50, 153);
			if (!hall && _overlayFrame == lock + 1)
				playDoor(toHall ? 50 : 51, 255);
			if (_overlayFrame == last) {
				_overlayFrame = hall ? 40 : 0;
				if (!hall)
					_doorDirection = 0;
			} else {
				++_overlayFrame;
			}
		} else if (_overlayFrame == wheel) {
			_overlayFrame = lock;
		} else {
			if (hall && _overlayFrame == 40)
				_audio.playEffect(30);
			if (_overlayFrame == (hall ? 128 : open))
				playDoor(54 + randomVariant(2), _room->id == kTank ? 128 : 102);
			if (_overlayFrame == wheel + (toHall ? 2 : 1))
				playDoor(52, hall ? 102 : 255);
			--_overlayFrame;
		}
	}
}

void RunawayEngine::chapterFiveCues(uint first, uint last) {
	// Brian uses the same ladder frames in both directions.
	if (_reverseAnimation && !(_room->id == kTank && _animation == 27))
		return;

	static const FootstepCue steps[] = {
		{kFlashback, 4, 9, 0, 0, {1, 7, 13, 20}},
		{kFlashback, 6, 9, 0, 100, {2, 6, 9, 12, 15, 19, 23, 26, 30, 33, 37, 40, 43, 47, 51, 54, 58, 62}},
		{kSeaLock, 21, 7, -1, 0, {201, 207, 213}},
		{kWheelhouse, 12, 10, 552, 100, {6, 12, 18, 24, 29}},
		{kWheelhouse, 14, 10, 552, 100, {66, 72, 76}},
		{kWheelhouse, 22, 10, 662, 100, {66, 70, 88, 93}},
		{kWheelhouse, 24, 10, 662, 100, {29, 43}},
		{kDeck, 7, 5, 900, 80, {5, 11, 18}},
		{kDeck, 9, 5, 900, 80, {7, 12, 18, 21}},
		{kHallway, 13, 10, 541, 100, {5, 10, 23}},
		{kHallway, 15, 10, 541, 100, {6, 12, 16}},
		{kHallway, 20, 10, 1453, 100, {5, 10, 15}},
		{kHallway, 22, 10, 1453, 100, {38, 55, 61}},
		{kHallway, 24, 10, -1, 0, {2, 15, 32, 142, 149, 186, 285}},
		{kHallway, 28, 10, -1, 0, {8, 15, 20, 26, 31, 36, 43}},
		{kHallway, 28, 2, -1, 0, {49, 56, 62}},
		{kHallway, 30, 10, 1400, 100, {1, 8}},
		{kHallway, 30, 2, 1400, 100, {14, 21, 28, 36}},
		{kStairwell, 15, 2, 877, 10, {89, 93}},
		{kStairwell, 17, 2, 777, 100, {7, 15, 19, 36, 54}},
		{kStairwell, 19, 2, 777, 100, {2, 7}},
		{kStairwell, 25, 2, 777, 100, {6, 12}},
		{kStairwell, 25, 12, 777, 100, {18, 24, 30}},
		{kStairwell, 27, 2, 275, 100, {51, 59}},
		{kStairwell, 29, 12, 718, 100, {5, 42, 48}},
		{kStairwell, 29, 2, 718, 100, {54, 65, 72}},
		{kStairwell, 31, 2, 777, 100, {3, 9, 15}},
		{kStairwell, 31, 12, 777, 100, {21, 27}},
		{kStairwell, 33, 2, 541, 100, {0, 6}},
		{kStairwell, 35, 2, 718, 100, {1, 6}},
		{kTank, 21, 2, 305, 100, {8, 14, 21, 27, 34, 39, 46, 52, 57, 61}},
		{kTank, 26, 2, 1422, 80, {5, 58, 61}},
		{kTank, 27, 2, 590, 80, {7, 12, 19, 26, 34, 42, 50, 57, 62}},
		{kTank, 28, 2, 1422, 80, {26, 68, 89, 93}},
		{kTank, 31, 2, 305, 100, {4, 11, 16, 22, 28, 34, 43, 48, 56, 62, 68, 74, 79, 85, 92}},
		{kTank, 32, 2, 305, 100, {1, 8, 15, 18}},
		{kTank, 33, 2, 305, 100, {7, 14, 20, 27, 33, 39, 46}},
		{kTank, 46, 2, 590, 80, {5, 12, 22, 31, 39, 49, 56, 61, 65, 80, 98, 102, 117}},
		{kTank, 46, 5, 400, 80, {123, 131, 139, 144}},
		{kTank, 47, 2, 1422, 80, {13, 19}},
		{kTank, 51, 2, 620, 80, {43, 50, 73, 74, 92, 102, 122, 170, 171}},
		{kTank, 51, 5, 620, 80, {102, 126, 134, 141, 146}}
	};
	playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{kSeaLock, 21, 178, 153, 1}, {kSeaLock, 21, 196, 154, 1},
		{kSeaLock, 25, 57, 152, 1},
		{kSeaLock, 43, 40, 105, 1}, {kSeaLock, 43, 42, 105, 1}, {kSeaLock, 43, 89, 107, 1},
		{kSeaLock, 43, 90, 106, 1}, {kSeaLock, 43, 153, 109, 1}, {kSeaLock, 43, 165, 108, 1},
		{kSeaLock, 45, 8, 157, 2}, {kSeaLock, 45, 18, 157, 2}, {kSeaLock, 45, 25, 157, 2},
		{kSeaLock, 45, 33, 157, 2}, {kSeaLock, 45, 42, 157, 2}, {kSeaLock, 45, 52, 157, 2},
		{kSeaLock, 45, 70, 157, 2}, {kSeaLock, 45, 78, 157, 2}, {kSeaLock, 45, 86, 157, 2},
		{kWheelhouse, 12, 33, 133, 1},
		{kWheelhouse, 12, 56, 134, 1}, {kWheelhouse, 12, 74, 132, 1},
		{kWheelhouse, 14, 2, 132, 1}, {kWheelhouse, 14, 6, 134, 1}, {kWheelhouse, 14, 10, 133, 1},
		{kWheelhouse, 24, 44, 139, 1},
		{kHallway, 13, 14, 32, 1},
		{kHallway, 13, 19, 33, 1}, {kHallway, 13, 33, 34, 1},
		{kHallway, 13, 41, 35, 1}, {kHallway, 13, 46, 34, 1},
		{kHallway, 22, 8, 25, 1},
		{kHallway, 22, 14, 26, 1}, {kHallway, 22, 20, 27, 1}, {kHallway, 22, 26, 28, 1},
		{kHallway, 22, 32, 29, 1},
		{kHallway, 24, 54, 140, 1}, {kHallway, 24, 68, 144, 1}, {kHallway, 24, 112, 141, 1},
		{kHallway, 24, 135, 142, 1},
		{kHallway, 24, 165, 143, 1},
		{kStairwell, 27, 7, 25, 1},
		{kStairwell, 27, 13, 26, 1}, {kStairwell, 27, 18, 27, 1}, {kStairwell, 27, 23, 28, 1},
		{kStairwell, 27, 31, 29, 1},
		{kStairwell, 29, 9, 25, 1}, {kStairwell, 29, 13, 26, 1},
		{kStairwell, 29, 18, 27, 1}, {kStairwell, 29, 23, 28, 1}, {kStairwell, 29, 27, 29, 1},
		{kTank, 23, 1, 61, 2}, {kTank, 24, 9, 25, 1},
		{kTank, 24, 13, 26, 1}, {kTank, 24, 18, 27, 1}, {kTank, 24, 23, 28, 1}, {kTank, 24, 27, 29, 1},
		{kTank, 26, 15, 83, 1}, {kTank, 26, 15, 86, 1}, {kTank, 26, 52, 87, 1},
		{kTank, 26, 74, 87, 1},
		{kTank, 28, 34, 83, 1}, {kTank, 28, 34, 86, 1},
		{kTank, 28, 73, 84, 1}, {kTank, 28, 83, 85, 1},
		{kTank, 29, 6, 88, 1}, {kTank, 29, 22, 89, 1}, {kTank, 29, 31, 88, 1}, {kTank, 29, 37, 89, 1},
		{kTank, 30, 7, 112, 1}, {kTank, 30, 17, 113, 1}, {kTank, 30, 26, 114, 1},
		{kTank, 47, 25, 94, 1},
		{kTank, 48, 50, 82, 1}, {kTank, 48, 72, 80, 1}, {kTank, 48, 89, 81, 1},
		{kTank, 48, 126, 81, 1}, {kTank, 48, 142, 80, 1}, {kTank, 48, 156, 82, 1}, {kTank, 49, 6, 91, 1},
		{kTank, 51, 29, 65, 1}, {kTank, 51, 35, 66, 1},
		{kTank, 51, 59, 65, 1}, {kTank, 51, 66, 66, 1},
		{kTank, 51, 83, 65, 1}, {kTank, 51, 95, 66, 1},
		{kTank, 51, 107, 67, 1}, {kTank, 51, 114, 67, 1},
		{kTank, 51, 151, 67, 1}, {kTank, 51, 155, 67, 1},
		{kTank, 52, 0, 83, 1}, {kTank, 52, 0, 86, 1}, {kTank, 52, 58, 87, 1},
		{kLaunch, 8, 6, 88, 1}, {kLaunch, 8, 37, 89, 1}, {kLaunch, 13, 34, 95, 1},
		{kLaunch, 14, 12, 96, 1}, {kLaunch, 14, 12, 100, 1},
		{kLaunch, 14, 32, 101, 1}, {kLaunch, 14, 36, 102, 1},
		{kLaunch, 16, 28, 92, 1}, {kLaunch, 21, 17, 93, 1}, {kLaunch, 21, 46, 98, 1}
	};
	playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

void RunawayEngine::drawChapterFive() {
	// Some lines are spoken in the dark between shots.
	if (!_roomFadeIn && !_roomFadeDuration) {
		_screen.fillRect(Common::Rect(0, kRunawayViewportTop, _screen.w, kRunawayViewportTop + kRunawayViewportHeight), 0);
		return;
	}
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
		uint joshua = 0, rutger = _roomTime / 80 % 37, brian = 0;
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
		if (_backgroundChunk == 20) {
			drawGraphic(21, _animation ? frame : _npcSpeaking ? 0 : mouth);
			break;
		}
		drawGraphic(_backgroundChunk == 9 ? 12 : 6, _roomTime / 40);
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
			else
				drawBrian();
		}
		drawGraphic(_backgroundChunk == 9 ? 10 : 4, 0, -_camera.x);
		drawGraphic(_backgroundChunk == 9 ? 11 : 5, 0, 536 - _camera.x);
		break;
	default: break;
	}
	if (_roomFadeDuration)
		dimRunawayViewport(_screen, _roomFadeIn ? _roomFadeDuration - _commandDelay : _commandDelay, _roomFadeDuration);
}

// The last prerequisite can come from any of four different rooms.
void RunawayEngine::checkDive(Item acquired) {
	if ((acquired == kHelmet || has(kHelmet)) && (acquired == kArticle || has(kArticle)) &&
			(acquired == kHose || has(kHose)) && (acquired == kNoItem || flag(kTankDrained))) {
		sayGlobal(302);
		fadeRoom(500, false);
		goTo(4170);
	} else if (acquired == kArticle) {
		say(29, 16);
		fadeRoom(500, false);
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

void RunawayEngine::tryYachtDoor(uint chunk, uint last) {
	// All three doors share Brian's running commentary.
	const byte attempt = flag(kForcedDoors);
	if (attempt < 3) {
		sayGlobal(303, attempt);
		animate(chunk, 0, last);
		sayGlobal(303, attempt == 2 ? 4 : 3);
		setFlag(kForcedDoors, attempt + 1);
	}
}

void RunawayEngine::updateYachtVerbs(uint elapsed) {
	// The original varies the action under the cursor on a one-second timer.
	if (_room->id == kHallway || _room->id == kWheelhouse) {
		if (_roomTime % 4000 >= elapsed)
			return;
		if (_room->id == kHallway)
			setFlag(kSuitVerb, randomVariant(3));
		else
			_yachtVerb = randomVariant(2);
	} else if (_roomTime % 1000 < elapsed) {
		if (_room->id == kDeck && !randomVariant(5))
			_yachtVerb = randomVariant(3);
		if (_room->id == kSeaLock && !randomVariant(5))
			setFlag(kTearSign, !flag(kTearSign));
		if (_room->id == kTank && !randomVariant(5)) {
			if (flag(kCleaning))
				setFlag(kDetectorVerb, !flag(kDetectorVerb));
			else if (flag(kTankDrained))
				setFlag(kDrainedTankVerb, !flag(kDrainedTankVerb));
			else
				setFlag(kTankVerb, (flag(kTankVerb) + 1) % 3);
		}
	}
}

const char *RunawayEngine::chapterFiveCaption(byte id, bool use) const {
	if (!use) {
		if (_room->id == kStairwell) {
			if (id == 3 || id == 4)
				return "LOOK AT NUMBER PAD";
			if (id == 6 || id == 8)
				return "LOOK AT GLASS CASE";
		}
		return nullptr;
	}
	if (_room->id == kSeaLock) {
		if (id == 10)
			return flag(kTearSign) ? "TEAR UP SIGN" : "GET SIGN";
		if (id == 14 && (has(kTube) || has(kTubes) || has(kHose)))
			return "GET ANOTHER DIVING TUBE";
	}
	if (_room->id == kWheelhouse && id == 5 && _yachtVerb)
		return "DISMANTLE COMPUTER EQUIPMENT";
	if (_room->id == kWorkshop) {
		if (id == 3 && flag(kTookMarker))
			return "TAKE ANOTHER MARKER PEN";
		if (id == 4 && flag(kAskedPad))
			return "ASK SATURN FOR THE SKETCH PAD";
		if (id == 5 && flag(kSawStatue) && !flag(kTookTrident))
			return "TAKE TRIDENT";
		if (id == 6 && flag(kMagnetRequest) == 1 && flag(kAskedMagnets))
			return "ASK SATURN FOR THE ELECTRO-MAGNET";
	}
	if (_room->id == kDeck && id == 8 && _yachtVerb == 1)
		return "TAKE A DRAG FROM THE BONG";
	if (_room->id == kHallway && id == 4 && flag(kPassword))
		return "ENTER PASSWORD";
	if (_room->id == kHallway && id == 6) {
		static const char *const verbs[] = {"MOVE DIVING SUIT", "PUT ON DIVING SUIT", "GET DIVING SUIT"};
		return verbs[flag(kSuitVerb)];
	}
	if (_room->id == kTank) {
		if (id == 2 && flag(kTestedDoor) && !flag(kBlockedDoor))
			return "OPEN DOOR TO CARGO HOLD 2";
		if (id == 4) {
			if (flag(kCleaning))
				return flag(kDetectorVerb) ? "TURN ON NEUTRANTONITE DETECTOR" : "DISMANTLE NEUTRANTONITE DETECTOR";
			if (flag(kTankDrained))
				return flag(kDrainedTankVerb) ? "TAKE A SWIM" : "LIFT TANK";
			static const char *const verbs[] = {"LIFT TANK", "TAKE A SWIM", "GET TANK"};
			return verbs[flag(kTankVerb)];
		}
		if (id == 5) return flag(kTookTool) ? "GET MORE TOOLS" : "SEARCH TOOL BOX";
		if (id == 6 && flag(kSawHatches)) return "OPEN HATCHES ON DECK";
		if (id == 7 && flag(kCalledIntercom)) return "SPEAK WITH SUSHI";
		if (id == 8 && flag(kOpenedTankDoor)) return "LEAVE THE CARGO HOLD";
		if (id == 10 && !flag(kUpperWalkway)) return "GO UP THE STAIRS";
	}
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
	case kCaseKey: variant = flag(kSawHose) && randomVariant(2); break;
	case kTies: variant = flag(kUsedTies) && randomVariant(2); break;
	case kTubes: variant = flag(kJoinedTubes); break;
	case kSand: variant = (flag(kJugContents) == 2 ? 1 : 0) + randomVariant(2); break;
	case kSketchPad: variant = flag(kGotArticle) && randomVariant(2); break;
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
	} else if (a == kTies && (b == kHourglass || b == kWatchFork)) {
		sayGlobal(333);
	} else if (first == kTies) {
		sayGlobal(334);
	} else if (first == kSand) {
		if (randomVariant(2))
			sayGlobal(4);
		else
			sayGlobal(32, randomVariant(2));
	} else if (first == kTrident) {
		if (second == kWatchFork)
			refuseItem();
		else
			sayGlobal(randomVariant(2) ? 2 : 25);
	} else if (first == kMarker && second == kSketchPad && !flag(kGotArticle)) {
		sayGlobal(336);
	} else if (first == kMarker || first == kSaw) {
		if (randomVariant(2))
			sayGlobal(first == kSaw ? 2 : 26);
		else
			sayGlobal(14, randomVariant(3));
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
		if (has(kCaseKey) && randomVariant(2)) {
			enableQuestion(24);
			setAnswer(24, 24 + randomVariant(3));
		}
		enableQuestion(30, has(kCaseKey) && flag(kSawCommandPost) && randomVariant(2));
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
		setFlag(kRutgerGoodbye, flag(kMetRutger) && randomVariant(10) < 6);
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
		if (flag(kAskedSaturnAboutJoshua) && randomVariant(4))
			setAnswer(12, 14);
		setAnswer(52, 52 + randomVariant(2));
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
		if (flag(kThankedCamille))
			setAnswer(23, 25);
		break;
	case kSeaLock: {
		// After Dean's sales pitch, only one of these topics is offered per conversation.
		const byte questions[] = {17, 25, 27};
		const uint count = flag(kDeanGreeting) == 2 ? 3 : 2;
		enableQuestion(flag(kAskedGrassick) ? questions[randomVariant(count)] : 17);
		enableQuestion(flag(kDeanGreeting) ? 22 : 20);
		enableQuestion(flag(kAskedArticle) ? 24 : 23, flag(kAskedPaper));
		enableQuestion(flag(kAskedLunch) ? 52 : 51);
		break;
	}
	default: break;
	}
}

void RunawayEngine::chooseYachtTopic(const Topic &topic, bool cancelled) {
	_page = topic.next;
	uint answer = topic.answer;
	// Each successful trip between the two friends changes the next set of replies.
	if (_room->id == kDeck && topic.question == 21)
		_page = flag(kSecondMessage) ? 40 : flag(kFirstMessage) ? 30 : 20;
	if (_room->id == kDeck && topic.question == 22 && flag(kSecondReply))
		answer = 23;
	if (_room->id == kDeck && topic.question == 24 && flag(kRutgerGoodbye))
		answer = 25;
	if (_room->id == kDeck && topic.question == 85 && flag(kRutgerFollowUp) && randomVariant(10) < 7)
		answer = 86;
	if (_room->id == kWorkshop && topic.question == 17 && flag(kSecondReply))
		_page = 30;
	if (_room->id == kWorkshop && topic.question == 18)
		answer = flag(kSecondMessage) ? 20 : flag(kFirstMessage) ? 19 : 18;
	if (_room->id == kWheelhouse && topic.question == 40 && flag(kMetDean))
		answer = 255;
	if (_room->id == kSeaLock && topic.question == 29 && !cancelled) {
		if (flag(kSaidByeToDean) && randomVariant(5))
			answer = 30 + randomVariant(2);
		setFlag(kSaidByeToDean);
	}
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
