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
	{"SIGN", {936, 383}, {1110, 160}, 301, 302, 1, 0, 1, 2, "REMOVE #"},
	{"END OF THE BRIDGE", {}, {1600, 220}, 303, 304, -1, -1, 1, 4, "CROSS BRIDGE"},
	{"BRIDGE", {906, 390}, {1600, 220}, 305, 304, 0, 0, 1, 4, "CROSS #"},
	{"JUNGLE", {20, 480}, {0, 390}, 306, 307, 0, 1, 4, 4, "RETURN TO THE JUNGLE"},
	{"GORGE", {953, 408}, {1250, 600}, 308, 309, 1, 1, 1, 4, "GO DOWN TO THE #"}
};

const ItemAction kItems[] = {
	{kLicense, 2, 1, nullptr},
	{kMonkey, 4, 69, nullptr},
	{kSlingshot, 2, 310, nullptr},
	{kSpray, 3, 312, nullptr},
	{kSnowshoes, 3, 313, "CROSS THE @ WITH THE # ON"},
	{kBinoculars, 2, 314, "LOOK AT @ WITH THE #"},
	{0, 2, 311, "THROW # AT THE OTHER @"}
};

void readSign(RunawayEngine &vm) {
	vm.movie(9);
	vm.say(1, vm.flag(kReadSign) ? 2 : 1);
	vm.setFlag(kReadSign);
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301:
		readSign(vm);
		break;
	case 302:
		vm.say(2, vm.flag(kReadSign) ? vm.randomVariant(2) : 2);
		break;
	case 303:
		vm.say(3, vm.randomVariant(2));
		break;
	case 304:
		if (vm.flag(kReadSign)) {
			vm.say(4, 1 + vm.randomVariant(2));
		} else {
			vm.say(4);
			vm.approach(936, 383, 1);
			readSign(vm);
		}
		break;
	case 305:
		vm.say(5, vm.randomVariant(2));
		break;
	case 306:
		vm.say(6);
		break;
	case 307:
		vm.goTo(1112);
		break;
	case 308:
	case 309:
		vm.animate(16, 0, 20);
		vm.say(action == 308 ? 7 : 8, vm.randomVariant(2));
		vm.animate(16, 21, 40);
		break;
	case 310:
	case 311:
	case 312:
		vm.say(action - 301);
		break;
	case 313:
		vm.say(12, vm.flag(kReadBeforeShoes) ? 6 : 7);
		vm.say(12);
		vm.approach(906, 390, 1);
		vm.say(12, 1);
		vm.approach(200, 420, 5);
		vm.say(12, 2);
		vm.say(12, 3);
		vm.say(12, 4);
		vm.approach(906, 390, 1);
		vm.say(12, 5);
		vm.effect(70);
		vm.animate(18, 0, 213);
		vm.movie(8);
		vm.goTo(9030);
		break;
	case 314:
		vm.say(13);
		vm.approach(906, 390, 1);
		vm.animate(21, 0, 22);
		vm.movie(12);
		vm.animate(21, 23, 43);
		vm.say(13, 1 + vm.randomVariant(2));
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene1090 = {
	kBridge, 1648, 600, 23, {100, 0, 624, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0, performAction
};

void RunawayEngine::enterBridge() {
	_position = Common::Point(35, 430);
	_facing = 1;
	if (!flag(kEnteredBridge))
		say(0);
	approach(200, 430, 3);
	if (!flag(kEnteredBridge)) {
		say(0, 1);
		approach(953, 408, 3);
		animate(16, 0, 20);
		say(0, 2);
		animate(16, 21, 40);
		say(0, 3);
		setFlag(kEnteredBridge);
	}
}

void RunawayEngine::drawBridge() {
	const uint tick = _roomTime / 80;
	drawGraphic(14, tick);
	drawGraphic(12, tick);
	drawGraphic(10, tick);
	drawGraphic(8, tick);
	drawGraphic(6, tick);
	drawActor();
	drawGraphic(4);
	drawGraphic(5, 0, 50 - _camera.x / 2);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
