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
	{"DOOR", {275, 440}, {207, 397}, 301, 302, 1, 0, 1, 2, "OPEN #"},
	{"DOOR", {718, 332}, {718, 304}, 303, 304, 1, 0, 1, 2, "OPEN #"},
	{"PANEL", {275, 440}, {265, 415}, 305, 306, 0, 1, 1, 2, "ENTER PASSWORD"},
	{"PANEL", {718, 332}, {761, 289}, 307, 308, 0, 1, 1, 2, "ENTER PASSWORD"},
	{"STAIRS", {776, 405}, {811, 557}, 309, 310, 0, 1, 4, 4, "GO TO THE SEA-LOCK ROOM"},
	{"HOSE", {}, {367, 369}, 311, 312, 0, 0, 1, 2, "OPEN GLASS CASE"},
	{"HAMMER", {}, {447, 369}, 313, 314, 0, 0, 1, 2, "GET #"},
	{"AXE", {}, {500, 369}, 315, 316, 0, 0, 1, 2, "OPEN GLASS CASE"},
	{"FIRE HYDRANT", {}, {355, 369}, 317, 318, 0, 0, 1, 2, "OPEN #"},
	{"CAMILLE", {687, 408}, {900, 460}, 319, 320, 0, 1, 3, 3, nullptr}
};

const ItemAction kItems[] = {
	{kCaseKey, 6, 321, nullptr},
	{kTrident, 6, 325, nullptr},
	{kSaw, 6, 325, nullptr},
	{kCaseKey, 8, 321, nullptr},
	{kTrident, 8, 325, nullptr},
	{kSaw, 8, 325, nullptr},
	{kTube, 9, 322, nullptr},
	{kTubes, 9, 323, nullptr},
	{kHose, 9, 324, nullptr},
	{kJugs, 9, 326, nullptr},
	{kJugs, 10, 327, nullptr}
};

const Response kResponses[] = {
	{301, 1}, {309, 9}, {326, 26}
};

const Topic kTopics[] = {
	{0, 0, 10, 15, 15, true, true},
	{0, 1, 11, 16, 16, true, true},
	{0, 2, 0, 18, 18, false, true},
	{0, 3, 0, 22, 19, false, true},
	{0, 4, 0, 23, 23, false, true},
	{0, 5, 255, 27, 255, true, false},
	{10, 0, 10, 30, 255, true, true},
	{10, 1, 10, 32, 32, true, true},
	{10, 2, 20, 33, 33, true, true},
	{10, 3, 0, 34, 255, true, false},
	{11, 0, 11, 40, 40, true, true},
	{11, 1, 11, 42, 42, true, true},
	{11, 2, 11, 43, 43, true, true},
	{11, 3, 11, 45, 45, true, true},
	{11, 4, 0, 49, 49, true, false},
	{20, 0, 20, 55, 55, true, true},
	{20, 1, 30, 57, 57, true, false},
	{30, 0, 30, 60, 60, true, true},
	{30, 1, 30, 61, 61, true, true},
	{30, 2, 30, 62, 62, true, true},
	{30, 3, 10, 64, 255, true, false}
};

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 302: case 304: case 306: case 308: {
		const bool tank = action == 304 || action == 308;
		const Flag door = tank ? kTankDoor : kHallDoor;
		if (action < 306)
			vm.approach(tank ? 718 : 275, tank ? 332 : 440, tank ? 0 : 7);
		if (action < 306 && !vm.flag(door)) {
			vm.sayGlobal(303, 2);
			vm.animate(tank ? 23 : 21, 0, tank ? 26 : 25);
			vm.setFlag(door);
			break;
		}
		if (tank && !vm.flag(kEnteredTank))
			vm.say(4);
		vm.setFlag(door);
		vm.effect(50);
		vm.animate(tank ? 29 : 27, 0, tank ? 80 : 63);
		vm.goTo(tank ? 4140 : 4122);
		break;
	}
	case 303: vm.say(3, vm.flag(kEnteredTank)); break;
	case 305: case 307: vm.say(5, vm.randomVariant(3)); break;
	case 310:
		if (!vm.flag(kCamilleAway)) {
			vm.say(10);
			vm.reply(10, 1 + vm.randomVariant(2));
			vm.say(10, 3);
			break;
		}
		vm.animate(25, 0, 30);
		vm.goTo(4080);
		break;
	case 311:
		vm.say(11, vm.has(kCaseKey) ? 2 : 0);
		if (vm.flag(kDivePlan) && !vm.has(kHose)) {
			vm.say(11, vm.has(kCaseKey) ? 3 : 1);
			vm.setFlag(kSawHose);
		}
		break;
	case 312: case 316:
		vm.say(12, vm.has(kCaseKey) ? 2 : vm.flag(kSawCase));
		vm.setFlag(kSawCase);
		break;
	case 313: vm.say(13, !vm.has(kCaseKey)); break;
	case 314:
		vm.say(14);
		vm.say(14, 1);
		vm.setFlag(kSawCase);
		break;
	case 315: vm.say(15, vm.has(kCaseKey)); break;
	case 317: vm.say(17, vm.flag(kCleaning) ? 2 : vm.flag(kDivePlan) != 0); break;
	case 318: case 319: vm.say(action - 300, vm.randomVariant(2)); break;
	case 320:
		vm.say(80, 10);
		vm.reply(90, 10);
		vm.animate(17, 0, 39);
		vm.converse();
		break;
	case 321: vm.say(21); vm.say(21, 1); break;
	case 322: case 323: vm.say(22, action == 323); break;
	case 324: vm.say(24, vm.randomVariant(2)); break;
	case 325: vm.say(25, vm.has(kCaseKey)); break;
	case 327: vm.sayGlobal(304, vm.flag(kJugContents) != 0); break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene4130 = {
	kStairwell, 1024, 600, 40, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics), performAction
};

void RunawayEngine::enterStairwell(uint entry) {
	setFlag(kCamilleAway, entry == 4132 || flag(kGotArticle));
	if (entry == 4132) {
		_position = Common::Point(776, 405);
		_facing = 0;
		animate(31, 0, 31);
		return;
	}
	_position = entry == 4130 ? Common::Point(275, 440) : Common::Point(718, 332);
	_facing = entry == 4130 ? 3 : 4;
	animate(entry == 4130 ? 33 : 35, 0, 8);
	if (!flag(kMetCamilleOnYacht)) {
		approach(687, 408, 2);
		say(80);
		reply(90);
		say(80, 1);
		reply(90, 1);
		say(80, 2);
		say(80, 3);
		reply(90, 3);
		reply(90, 4);
		say(80, 5);
		reply(90, 5);
		reply(90, 6);
		reply(70);
		setFlag(kMetCamilleOnYacht);
		changeFlag(kCamilleAway);
		animate(25, 0, 30);
		goTo(4080);
	} else if (flag(kOfferedWine) && !flag(kTookWine)) {
		say(80, 10);
		reply(90, 10);
		approach(687, 408, 2);
		say(0);
		reply(0, 1);
		say(0, 2);
		reply(0, 3);
		say(0, 4);
		reach(4, 3);
		changeFlag(kTookWine);
		receive(kJugs, 0, 5);
		reply(0, 6);
		reply(0, 7);
		say(0, 8);
		reply(70, 1);
		changeFlag(kCamilleAway);
	}
}

void RunawayEngine::talkToCamille(const Topic &topic) {
	switch (topic.question) {
	case 18:
		say(80, 19);
		reply(90, 19);
		reply(90, 20);
		say(80, 21);
		setFlag(kAskedPaper);
		break;
	case 22: reply(90, 20); break;
	case 23: say(80, 24); reply(90, 24); break;
	case 27:
		reply(70, randomVariant(3));
		animate(19, 0, 9);
		changeFlag(kCamilleAway);
		setPosition(776, 405, 4);
		break;
	case 30: say(80, 31); break;
	case 33: setFlag(kOfferedWine); break;
	case 40: reply(90, 41); break;
	case 43: say(80, 44); reply(90, 44); break;
	case 45: say(80, 46); reply(90, 47); break;
	}
}

void RunawayEngine::drawStairwell() {
	const uint anim = _animation ? _animation : _heldAnimation;
	drawGraphic(5, anim == 27 ? _animationFrame : 0);
	drawGraphic(7, anim == 29 ? _animationFrame : 0);
	drawGraphic(9);
	drawGraphic(11, _roomTime / 100);
	if (flag(kOfferedWine) && !flag(kTookWine))
		drawGraphic(38);
	const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	if (!flag(kCamilleAway))
		drawGraphic(15, _npcSpeaking ? 55 + mouth : 49);
	if (!_animation && (anim == 17 || _dialogue))
		drawGraphic(17, 40 + (_npcSpeaking ? 0 : mouth));
	else
		drawActor();
	if (has(kCaseKey))
		drawGraphic(37);
	drawGraphic(4);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
