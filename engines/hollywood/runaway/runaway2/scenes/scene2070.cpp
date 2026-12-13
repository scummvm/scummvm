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
	{"SHELTER DOOR", {640, 524}, {678, 510}, 301, 302, 0, 1, 4, 4, "GO INTO THE SHELTER"},
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"DOOR", {1495, 523}, {1455, 490}, 305, 306, 0, 0, 1, 2, "TURN ON PICK-UP TRUCK"},
	{"PATH", {585, 609}, {585, 609}, 307, 308, 0, -1, 4, 4, "GO TO THE #"},
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"MOOSE", {1588, 503}, {1425, 480}, 311, 312, 0, 0, 1, 3, nullptr},
	{"ROLLED WIRE", {1217, 522}, {1235, 505}, 313, 314, 0, 0, 1, 2, nullptr},
	{"BOTTLE", {579, 533}, {580, 500}, 353, 354, 1, 0, 1, 2, nullptr},
	{"CHAINSAW", {693, 561}, {730, 535}, 351, 352, 0, 1, 1, 2, nullptr},
	{"PICK-UP TRUCK", {0, 0}, {1440, 480}, 319, 306, 0, 0, 1, 2, nullptr},
	{"FIREWOOD", {693, 561}, {730, 535}, 321, 322, 0, -1, 1, 2, nullptr},
	{"BENCH", {0, 0}, {1035, 530}, 323, 324, 0, 0, 1, 2, "SIT ON THE #"},
	{"TREES IN THE BACKGROUND", {0, 0}, {880, 10}, 325, 326, 0, 0, 1, 4, "GO TOWARDS #"},
	{"WINCH", {0, 0}, {0, 0}, 0, 0, 0, 0, 0, 2, nullptr},
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"BEHEADED MOOSE", {0, 0}, {0, 0}, 0, 0, 0, 0, 0, 2, nullptr},
	{"BLEACH", {0, 0}, {0, 0}, 0, 0, 0, 0, 0, 2, nullptr},
};

const ItemAction kItems[] = {
	{kStick, 7, 335, nullptr},
	{kChainsaw, 6, 331, nullptr},
	{kMooseHead, 6, 333, "PUT # IN THE @"},
	{kAntlers, 7, 334, nullptr},
	{kKnife, 6, 332, nullptr},
	{kKnife, 12, 340, "CARVE NAME INTO BENCH USING KNIFE"},
	{kOilCan, 3, 201, nullptr},
	{kFirewood, 11, 200, nullptr},
};

const Response kResponses[] = {
	{301, 1}, {305, 5}, {306, 6}, {307, 7}, {311, 11}, {312, 12},
	{313, 13}, {314, 14}, {319, 19}, {321, 21}, {322, 22}, {323, 23},
	{324, 24}, {325, 25}, {326, 26}, {331, 31}, {332, 32}, {333, 33},
	{334, 34}, {335, 35}, {340, 40}, {351, 51}, {352, 52}, {353, 53},
	{354, 54},
};

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 302:
		vm.animate(22, 0, 9);
		vm.effect(94);
		vm.animate(22, 10, 34);
		vm.goTo(2060);
		break;
	case 308:
		if (!vm.flag(kMetWazowski))
			vm.say(8);
		vm.approach(585, 609, 0xff);
		vm.goTo(2082);
		break;
	case 331:
		if (!vm.flag(kNeedDisguise) || vm.flag(kCutHead)) {
			vm.say(31, vm.flag(kCutHead) ? 5 + vm.randomVariant(2) : 0);
			break;
		}
		vm.say(31, 1);
		vm.approach(1600, 465, 5);
		vm.animate(48, 0, 9);
		vm.effect(4 + vm.randomVariant(4));
		vm.animate(48, 10, 21);
		vm.effect(4 + vm.randomVariant(4));
		vm.animate(48, 22, 28);
		vm.effect(4 + vm.randomVariant(4));
		vm.animate(48, 29, 64);
		vm.say(31, 2);
		vm.animate(48, 75, 105);
		vm.effect(105);
		vm.animate(48, 106, 174);
		vm.changeFlag(kCutHead);
		vm.showItem(kMooseHead);
		vm.say(31, 3);
		vm.hideItem(false);
		vm.effect(130);
		vm.showItem(kAntlers, 0, kMooseHead);
		vm.say(31, 4);
		vm.hideItem();
		vm.setPosition(1600, 506, 5);
		vm.animate(49, 0, 22);
		vm.effect(8 + vm.randomVariant(4));
		vm.animate(49, 23, 42);
		vm.setPosition(1552, 506, 4);
		break;
	case 352:
		vm.say(52);
		vm.reach(4, 5);
		vm.changeFlag(kTookSaw);
		vm.showItem(kChainsaw);
		vm.say(52, 1);
		vm.effect(132);
		vm.say(52, 2);
		vm.hideItem();
		break;
	case 353:
		vm.say(53, vm.flag(kSawBleach) ? 1 : 0);
		vm.setFlag(kSawBleach);
		break;
	case 354:
		if (!vm.flag(kSawBleach))
			vm.say(53);
		vm.approach(579, 533, 1);
		vm.reach(6, 3);
		vm.changeFlag(kTookBleach);
		vm.showItem(kBleach);
		vm.say(54);
		vm.hideItem();
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene2070 = {
	kOutside, 1838, 620, 53, {10, 10, 714, 10},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0, performAction
};

} // End of namespace Runaway2
} // End of namespace Hollywood
