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
	{"SURFER COVE", {1070, 440}, {850, 580}, 301, 302, 0, 3, 4, 4, "RETURN TO THE COVE"},
	{"MOTORBOAT", {910, 357}, {859, 324}, 303, 304, 0, 0, 1, 2, "JUMP INTO THE MOTORBOAT"},
	{"TOOL BOX", {910, 357}, {927, 325}, 305, 306, 0, 0, 1, 2, nullptr},
	{"OPEN SEA", {0, 0}, {151, 142}, 307, 308, 0, 0, 1, 4, nullptr}
};

const ItemAction kItems[] = {
	{kLittleDemon, 2, 309, "PUT LITTLE DEMON IN THE MOTORBOAT"},
	{kSteelCable, 2, 310, "TIE UP THE MOTORBOAT"},
	{kBeerBottle, 2, 311, "CHRISTEN THE MOTORBOAT"},
	{kRope, 2, 310, "TIE UP THE MOTORBOAT"},
	{kToolBox, 2, 312, "FIX THE MOTORBOAT"}
};

const Response kResponses[] = {
	{310, 10}, {311, 11}, {312, 12}
};

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301: vm.say(1, vm.randomVariant(2)); break;
	case 302:
		vm.approach(1070, 440, 3);
		vm.animate(8, 0, 90);
		vm.goTo(3052);
		break;
	case 303: vm.say(3, vm.randomVariant(2)); break;
	case 304: vm.say(4, vm.flag(kKnifeRiding) ? 2 : vm.randomVariant(2)); break;
	case 305:
		vm.say(5);
		vm.setFlag(kSawToolBox);
		break;
	case 306:
		if (!vm.flag(kSawToolBox))
			vm.say(5);
		vm.approach(910, 357, 1);
		vm.say(6);
		vm.reach(4, 2);
		vm.changeFlag(kTookToolBox);
		vm.receive(kToolBox, 6, 1);
		break;
	case 307:
		vm.say(7, vm.flag(kSawOpenSea));
		vm.setFlag(kSawOpenSea);
		break;
	case 308:
		if (!vm.flag(kSawOpenSea))
			vm.say(7);
		vm.say(8, vm.flag(kSawOpenSea) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawOpenSea);
		break;
	case 309: vm.say(9); break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene3130 = {
	kMotorboat, 1124, 600, 13, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0, performAction
};

void RunawayEngine::enterMotorboat() {
	_position = Common::Point(1070, 440);
	_facing = 7;
	setFlag(kVisitedBoat);
	animate(6, 0, 83);
	setPosition(1070, 440, 7);
	approach(961, 392, 7);
}

void RunawayEngine::drawMotorboat() {
	drawGraphic(10, _roomTime / 60);
	if (!flag(kTookToolBox))
		drawGraphic(12);
	const uint bank = _animation ? _animation : _heldAnimation;
	if (bank == 6 || bank == 8)
		drawGraphic(bank, _animation ? _animationFrame : _heldFrame);
	else
		drawBrian();
	drawGraphic(4);
	drawGraphic(5);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
