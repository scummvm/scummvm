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
	{"INSIDE OF THE HYDROPLANE", {699, 408}, {699, 408}, 304, 301, 0, 1, 4, 4, "GET INTO THE HYDROPLANE"},
	{"JUNGLE", {30, 459}, {30, 459}, 305, 306, 0, 0, 4, 4, "GO TOWARDS THIS PART OF THE JUNGLE"},
	{"JUNGLE", {1890, 450}, {1890, 450}, 307, 308, 0, 3, 4, 4, "GO TOWARDS THIS PART OF THE JUNGLE"},
	{"TREETOP", {590, 435}, {590, 435}, 311, 312, 1, -1, 1, 4, "CLIMB TO THE TREETOP"},
	{"HYDROPLANE WING", {}, {276, 290}, 313, 314, 0, 0, 1, 2, "PUSH #"},
	{"HATCH", {954, 327}, {954, 330}, 315, 316, 0, 0, 1, 2, "OPEN #"},
	{"RAY OF LIGHT", {}, {}, 318, 319, -1, -1, 1, 2, "CATCH SOME RAYS"},
	{"MAGNIFYING GLASS STUCK INTO THE GROUND", {1428, 417}, {1392, 391}, 320, 321, 0, 0, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kMonkey, 2, 69, nullptr},
	{kMonkey, 3, 69, nullptr},
	{kMonkey, 4, 302, nullptr},
	{kAmber, 4, 309, nullptr},
	{kAmber, 6, 35, nullptr},
	{kWhiskey, 4, 309, nullptr},
	{kKey, 7, 322, nullptr},
	{kBinoculars, 4, 323, "LOOK AT @ THROUGH #"},
	{kSlingshot, 4, 324, "SHOOT AT @ WITH #"},
	{kKey, 8, 325, "WELD # WITH @"},
	{kMagnifier, 7, 327, "PUT # IN @"},
	{kBinoculars, 7, 328, nullptr}
};

const Response kResponses[] = {
	{302, 1}, {304, 2}, {309, 6}, {314, 11}, {318, 14}, {319, 15}
};

void closeHatch(RunawayEngine &vm) {
	vm.effect(42);
	vm.animate(28, 0, 7);
	vm.changeFlag(kLeverOpen, 0);
}

void searchHatch(RunawayEngine &vm) {
	if (!vm.flag(kLeverOpen)) {
		vm.say(12, 13);
		return;
	}
	if (!vm.flag(kLeverFixed)) {
		vm.say(12);
		vm.approach(954, 327, 3);
		closeHatch(vm);
		vm.say(12, 1);
		vm.setFlag(kLeverSlips);
		return;
	}
	if (!vm.flag(kSearchedHatch))
		vm.say(12, 2);
	else
		vm.say(12, vm.restoredContentEnabled() ? 3 + vm.randomVariant(3) : 3);
	vm.approach(954, 327, 3);
	vm.animate(14, 0, 17);
	if (!vm.has(kWater)) {
		vm.say(12, 6);
		vm.showItem(kWater);
		vm.say(12, 7);
		vm.hideItem();
		vm.say(12, 8);
		vm.showItem(kTool);
		vm.say(12, 9);
		vm.hideItem();
	}
	if (vm.flag(kSlipped) && !vm.has(kSpray)) {
		vm.say(12, 10);
		vm.showItem(kSpray);
		vm.say(12, 11);
		vm.hideItem();
	}
	vm.say(12, 12);
	vm.animate(14, 18, 28);
	vm.setFlag(kSearchedHatch);
}

void shootBag(RunawayEngine &vm) {
	if (!vm.flag(kSawBag) || vm.has(kBag)) {
		vm.say(20, vm.has(kBag) ? 5 : 0);
		return;
	}
	vm.say(20, 1);
	vm.approach(590, 435, 7);
	vm.animate(16, 0, 26);
	vm.animate(16, 27, 130, true);
	vm.say(20, 2);
	vm.animate(16, 131, 142, true);
	vm.say(20, 3);
	vm.showItem(kBag);
	vm.say(20, 4);
	vm.hideItem();
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 29: vm.sayGlobal(vm.randomVariant(5) ? 23 : 14); break;
	case 301:
		vm.animate(9, 0, 23);
		vm.goTo(1101);
		break;
	case 305:
		vm.say(3, vm.flag(kTriedLeftPath));
		break;
	case 306:
		if (vm.flag(kTriedLeftPath) && vm.randomVariant(100) >= 20) {
			vm.say(4, 2);
			break;
		}
		vm.say(4, vm.flag(kTriedLeftPath) ? 3 : 0);
		vm.approach(30, 459, 6);
		vm.effect(44);
		vm.approach(300, 459, 3);
		vm.say(4, vm.flag(kTriedLeftPath) ? 4 : 1);
		vm.setFlag(kTriedLeftPath);
		break;
	case 307:
		vm.say(5, vm.flag(kTookRightPath));
		break;
	case 308:
		vm.setFlag(kTookRightPath);
		vm.goTo(1111);
		break;
	case 311:
		vm.animate(30, 0, 6);
		vm.delay(480);
		vm.animate(30, 7, 14);
		vm.delay(600);
		vm.animate(30, 15, 23);
		vm.say(8, vm.flag(kSawBag));
		break;
	case 312:
		vm.approach(vm.position().x, vm.position().y, 4);
		vm.say(9);
		break;
	case 313:
		if (vm.randomVariant(2)) {
			vm.say(10, 2);
		} else {
			vm.say(10);
			if (vm.randomVariant(2)) {
				vm.delay(1000);
				vm.say(10, 1);
			}
		}
		break;
	case 315:
		searchHatch(vm);
		break;
	case 316:
		vm.say(13, vm.flag(kLeverOpen));
		break;
	case 320:
	case 321:
		vm.say(action == 320 ? 16 : 17, vm.flag(kWeldedKey));
		break;
	case 322:
		vm.say(18, vm.flag(kWeldedKey) ? 2 : vm.flag(kPlacedLens));
		break;
	case 323:
		vm.say(19, !vm.flag(kSawBag) ? 0 : vm.has(kBag) ? 6 : 4);
		vm.animate(24, 0, 30);
		if (vm.restoredContentEnabled() && !vm.flag(kSawBag))
			vm.say(19, 1);
		vm.movie(vm.has(kBag) ? 6 : 7);
		vm.animate(24, 31, 50);
		if (!vm.flag(kSawBag)) {
			vm.approach(590, 435, 4);
			vm.say(19, 3);
			vm.changeFlag(kSawBag);
		}
		break;
	case 324:
		shootBag(vm);
		break;
	case 325:
		if (vm.flag(kWeldedKey)) {
			vm.say(21, 2);
			break;
		}
		vm.say(21);
		vm.animate(20, 0, 57);
		vm.animate(20, 56, 41);
		vm.animate(20, 58, 74);
		vm.animate(20, 73, 58);
		vm.animate(20, 41, 41);
		vm.animate(20, 75, 91);
		vm.queueTake(kKey);
		vm.changeFlag(kWeldedKey);
		vm.showItem(kKey);
		vm.say(21, 1);
		vm.hideItem();
		vm.animate(20, 92, 137);
		break;
	case 327:
		if (!vm.flag(kExtendedHandle)) {
			vm.say(22);
			vm.setFlag(kNeedHandle);
			break;
		}
		vm.say(22, 1);
		vm.approach(vm.position().x, vm.position().y, 0);
		vm.lookAround();
		vm.approach(1409, 411, 7);
		vm.say(22, 2);
		vm.animate(18, 0, 41);
		vm.effect(43);
		vm.animate(18, 42, 85);
		vm.changeFlag(kPlacedLens);
		vm.queueTake(kMagnifier);
		vm.say(22, 3);
		break;
	case 328:
		vm.say(23, vm.flag(kPlacedLens));
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene1050 = {
	kJungle, 1924, 600, 32, {100, 0, 800, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0, performAction
};

void RunawayEngine::enterJungle(uint entry) {
	if (entry == 1052) {
		_position = Common::Point(1890, 450);
		_facing = 5;
		approach(1690, 450, 5);
		return;
	}
	_position = Common::Point(699, 408);
	_facing = 5;
	animate(11, 0, 14);
	Common::Point target = _position;
	if (!flag(kEnteredJungle)) {
		say(0);
		target = Common::Point(689, 438);
		approach(target.x, target.y, 4);
		lookAround();
		approach(target.x, target.y, 0);
		lookAround();
		approach(target.x, target.y, 4);
		say(0, 1);
		changeFlag(kEnteredJungle);
	} else if (!has(kLicense)) {
		animate(22, 0, 24);
		changeFlag(kEnteredJungle, 2);
		say(0, 2);
		target = Common::Point(600, 424);
		approach(target.x, target.y, 5);
		reach(4, 0);
		showItem(kLicense);
		say(0, 3);
		hideItem();
		if (_restoredContent && !flag(kSawBag))
			say(0, 4);
	}
	if (flag(kLeverOpen) && flag(kLeverSlips) == 1 && !flag(kLeverFixed)) {
		closeHatch(*this);
		approach(target.x, target.y, 1);
		say(0, 5);
	}
}

void RunawayEngine::drawJungle() {
	const uint animation = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	if (animation == 22)
		drawGraphic(22, frame);
	else if (flag(kEnteredJungle) == 2 && !has(kLicense))
		drawGraphic(22, 24);
	if (flag(kPlacedLens) && animation != 20)
		drawGraphic(18, 86);
	if (animation == 16 && frame >= 107)
		drawGraphic(26, MIN<uint>(21, frame - 106));
	if (animation == 22 || animation == 28)
		drawBrian();
	else
		drawActor();
	drawGraphic(_position.y < 390 && _position.x > 930 ? 13 : 4);
	drawGraphic(28, animation == 28 ? frame : flag(kLeverOpen) ? 0 : 7);
	drawGraphic(5, 0, 25 - _camera.x / 4);
	drawGraphic(6, 0, 200 - _camera.x / 4);
	drawGraphic(7, 0, 100 - _camera.x / 8);
	drawGraphic(8, 0, 400 - _camera.x / 2);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
