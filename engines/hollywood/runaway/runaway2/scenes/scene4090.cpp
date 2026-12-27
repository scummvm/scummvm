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

#include "common/system.h"

namespace Hollywood {
namespace Runaway2 {

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"ELEVATOR", {462, 356}, {380, 320}, 301, 302, 0, 1, 4, 4, "GO DOWN IN THE ELEVATOR"},
	{"DECK", {470, 506}, {470, 700}, 303, 304, 0, 0, 4, 4, "GO OUT ONTO THE DECK"},
	{"SUSHI", {752, 523}, {1015, 450}, 305, 306, 0, 1, 3, 3, nullptr},
	{"PLASMA TV", {}, {820, 225}, 307, 308, 0, 0, 1, 2, "TURN OFF SCREEN"},
	{"COMPUTER EQUIPMENT", {}, {650, 295}, 309, 310, 0, 0, 1, 2, "USE COMPUTER EQUIPMENT"},
	{"ANTENNA", {}, {650, 295}, 311, 312, 0, 0, 1, 2, nullptr},
	{"COMMAND POST", {}, {640, 125}, 313, 314, 0, 0, 1, 2, "TAKE CONTROL OF THE YACHT"}
};

const ItemAction kItems[] = {
	{kCaseKey, 3, 320, "RETURN KEY TO SUSHI"},
	{kJugs, 3, 332, "GIVE # TO SUSHI"},
	{kSketchPad, 3, 333, "GIVE # TO SUSHI"},
	{kMarker, 3, 333, "GIVE # TO SUSHI"},
	{0, 3, 321, "GIVE # TO SUSHI"},
	{kHelmet, 5, 325, "CONNECT TELEPATHIC HELMET TO COMPUTER EQUIPMENT"},
	{kMagnets, 5, 325, "CONNECT ELECTRO-MAGNETS TO COMPUTER EQUIPMENT"},
	{kHelmet, 6, 325, "CONNECT TELEPATHIC HELMET TO ANTENNA"},
	{kMagnets, 6, 325, "CONNECT ELECTRO-MAGNETS TO ANTENNA"}
};

const Response kResponses[] = {
	{320, 20}, {325, 25}, {333, 33}
};

const Topic kTopics[] = {
	{0, 0, 10, 15, 15, true, true},
	{0, 1, 11, 16, 16, true, true},
	{0, 2, 11, 17, 17, false, true},
	{0, 3, 0, 18, 18, false, true},
	{0, 4, 12, 21, 21, true, true},
	{0, 5, 0, 22, 22, false, true},
	{0, 6, 0, 24, 24, false, true},
	{0, 7, 13, 30, 30, false, true},
	{0, 8, 255, 31, 31, true, false},
	{10, 0, 255, 35, 6, true, true},
	{10, 2, 10, 36, 36, true, true},
	{10, 4, 10, 37, 37, true, true},
	{10, 5, 0, 38, 38, true, false},
	{11, 0, 11, 40, 41, true, true},
	{11, 1, 11, 43, 43, true, true},
	{11, 2, 11, 46, 46, false, true},
	{11, 3, 11, 47, 47, true, true},
	{11, 4, 11, 48, 48, false, true},
	{11, 5, 0, 49, 49, true, false},
	{12, 0, 12, 55, 55, true, true},
	{12, 1, 12, 56, 56, false, true},
	{12, 2, 12, 57, 57, false, true},
	{12, 3, 0, 58, 58, true, false},
	{13, 0, 13, 60, 60, true, true},
	{13, 1, 13, 61, 61, true, true},
	{13, 2, 13, 62, 62, false, true},
	{13, 3, 0, 63, 63, true, false},
	{70, 0, 255, 70, 255, true, true},
	{70, 1, 70, 73, 73, true, true},
	{70, 2, 80, 75, 75, true, true},
	{70, 3, 70, 76, 76, true, true},
	{70, 4, 70, 77, 255, false, true},
	{70, 5, 81, 90, 90, true, true},
	{70, 6, 255, 78, 255, true, false},
	{80, 0, 80, 80, 80, true, true},
	{80, 1, 80, 81, 81, true, true},
	{80, 2, 80, 82, 82, true, true},
	{80, 3, 70, 84, 255, true, false},
	{81, 0, 81, 91, 91, true, true},
	{81, 1, 81, 93, 93, true, true},
	{81, 2, 81, 94, 94, false, true},
	{81, 3, 70, 95, 255, true, false}
};

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301: case 305: case 309: case 311: case 312: case 314:
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 302:
		vm.animate(10, 0, 14);
		vm.animate(12, 0, 83);
		vm.goTo(4121);
		break;
	case 303: case 304:
		if (action == 303 && vm.flag(kMetRutger)) {
			vm.say(3, 1);
		} else {
			vm.approach(470, 506, 5);
			if (!vm.flag(kMetRutger))
				vm.say(3);
			vm.animate(16, 21, 0);
			vm.goTo(4111);
		}
		break;
	case 306:
		vm.say(80, 12);
		vm.reply(90, 12);
		vm.converse(vm.flag(kCleaning) ? 70 : 0);
		break;
	case 307: case 308: vm.say(action - 300, vm.flag(kCleaning)); break;
	case 310: vm.say(10, vm.yachtVerb()); break;
	case 313:
		vm.say(13, vm.randomVariant(2));
		vm.setFlag(kSawCommandPost);
		break;
	case 321: case 332:
		if (action == 332 && !vm.flag(kJugContents))
			vm.sayGlobal(300);
		else if (vm.randomVariant(2))
			vm.say(21);
		else
			vm.sayGlobal(24);
		break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene4090 = {
	kWheelhouse, 1540, 700, 33, {0, 0, 516, 100},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics), performAction
};

void RunawayEngine::enterWheelhouse(uint entry) {
	_position = Common::Point(752, 523);
	_facing = 1;
	if (entry >= 4093) {
		_npcFrame = 60;
		_npcTalking = true;
		fadeRoom(500, true);
	}
	switch (entry) {
	case 4091:
		_position = Common::Point(462, 356);
		_facing = 3;
		animate(14, 0, 76);
		setPosition(462, 356, 3);
		if (!flag(kMetSushi)) {
			say(80);
			approach(580, 404, 3);
			animate(24, 24, 42);
			animate(24, 43, 59, true);
			say(80, 1);
			animate(22, 60, 64);
			animate(22, 65, 94, true);
			reply(90, 1);
			animate(22, 95, 95);
			reply(90, 2);
			say(80, 2);
			reply(90, 3);
			say(80, 3);
			reply(90, 4);
			animate(22, 106, 119);
			say(80, 4);
			reply(90, 5);
			reply(90, 6);
			fadeRoom(500, false);
			goTo(4150);
		}
		break;
	case 4092:
		_position = Common::Point(470, 506);
		_facing = 0;
		animate(16, 0, 21);
		setPosition(470, 506, 0);
		if (flag(kReturnedFromTank) && !flag(kDeckDoor)) {
			approach(470, 506, 1);
			say(0, 25);
			reply(0, 26);
			say(0, 27);
			reply(0, 28);
			say(0, 29);
			setFlag(kDeckDoor);
		}
		break;
	case 4093:
		if (!flag(kMetSushi)) {
			reply(90, 7);
			say(80, 7);
			reply(90, 8);
			fadeRoom(500, false);
			movie(21);
			fadeRoom(500, true);
			for (uint i = 9; i <= 11; ++i) {
				reply(90, i);
				say(80, i);
			}
			setFlag(kMetSushi);
		}
		converse();
		break;
	case 4094: case 4095:
		for (uint i = 0; i <= (entry == 4094 ? 8U : 4U); ++i) {
			if (i & 1)
				say(entry == 4094 ? 50 : 51, i);
			else
				reply(entry == 4094 ? 50 : 51, i);
		}
		fadeRoom(500, false);
		goTo(entry == 4094 ? 4081 : 4082);
		break;
	case 4096:
		if (flag(kCleaning)) {
			say(0, 20);
			reply(0, 21);
		} else {
			say(0, 10);
			reply(0, 11);
			say(0, 12);
			reply(0, 13);
			say(0, 14);
			setFlag(kCleaning);
		}
		break;
	case 4097:
		reply(0, 35);
		reply(0, 36);
		say(0, 37);
		reply(0, 38);
		say(0, 39);
		approach(467, 350, 2);
		reply(0, 40);
		say(0, 41);
		fadeRoom(500, false);
		goTo(4084);
		break;
	case 4098: case 4099:
		if (flag(kNeedMagnets)) {
			reply(0, 60);
			say(0, 61);
			if (_restoredContent) {
				reply(0, 62);
				say(0, 63);
			}
		} else {
			say(0, 45);
			reply(0, 46);
			say(0, 47);
			reply(0, 48);
			say(0, 49);
			setFlag(kNeedMagnets);
		}
		break;
	}
}

void RunawayEngine::talkToSushi(const Topic &topic) {
	switch (topic.question) {
	case 16: setFlag(kAskedDean); break;
	case 18:
		animate(18, 71, 102);
		animate(20, 0, 21);
		setPosition(752, 523, 1);
		receive(kCaseKey, 80, 19);
		say(80, 20);
		break;
	case 21: setFlag(kAskedRutger); break;
	case 22:
		say(80, 23);
		reply(90, 23);
		setFlag(kPassword);
		break;
	case 24:
		if (!flag(kAskedJoshua) || !randomVariant(4)) {
			reply(90, 27);
			say(80, 28);
			reply(90, 28);
			setFlag(kAskedJoshua);
		}
		break;
	case 30: setFlag(kAskedCrewSize); break;
	case 31:
		if (!flag(kSaidByeToSushi)) {
			reply(90, 32);
			setFlag(kSaidByeToSushi);
		}
		if (_entry == 4093) {
			approach(415, 492, 4);
			say(80, 32);
		}
		break;
	case 35:
		fadeRoom(1000, false);
		goTo(4150);
		break;
	case 36:
		fadeRoom(1000, false);
		movie(21);
		fadeRoom(500, true);
		break;
	case 40:
		if (flag(kMetDean)) {
			say(80, 41);
			reply(90, flag(kAskedSushiAboutShow) && randomVariant(4) ? 42 : 41);
		}
		setFlag(kAskedSushiAboutShow);
		break;
	case 43:
		reply(90, flag(kAskedFriends) && randomVariant(4) ? 45 : 44);
		setFlag(kAskedFriends);
		break;
	case 49:
		if (!flag(kMetDean))
			reply(90, 50);
		break;
	case 70:
		if (_restoredContent && flag(kNeedMagnets)) {
			reply(90, 71);
			say(80, 72);
		}
		reply(90, 70);
		fadeRoom(1000, false);
		goTo(flag(kNeedMagnets) ? 4084 : 4083);
		break;
	case 73:
		say(80, 74);
		reply(90, 74);
		break;
	case 82: say(80, 83); break;
	case 90: setFlag(kAskedDivas); break;
	case 91:
		reply(90, 92);
		say(80, 92);
		break;
	}
}

void RunawayEngine::advanceWheelhouse() {
	// The plasma screen switches from radar to the cleaning sequence.
	const uint base = flag(kCleaning) ? 72 : 0;
	if (_overlayFrame < base || _overlayFrame >= base + 71)
		_overlayFrame = base;
	else
		++_overlayFrame;
	switch (_overlayFrame) {
	case 1: case 35: case 73: case 108:
		_audio.playEffect(131);
		break;
	case 6: case 18: case 30: case 42: case 54: case 67:
	case 80: case 92: case 104: case 116: case 128: case 140:
		_audio.playEffect(130);
		break;
	case 141:
		_audio.playEffect(129);
		break;
	}

	if (_entry == 4091 && !flag(kMetSushi)) {
		_npcFrame = (_npcFrame + 1) % 24;
		return;
	}

	// Sushi works at the computer and turns to face Brian before replying.
	if (!_npcFrame) {
		_npcDirection = 1;
		const uint choice = randomVariant(100);
		if (_npcTalking)
			_npcFrame = 51;
		else if (choice < 20)
			_npcFrame = 1;
		else if (choice < 35)
			_npcFrame = 32;
		else if (choice < 45)
			_npcFrame = 128;
	} else if (_npcFrame == 60) {
		if (!_npcTalking) {
			_npcDirection = -1;
			--_npcFrame;
		}
	} else if (_npcDirection < 0) {
		if (_npcFrame == 57)
			_audio.playEffect(137);
		if (_npcFrame == 32 || _npcFrame == 51 || _npcFrame == 128)
			_npcFrame = 0;
		else
			--_npcFrame;
	} else if (_npcFrame == 31) {
		_npcFrame = 0;
	} else if (_npcFrame == 46) {
		_npcFrame = 35;
		_npcDirection = -1;
	} else if (_npcFrame == 142) {
		_npcDirection = -1;
	} else {
		if (_npcFrame == 38)
			_audio.playEffect(135);
		if (_npcFrame == 51)
			_audio.playEffect(136);
		++_npcFrame;
	}
}

void RunawayEngine::drawWheelhouse() {
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	drawGraphic(29, _overlayFrame);
	drawGraphic(31, _roomTime / 80);
	uint lift = 60;
	if (anim == 14)
		lift = frame < 36 ? MIN(26U, frame) : MIN(60U, frame);
	else if (anim == 12 && frame >= 31)
		lift += frame - 30;
	drawGraphic(8, lift);
	const bool speaking = _npcSpeaking && _speechIndex >= 0;
	const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	if (!flag(kMetSushi) && _entry == 4091) {
		if (anim == 22) {
			drawGraphic(22, frame + (!speaking && !_animation ? mouth : 0));
			drawGraphic(24, frame + (speaking && !_animation ? mouth : 0));
		} else {
			drawGraphic(24, anim == 24 ? frame : _npcFrame);
			if (anim == 24)
				drawBrian();
			else
				drawActor();
		}
	} else if (anim == 18) {
		drawGraphic(18, frame);
		drawBrian();
	} else {
		drawGraphic(18, anim == 20 ? MIN(123U, 103 + frame) : speaking ? 60 + mouth : _npcFrame);
		drawActor();
	}
	if (anim && walkZone(_position) == 4)
		drawGraphic(6);
	if (!flag(kMetSushi)) {
		drawGraphic(26);
		drawGraphic(27);
	}
	drawGraphic(4, 0, 120 - _camera.x / 2);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
