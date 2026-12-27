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
	{kCaseKey, 6, 321, "OPEN GLASS CASE"},
	{kTrident, 6, 325, nullptr},
	{kSaw, 6, 325, nullptr},
	{kCaseKey, 8, 321, "OPEN GLASS CASE"},
	{kTrident, 8, 325, nullptr},
	{kSaw, 8, 325, nullptr},
	{kTube, 9, 322, nullptr},
	{kTubes, 9, 323, nullptr},
	{kHose, 9, 324, "CONNECT MAKESHIFT HOSE ONTO FIRE HYDRANT"},
	{kJugs, 9, 326, "FILL THE WINE JUGS WITH WATER"},
	{kJugs, 10, 327, "RETURN THE WINE JUGS TO CAMILLE"}
};

const Response kResponses[] = {
	{301, 1}, {309, 9}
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
			vm.tryYachtDoor(tank ? 23 : 21, tank ? 26 : 25);
			vm.setFlag(door);
			break;
		}
		if (tank && vm.flag(door) && !vm.flag(kEnteredTank))
			vm.say(4);
		vm.setFlag(door);
		if (tank) {
			vm.animate(29, 0, 30);
			vm.moveDoor(7, true);
			vm.animate(29, 31, 48);
			vm.waitForDoor();
			vm.animate(29, 49, 80);
		} else {
			vm.animate(27, 0, 34);
			vm.moveDoor(5, true);
			vm.animate(27, 35, 39);
			vm.waitForDoor();
			vm.animate(27, 40, 63);
		}
		vm.goTo(tank ? 4140 : 4122);
		break;
	}
	case 303: vm.say(3, vm.flag(kEnteredTank)); break;
	case 305: case 307: vm.say(5, vm.randomVariant(3)); break;
	case 310:
		if (vm.flag(kCamilleAway)) {
			vm.animate(25, 0, 30);
			vm.goTo(4080);
		} else if (vm.flag(kTriedPassing)) {
			vm.say(10, 4 + vm.randomVariant(2));
		} else {
			vm.say(10);
			vm.reply(10, 1 + vm.randomVariant(2));
			vm.say(10, 3);
			vm.setFlag(kTriedPassing);
		}
		break;
	case 311:
		if (vm.flag(kCleaning)) {
			vm.say(11, vm.randomVariant(2) ? 2 : 4);
		} else if (vm.has(kCaseKey)) {
			vm.say(11, 2);
			if (vm.flag(kDivePlan) && vm.has(kHose))
				vm.say(11, 3);
			vm.setFlag(kSawHose);
		} else {
			vm.say(11);
			if (vm.flag(kDivePlan))
				vm.say(11, 1);
		}
		break;
	case 312: case 316:
		if (!vm.has(kCaseKey)) {
			vm.say(12, vm.flag(kSawCase) ? vm.randomVariant(2) : 0);
			vm.setFlag(kSawCase);
		} else if (vm.randomVariant(2)) {
			vm.say(12, 2);
		} else {
			vm.sayGlobal(25);
		}
		break;
	case 313: case 314:
		vm.say(action - 300);
		if (vm.has(kCaseKey)) {
			if (vm.randomVariant(2))
				vm.say(13, 1);
		} else if (action == 314) {
			vm.say(14, 1);
			vm.setFlag(kSawCase);
		}
		break;
	case 315:
		vm.say(15, vm.has(kCaseKey));
		if (vm.has(kCaseKey)) {
			if (vm.flag(kSawHose))
				vm.say(15, 2);
			vm.setFlag(kSawHose);
		}
		break;
	case 317: vm.say(17, vm.flag(kCleaning) ? 2 : vm.flag(kDivePlan) != 0); break;
	case 318: case 319: vm.say(action - 300, vm.randomVariant(2)); break;
	case 320:
		vm.say(80, 10);
		vm.animate(17, 0, 4);
		vm.animate(17, 5, 21, true);
		vm.reply(90, 10);
		vm.converse();
		break;
	case 321: vm.say(21); vm.say(21, 1); break;
	case 322: case 323:
		if (vm.flag(kDivePlan)) {
			vm.say(22, vm.flag(kUsedTubes));
			vm.setFlag(kUsedTubes);
		} else {
			switch (vm.randomVariant(3)) {
			case 0: vm.sayGlobal(1, 2); break;
			case 1: vm.sayGlobal(2); break;
			case 2: vm.sayGlobal(32, vm.randomVariant(2)); break;
			}
		}
		break;
	case 324:
		vm.say(24, vm.flag(kUsedHydrant) && vm.randomVariant(4));
		vm.setFlag(kUsedHydrant);
		break;
	case 325:
		if (!vm.has(kCaseKey)) {
			vm.say(25);
		} else {
			switch (vm.randomVariant(3)) {
			case 0: vm.sayGlobal(25); break;
			case 1: vm.sayGlobal(14, vm.randomVariant(3)); break;
			case 2: vm.say(25, 1); break;
			}
		}
		break;
	case 326:
		if (vm.flag(kJugContents))
			vm.sayGlobal(14, vm.randomVariant(3));
		else
			vm.say(26);
		break;
	case 327: vm.sayGlobal(304, vm.flag(kJugContents) != 0); break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Hotspot kDoorToHall = {"DOOR", {275, 440}, {207, 397}, 301, 302, 1, 0, 4, 4, "GO TOWARDS THE BOW"};
const Hotspot kDoorToTank = {"DOOR", {718, 332}, {718, 304}, 303, 304, 1, 0, 4, 4, "GO TO THE CARGO HOLD"};

const Room kScene4130 = {
	kStairwell, 1024, 600, 40, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics), performAction
};

void RunawayEngine::enterStairwell(uint entry) {
	const bool wine = flag(kOfferedWine) && !flag(kTookWine);
	setFlag(kCamilleAway, entry == 4132 || (!wine && (flag(kGotArticle) || (flag(kMetCamilleOnYacht) && randomVariant(2)))));
	setFlag(kTriedPassing, 0);
	if (entry == 4132) {
		_position = Common::Point(776, 405);
		_facing = 0;
		animate(31, 0, 31);
		return;
	}
	_position = entry == 4130 ? Common::Point(275, 440) : Common::Point(718, 332);
	_facing = entry == 4130 ? 3 : 4;
	moveDoor(entry == 4130 ? 5 : 7, false);
	animate(entry == 4130 ? 33 : 35, 0, 8);
	setPosition(_position.x, _position.y, _facing);
	if (!flag(kMetCamilleOnYacht)) {
		approach(687, 408, 2);
		say(80);
		reply(90);
		say(80, 1);
		animate(17, 0, 21, true);
		reply(90, 1);
		say(80, 2);
		animate(17, 32, 38);
		say(80, 3);
		reply(90, 3);
		reply(90, 4);
		animate(17, 37, 32);
		say(80, 5);
		reply(90, 5);
		reply(90, 6);
		setFlag(kMetCamilleOnYacht);
		leaveCamille(0);
		reach(2, 0);
		animate(25, 0, 30);
		goTo(4080);
	} else if (wine) {
		say(80, 10);
		reply(90, 10);
		approach(687, 408, 3);
		moveHead(RunawayHeadMovement::kDown, 1);
		say(0);
		reply(0, 1);
		say(0, 2);
		reply(0, 3);
		delay(250);
		say(0, 4);
		reach(4, 2);
		changeFlag(kTookWine);
		showItem(kJugs, 1);
		say(0, 5);
		reply(0, 6);
		hideItem();
		reply(0, 7);
		say(0, 8);
		animate(15, 54, 49);
		animate(15, 72, 94, true);
		reply(70, 1, 46);
		changeFlag(kCamilleAway);
	}
}

void RunawayEngine::leaveCamille(uint call) {
	animate(15, 54, 49);
	animate(15, 72, 94, true);
	reply(70, call, 46);
	changeFlag(kCamilleAway);
	animate(17, 50, 55);
	animate(19, 0, 9);
	setPosition(776, 405, 4);
}

void RunawayEngine::talkToCamille(const Topic &topic) {
	switch (topic.question) {
	case 16:
		if (flag(kAskedDean))
			say(80, 17);
		break;
	case 18:
		say(80, 19);
		reply(90, 19);
		reply(90, 20);
		say(80, 21);
		setFlag(kAskedPaper);
		break;
	case 22: reply(90, 20); break;
	case 23:
		say(80, flag(kThankedCamille) ? 26 : 24);
		reply(90, flag(kThankedCamille) ? 26 : 24);
		setFlag(kThankedCamille);
		break;
	case 27: leaveCamille(randomVariant(3)); break;
	case 30: say(80, 31); break;
	case 33: setFlag(kOfferedWine); break;
	case 40: reply(90, 41); break;
	case 43: say(80, 44); reply(90, 44); break;
	case 45:
		say(80, 46);
		animate(17, 32, 38);
		say(80, 47);
		animate(17, 37, 32, true);
		reply(90, 47);
		say(80, 48);
		break;
	case 55: say(80, 56); break;
	case 62: say(80, 63); break;
	}
}

void RunawayEngine::advanceCamille() {
	if (flag(kCamilleAway))
		return;
	if (_npcTalking || _animation == 17) {
		if (_npcFrame < 55)
			++_npcFrame;
	} else if (_npcFrame > 49) {
		--_npcFrame;
	}
	_npcBlink = !_npcBlink && _npcFrame == 55 && _animation != 15 && !randomVariant(15);
}

void RunawayEngine::drawStairwell() {
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const uint hall = doorFrame(5);
	drawGraphic(9, anim == 27 && frame >= 35);
	uint panel = 0;
	if (anim == 29 && frame < 31)
		panel = (frame >= 9) + (frame >= 13) + (frame >= 18) + (frame >= 23);
	drawGraphic(11, panel);
	drawGraphic(5, hall);
	drawGraphic(13, anim == 21 ? 126 + frame : hall);
	drawGraphic(7, anim == 23 ? 126 : doorFrame(7));
	const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	if (anim == 15)
		drawGraphic(15, frame);
	else if (!flag(kCamilleAway))
		drawTalkingPose(15, _npcFrame, _speechColor == kCamilleColor ? mouth : 0, _npcBlink);

	// Brian stays on the steps through the menu and the entire conversation.
	if (_seatedFrame && (!_animation || anim == 15))
		drawGraphic(17, _seatedFrame + (_npcSpeaking ? 0 : mouth));
	else if (anim == 15)
		drawBrian();
	else
		drawActor();
	if (flag(kOfferedWine) && !flag(kTookWine))
		drawGraphic(38, 1);
	if (has(kCaseKey))
		drawGraphic(37);
	drawGraphic(4);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
