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
	{"ELEVATOR", {253, 510}, {100, 500}, 301, 302, 0, 1, 1, 2, "GO TO CYLINDRICAL TUBE"},
	{"ROOM", {535, 445}, {535, 300}, 303, 304, 0, -1, 4, 4, nullptr},
	{"DOOR", {1438, 433}, {1410, 365}, 305, 306, 0, 1, 1, 2, "OPEN #"},
	{"NUMBERED PANEL", {1438, 433}, {1470, 420}, 307, 308, 0, 1, 1, 2, "USE #"},
	{"HALLWAY", {1022, 382}, {1150, 320}, 309, 310, 0, 3, 4, 4, "RETURN TO STATE ROOM"},
	{"DIVING SUIT", {360, 485}, {250, 440}, 311, 312, 0, 0, 1, 2, "MOVE #"},
	{"PAINTING", {940, 450}, {930, 405}, 313, 314, 0, 0, 1, 2, "GET PAINTING"}
};

const ItemAction kItems[] = {
	{kTrident, 3, 319, "FORCE THE DOOR USING THE TRIDENT"},
	{kJugs, 5, 328, "STORE WINE JUGS IN THE STATE ROOM"},
	{kHelmet, 6, 321, "PLACE TELEPATHIC HELMET ONTO DIVING SUIT"},
	{kTube, 6, 322, nullptr},
	{kTubes, 6, 322, nullptr},
	{kHose, 6, 322, nullptr},
	{kSaw, 6, 325, "DRAW AND QUARTER THE DIVING SUIT"},
	{kMarker, 7, 327, "SIGN PAINTING"}
};

const Response kResponses[] = {
	{321, 21}, {322, 22}, {325, 25}, {327, 27}
};

void listenAtDoor(RunawayEngine &vm) {
	if (!vm.flag(kHeardJoshua)) {
		vm.effect(145);
		vm.setFlag(kHeardJoshua);
	}
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301: case 302:
		if (!vm.flag(kUsedLift)) {
			if (action == 301)
				vm.approach(253, 510, 6);
			vm.say(1);
			vm.setFlag(kUsedLift);
		} else if (action == 301) {
			vm.say(1, 1);
			vm.say(1, 2 + vm.randomVariant(2));
			break;
		} else {
			vm.say(2, vm.randomVariant(2));
		}
		vm.animate(13, 0, 18);
		vm.moveDoor(11, true);
		vm.animate(13, 19, 25);
		vm.waitForDoor();
		vm.animate(13, 26, 51);
		vm.goTo(4091);
		break;
	case 303: vm.say(3, vm.flag(kMetSaturn)); break;
	case 304:
		if (!vm.flag(kMetSaturn))
			vm.say(4);
		vm.approach(535, 445, 0);
		vm.approach(528, 408, 0);
		vm.goTo(4101);
		break;
	case 305:
		vm.say(5);
		listenAtDoor(vm);
		break;
	case 306: case 308:
		if (vm.flag(kPassword)) {
			if (!vm.flag(kOpenedHallDoor))
				vm.say(8, 2);
			vm.animate(22, 0, 33);
			vm.moveDoor(18, true);
			vm.animate(22, 34, 37);
			if (!vm.flag(kOpenedHallDoor))
				vm.say(8, 3);
			vm.animate(22, 38, 39, !vm.flag(kOpenedHallDoor));
			vm.waitForDoor();
			vm.animate(22, 40, 65);
			vm.setFlag(kOpenedHallDoor);
			vm.goTo(4130);
		} else if (action == 306) {
			vm.say(6);
			listenAtDoor(vm);
		} else {
			vm.say(8, vm.flag(kTriedPassword));
			listenAtDoor(vm);
			vm.setFlag(kTriedPassword);
		}
		break;
	case 307: vm.say(7, vm.flag(kOpenedHallDoor)); break;
	case 309: vm.say(9, vm.flag(kUsedLift)); break;
	case 310: vm.say(10, vm.randomVariant(3)); break;
	case 311:
		if (!vm.flag(kSawSuit)) {
			vm.approach(360, 485, 7);
			vm.moveHead(RunawayHeadMovement::kDown, 1);
			vm.say(11);
			vm.setFlag(kSawSuit);
			if (!vm.flag(kJugContents))
				break;
		}
		if (vm.flag(kJugContents)) {
			vm.say(11, vm.flag(kSawSuit) == 2 ? 1 + vm.randomVariant(2) : 2);
			vm.setFlag(kSawSuit, 2);
		} else {
			vm.say(11, 1);
		}
		break;
	case 312:
		if (!vm.flag(kSuitVerb)) {
			vm.sayGlobal(7);
		} else if (vm.flag(kSuitVerb) == 1) {
			vm.say(12);
			if (vm.randomVariant(2))
				vm.say(12, 1);
		} else {
			vm.sayGlobal(6, vm.randomVariant(2));
		}
		break;
	case 313:
		if (!vm.flag(kSawPainting)) {
			vm.approach(940, 450, 0);
			vm.say(13);
			vm.approach(1075, 445, 0);
			vm.say(13, 1);
			vm.approach(1075, 445, 4);
			vm.setFlag(kSawPainting);
			vm.say(13, 2);
		} else if (vm.restoredContentEnabled() && !vm.randomVariant(3)) {
			vm.say(13, 3);
		} else {
			vm.say(13, vm.randomVariant(2));
		}
		break;
	case 314:
		switch (vm.flag(kTriedPainting) ? vm.randomVariant(3) : 0) {
		case 0: vm.say(14); break;
		case 1: vm.sayGlobal(3); break;
		case 2: vm.sayGlobal(32, vm.randomVariant(2)); break;
		}
		vm.setFlag(kTriedPainting);
		break;
	case 319: vm.say(19, vm.flag(kPassword)); break;
	case 328:
		if (vm.flag(kJugContents)) {
			vm.sayGlobal(26);
			break;
		}
		vm.say(28);
		vm.approach(1022, 382, 7);
		vm.say(28, 1);
		// Brian continues down the corridor, out of sight, while he talks.
		vm.delay(300, true);
		for (int y = 400; y <= 900; y += 100) {
			vm.footstep(10, 1148, y, true);
			vm.delay(400, true);
		}
		vm.effect(36, true);
		vm.say(28, 2);
		vm.effect(37, true);
		vm.effect(38, true);
		vm.say(28, 3);
		vm.delay(800);
		vm.say(28, 4);
		vm.effect(39);
		vm.fadeRoom(220, false);
		vm.setPosition(1022, 382, 3);
		vm.returnToHallway(true);
		break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Hotspot kHallwayElevator = {"ELEVATOR", {253, 510}, {100, 500}, 301, 302, 0, 1, 4, 4, "GO UP IN THE ELEVATOR"};

const Hotspot kOpenHallDoor = {"DOOR", {1438, 433}, {1410, 365}, 305, 306, 0, 1, 4, 4, "GO THROUGH DOOR"};

const Room kScene4120 = {
	kHallway, 1560, 600, 34, {0, 0, 536, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0, performAction
};

void RunawayEngine::enterHallway(uint entry) {
	switch (entry) {
	case 4121:
		_position = Common::Point(253, 510);
		_facing = 3;
		animate(15, 0, 16);
		moveDoor(11, false);
		break;
	case 4122:
		_position = Common::Point(1335, 418);
		_facing = 5;
		if (flag(kSawHose) && !flag(kSawJoshuaAtLift)) {
			setFlag(kSawJoshuaAtLift);
			setPosition(512, 418, 5);
			animate(28, 0, 65, true);
			fadeRoom(250, true);
			reply(60, 0, 29);
			moveDoor(11, false);
			animate(28, 76, 87);
			setPosition(1335, 418, 5);
		}
		animate(20, 0, 17);
		moveDoor(18, false);
		break;
	case 4123:
		_position = Common::Point(528, 408);
		_facing = 4;
		if (flag(kAskedPad) == 2 && !flag(kSawJoshuaAtDoor)) {
			setFlag(kSawJoshuaAtDoor);
			setPosition(1048, 408, 4);
			animate(30, 0, 43, true);
			fadeRoom(250, true);
			reply(60, 1, 29);
			delay(3500, true);
			moveDoor(18, false);
			waitForDoor();
			setPosition(528, 408, 4);
		}
		_npcFrame = 20;
		approach(530, 540, 4);
		break;
	default:
		_position = Common::Point(1022, 382);
		_facing = 3;
		returnToHallway(false);
		break;
	}
}

void RunawayEngine::returnToHallway(bool wine) {
	if (wine) {
		delay(2000);
		say(0);
		fadeRoom(1000, true);
		say(0, 1);
	} else {
		movie(58);
	}
	animate(24, 0, 84);
	animate(24, 85, 91, true);
	say(0, 2);
	animate(24, 92, 120);
	say(0, 3);
	animate(24, 121, 178);
	animate(24, 179, 208, true);
	say(0, 4);
	animate(24, 209, 212, true);
	say(0, 5);
	animate(24, 213, 272);
	say(0, 6);
	say(0, wine ? 15 : 7);
	if (wine) {
		changeFlag(kJugContents);
		showItem(kJugs);
		say(0, 16);
		hideItem();
	} else {
		animate(24, 283, 286);
	}
	setPosition(1210, 420, 4);
	say(0, wine ? 17 : 8);
	if (wine) {
		delay(1000);
		moveHead(RunawayHeadMovement::kLeft, 4, true);
		reply(60, 2, 29);
		reach(2, 0);
	}
}

void RunawayEngine::advanceHallway() {
	// The workshop door responds to Brian's proximity on either side.
	const int dx = _position.x - 535, dy = _position.y - 400;
	const int distance = dx * dx + dy * dy;
	if (_animation == 28 || _heldAnimation == 28) {
		if (_animation == 28 && _animationFrame >= 76)
			_camera.x = MIN<int>(536, _camera.x + 60);
		return;
	}
	if (_animation == 30 || _heldAnimation == 30) {
		if (_doorDirection < 0 && _overlay == 18)
			_camera.x = MAX<int>(16, _camera.x - 50);
		return;
	}
	if (!_npcFrame || _npcFrame == 20) {
		if (!_npcFrame ? distance >= 15000 : distance <= 18000)
			return;
		_audio.playAt(30, 541, 100, 442, 102);
		_npcDirection = _npcFrame ? -1 : 1;
	}
	_npcFrame += _npcDirection;
}

void RunawayEngine::drawHallway() {
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const byte zone = walkZone(_position);
	if (!flag(kTookTrident))
		drawGraphic(27);
	if (flag(kJugContents))
		drawGraphic(26);
	if (zone != 6)
		drawGraphic(7, _npcFrame);
	uint panel = 0;
	if (anim == 22 && frame < 34)
		panel = (frame >= 8) + (frame >= 14) + (frame >= 20) + (frame >= 26);
	drawGraphic(9, panel);
	drawGraphic(18, anim == 20 || (anim == 30 && _overlay != 18) ? 129 : doorFrame(18));
	const uint lift = anim == 15 || (anim == 28 && frame <= 65) ? 20 : doorFrame(11);
	const bool behindDoor = (anim == 13 && frame < 26) || (anim == 28 && frame >= 80);
	if (!behindDoor)
		drawGraphic(11, lift);
	if (!_animation && _speechIndex >= 0 && ((anim == 24 && frame == 272) || (anim == 28 && frame == 65))) {
		drawGraphic(anim, frame + _audio.mouth(_system->getMillis() - _speechStart));
	} else if (!_animation && _speechIndex >= 0 && anim == 24 && (frame == 91 || frame == 212)) {
		const int range = frame == 91 ? 6 : 3;
		const int step = (_system->getMillis() - _speechStart) / 60 % (range * 2);
		drawGraphic(24, frame - range + ABS(range - step));
	} else {
		drawActor();
	}
	if (behindDoor)
		drawGraphic(11, lift);
	if (zone == 6)
		drawGraphic(7, _npcFrame);
	if (zone == 5)
		drawGraphic(6);
	if (anim == 13 && frame >= 26)
		drawGraphic(17);
	drawGraphic(4, 0, 67 - _camera.x / 8);
	drawGraphic(5, 0, -_camera.x / 2);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
