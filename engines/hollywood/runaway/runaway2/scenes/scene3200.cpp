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

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"PATH", {61, 539}, {2, 598}, 301, 302, 0, 3, 4, 4, nullptr},
	{"HUT", {445, 353}, {600, 325}, 303, 304, 0, 0, 4, 4, nullptr},
	{"GRAVES", {0, 0}, {1524, 391}, 305, 306, 0, 0, 1, 2, "DESECRATE GRAVES"},
	{"GRAVE OF KAI'S GRANDFATHER", {1390, 413}, {1390, 413}, 307, 308, 1, 0, 1, 2, "DESECRATE THE GRAVE OF KAI'S GRANDFATHER"},
	{"GIANT TIKI", {0, 0}, {73, 368}, 309, 310, 0, 0, 1, 2, "MOVE THE GIANT TIKI"},
	{"HEAD", {0, 0}, {806, 484}, 311, 312, 0, 0, 1, 2, nullptr},
	{"HEAD", {0, 0}, {1244, 439}, 313, 314, 0, 0, 1, 2, nullptr},
	{"JUNGLE", {0, 0}, {123, 347}, 315, 316, 0, 0, 1, 4, nullptr},
	{"JUNGLE", {0, 0}, {1850, 518}, 317, 318, 0, 0, 1, 4, nullptr}
};

const ItemAction kItems[] = {
	{kMetalDetector, 3, 319, nullptr},
	{kAolani, 3, 326, nullptr},
	{kTurtleShell, 3, 320, nullptr},
	{kMetalDetector, 4, 321, nullptr},
	{kAolani, 4, 326, nullptr},
	{kTurtleShell, 4, 322, nullptr},
	{kMetalDetector, 5, 323, nullptr},
	{kMetalDetector, 6, 323, nullptr},
	{kMetalDetector, 7, 323, nullptr}
};

const Response kResponses[] = {
	{307, 7}, {321, 21}, {326, 26}
};

void searchGraves(RunawayEngine &vm) {
	if (vm.flag(kFoundGrave) || !vm.flag(kHeardAboutBurial)) {
		vm.sayGlobal(174);
		return;
	}
	if (!vm.flag(kAskedGrimarium)) {
		vm.say(19);
		return;
	}

	vm.approach(vm.position().x, vm.position().y, 4);
	vm.getIdea();
	vm.say(19, 1);
	vm.approach(1703, 511, 0);
	vm.animate(15, 0, 165);
	vm.say(19, 2);
	vm.approach(1524, 391, 0);
	vm.animate(17, 0, 165);
	vm.say(19, 3);
	vm.approach(1390, 413, 0);
	vm.animate(19, 0, 103);
	vm.animate(19, 104, 165, true);
	vm.say(19, 4);
	vm.say(19, 5);
	vm.changeFlag(kFoundGrave);
}

void digUpBook(RunawayEngine &vm) {
	vm.say(22);
	vm.approach(1390, 413, 0);
	vm.moveHead(RunawayHeadMovement::kDown, 1);
	vm.say(22, 1);
	vm.animate(21, 0, 74);
	vm.say(22, 9);
	vm.animate(21, 85, 114);

	// The camera turns away while Brian digs. Only the sound and his comments continue.
	vm.animate(21, 115, 131, true);
	vm.panTo(109, 0, 2400);
	vm.delay(500);
	vm.effect(160);
	vm.delay(9000);
	vm.say(22, 2);
	vm.effect(161);
	vm.delay(2300);
	vm.say(22, 3);
	vm.effect(162);
	vm.delay(1000);
	vm.say(22, 4);
	vm.effect(163);
	vm.delay(4500);
	vm.effect(164);
	vm.delay(650);
	vm.say(22, 5);
	vm.effect(165);
	vm.delay(2000);
	vm.say(22, 10);
	vm.changeFlag(kDugGrave);
	vm.animate(21, 133, 162, true);
	vm.panTo(720, 0, 2400);
	vm.say(22, 6);
	vm.animate(21, 163, 185);
	vm.queueTake(kTurtleShell);
	vm.receive(kSpellBook, 22, 7);
	vm.setPosition(1390, 413, 4);
	vm.say(22, 8);
	vm.approach(1350, 450, 5);
	vm.goTo(3181);
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301:
		vm.say(1);
		if (!vm.flag(kSawGravePath) || !vm.randomVariant(5))
			vm.say(1, 1);
		vm.setFlag(kSawGravePath);
		break;
	case 302:
		vm.approach(61, 539, 0xff);
		vm.goTo(3160);
		break;
	case 303: vm.say(3, vm.randomVariant(2)); break;
	case 304:
		if (!vm.flag(kVisitedHut) && !vm.flag(kKaiInHut))
			vm.say(4);
		vm.approach(445, 353, 0);
		vm.goTo(3180);
		break;
	case 305:
		if (!vm.flag(kSawGraves)) {
			vm.say(5);
			vm.say(5, 1);
			vm.setFlag(kSawGraves);
		} else {
			vm.say(5, vm.flag(kHeardAboutBurial) ? 2 + vm.randomVariant(2) : 0);
		}
		break;
	case 306:
		if (!vm.flag(kHeardAboutBurial)) {
			vm.say(6, vm.flag(kTriedGraves) ? vm.randomVariant(2) : 0);
			vm.setFlag(kTriedGraves, 1);
		} else if (vm.flag(kFoundGrave)) {
			vm.say(6, 4);
		} else {
			vm.say(6, vm.flag(kTriedGraves) < 2 ? 2 : 2 + vm.randomVariant(2));
			vm.setFlag(kTriedGraves, 2);
		}
		break;
	case 308: vm.say(8, vm.randomVariant(2)); break;
	case 309: vm.say(9, vm.randomVariant(2)); break;
	case 310:
		if (vm.graveActions().lever)
			vm.say(10);
		else
			vm.sayGlobal(6);
		break;
	case 311: vm.say(11, vm.randomVariant(5) ? vm.randomVariant(2) : 2); break;
	case 313:
		if (!vm.randomVariant(5))
			vm.say(11, 2);
		else if (vm.randomVariant(2))
			vm.say(11, 1);
		else
			vm.say(13);
		break;
	case 312: case 314:
		switch (vm.graveActions().heads[action == 312 ? 0 : 1]) {
		case 0: vm.sayGlobal(12); break;
		case 1: vm.say(12); break;
		case 2: vm.sayGlobal(6); break;
		case 3: vm.say(14); break;
		case 4: vm.sayGlobal(5); break;
		default: break;
		}
		break;
	case 315: vm.say(15, vm.randomVariant(2)); break;
	case 316: case 318:
		vm.say(16, vm.flag(kTriedJungle) ? vm.randomVariant(2) : 0);
		vm.setFlag(kTriedJungle);
		break;
	case 317: vm.say(17); break;
	case 319: searchGraves(vm); break;
	case 320: vm.say(20, vm.flag(kFoundGrave) ? 2 : vm.flag(kHeardAboutBurial)); break;
	case 322: digUpBook(vm); break;
	case 323:
		if (vm.flag(kAskedGrimarium) && !vm.flag(kFoundGrave))
			vm.say(23);
		else
			vm.sayGlobal(174);
		break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene3200 = {
	kGraves, 1852, 600, 25, {0, 0, 828, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0, performAction
};

void RunawayEngine::enterGraves(uint entry) {
	if (entry == 3201) {
		_position = Common::Point(445, 353);
		_facing = 5;
		approach(391, 395, 5);
	} else if (!flag(kVisitedGraves)) {
		_position = Common::Point(0, 599);
		_facing = 1;
		approach(201, 510, 1);
		say(0);
		say(0, 1);
		setFlag(kVisitedGraves);
	} else {
		_position = Common::Point(115, 580);
		_facing = 1;
		approach(253, 510, 1);
	}
}

void RunawayEngine::drawGraves() {
	const uint bank = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const byte zone = walkZone(_position);
	if (flag(kDugGrave))
		drawGraphic(24);
	if (_position.y >= 418)
		drawGraphic(11);
	if (_position.y >= 458)
		drawGraphic(12);
	if (_position.y >= 444) {
		drawGraphic(13);
		drawGraphic(14);
	}
	if (bank)
		drawGraphic(bank, frame);
	else
		drawBrian();
	if (_position.y < 418)
		drawGraphic(11);
	if (_position.y < 458)
		drawGraphic(12);
	if (_position.y < 444) {
		drawGraphic(13);
		drawGraphic(14);
	}
	if (zone == 1)
		drawGraphic(23);
	if (zone == 2 || zone == 11)
		drawGraphic(7);
	if (zone == 10 || (zone == 14 && _position.y <= 508))
		drawGraphic(8);
	if (zone == 18 || (zone == 17 && _position.y <= 453))
		drawGraphic(9);
	if ((zone == 3 || zone == 4 || zone == 5 || zone == 8) && _position.y < 483)
		drawGraphic(10);
	drawGraphic(4, 0, 60 - _camera.x / 5);
	drawGraphic(6, 0, 624 - _camera.x / 2);
	drawGraphic(5, 0, 828 - _camera.x);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
