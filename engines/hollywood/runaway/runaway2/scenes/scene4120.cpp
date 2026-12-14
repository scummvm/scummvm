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
	{"ELEVATOR", {253, 510}, {100, 500}, 301, 302, 0, 1, 1, 2, "GO UP IN THE ELEVATOR"},
	{"ROOM", {535, 445}, {535, 300}, 303, 304, 0, -1, 4, 4, nullptr},
	{"DOOR", {1438, 433}, {1410, 365}, 305, 306, 0, 1, 1, 2, "OPEN #"},
	{"NUMBERED PANEL", {1438, 433}, {1470, 420}, 307, 308, 0, 1, 1, 2, "USE #"},
	{"HALLWAY", {1022, 382}, {1150, 320}, 309, 310, 0, 3, 4, 4, "RETURN TO STATE ROOM"},
	{"DIVING SUIT", {360, 485}, {250, 440}, 311, 312, 0, 0, 1, 2, "MOVE #"},
	{"PAINTING", {940, 450}, {930, 405}, 313, 314, 0, 0, 1, 2, "GET PAINTING"}
};

const ItemAction kItems[] = {
	{kTrident, 3, 319, nullptr},
	{kJugs, 5, 328, nullptr},
	{kHelmet, 6, 321, nullptr},
	{kTube, 6, 322, nullptr},
	{kTubes, 6, 322, nullptr},
	{kHose, 6, 322, nullptr},
	{kSaw, 6, 325, nullptr},
	{kMarker, 7, 327, nullptr}
};

const Response kResponses[] = {
	{314, 14}, {321, 21}, {325, 25}, {327, 27}
};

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
			break;
		}
		vm.effect(32);
		vm.animate(13, 0, 51);
		vm.goTo(4091);
		break;
	case 303: vm.say(3, vm.flag(kMetSaturn)); break;
	case 304:
		if (!vm.flag(kMetSaturn))
			vm.say(4);
		vm.approach(535, 445, 0);
		vm.animate(7, 0, 20, true);
		vm.approach(528, 408, 0);
		vm.goTo(4101);
		break;
	case 305:
		vm.say(5);
		vm.effect(145);
		break;
	case 306: case 308:
		if (vm.flag(kPassword)) {
			if (!vm.flag(kOpenedHallDoor))
				vm.say(8, 2);
			vm.effect(50);
			vm.animate(22, 0, 65);
			vm.setFlag(kOpenedHallDoor);
			vm.goTo(4130);
		} else if (action == 306) {
			vm.say(6);
		} else {
			vm.say(8, vm.flag(kTriedPassword));
			vm.setFlag(kTriedPassword);
		}
		break;
	case 307: vm.say(7, vm.flag(kOpenedHallDoor)); break;
	case 309: vm.say(9, vm.flag(kUsedLift)); break;
	case 310: vm.say(10, vm.randomVariant(3)); break;
	case 311:
		if (!vm.flag(kSawSuit)) {
			vm.approach(360, 485, 0);
			vm.say(11);
			vm.setFlag(kSawSuit);
		}
		vm.say(11, vm.flag(kDivePlan) ? 2 : 1);
		break;
	case 312:
		if (vm.flag(kTriedSuit))
			vm.say(12);
		else
			vm.sayGlobal(7);
		vm.setFlag(kTriedSuit);
		break;
	case 313:
		if (!vm.flag(kSawPainting)) {
			vm.approach(940, 450, 0);
			vm.say(13);
			vm.approach(1075, 445, 0);
			vm.say(13, 1);
			vm.setFlag(kSawPainting);
		}
		vm.say(13, 2);
		break;
	case 319: vm.say(19, vm.flag(kPassword)); break;
	case 322: vm.sayGlobal(22); break;
	case 328:
		if (vm.flag(kJugContents)) {
			vm.sayGlobal(26);
			break;
		}
		vm.say(28);
		vm.approach(1022, 382, 7);
		vm.say(28, 1);
		vm.effect(36);
		vm.say(28, 2);
		vm.effect(37);
		vm.say(28, 3);
		vm.effect(38);
		vm.say(28, 4);
		vm.effect(39);
		vm.setPosition(1022, 382, 3);
		vm.returnToHallway(true);
		break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Hotspot kHallwayElevator = {"ELEVATOR", {253, 510}, {100, 500}, 301, 302, 0, 1, 4, 4, "GO UP IN THE ELEVATOR"};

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
		break;
	case 4122:
		_position = Common::Point(1335, 418);
		_facing = 5;
		animate(20, 0, 17);
		break;
	case 4123:
		_position = Common::Point(528, 408);
		_facing = 4;
		animate(7, 20, 0, true);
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
		say(0);
		say(0, 1);
		changeFlag(kJugContents);
	} else {
		movie(58);
	}
	animate(24, 0, 84);
	say(0, 2);
	animate(24, 85, 119);
	say(0, 3);
	animate(24, 120, 178);
	say(0, 4);
	animate(24, 179, 208, true);
	say(0, 5);
	animate(24, 209, 272);
	say(0, 6);
	say(0, wine ? 15 : 7);
	animate(24, 283, 286);
	setPosition(1210, 420, 4);
	say(0, wine ? 17 : 8);
}

void RunawayEngine::drawHallway() {
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	if (!flag(kTookTrident))
		drawGraphic(27);
	if (flag(kJugContents))
		drawGraphic(26);
	drawGraphic(7, anim == 7 ? frame : 0);
	drawGraphic(9, _roomTime / 100);
	if (anim == 22)
		drawGraphic(18, MIN(65U, frame * 2));
	else if (anim == 20)
		drawGraphic(18, 65 - MIN(65U, frame * 4));
	else
		drawGraphic(18);
	if (anim == 13 || anim == 15)
		drawGraphic(11, MIN(20U, anim == 13 ? frame : 20 - frame));
	if (anim == 7)
		drawBrian();
	else if (!_animation && anim == 24 && _speechIndex >= 0 && (_heldFrame == 84 || _heldFrame == 208 || _heldFrame == 272))
		drawGraphic(24, _heldFrame + _audio.mouth(_system->getMillis() - _speechStart));
	else
		drawActor();
	if (_position.x < 370)
		drawGraphic(6);
	drawGraphic(4, 0, 67 - _camera.x / 8);
	drawGraphic(5, 0, -_camera.x / 2);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
