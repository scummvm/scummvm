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

const Hotspot kDemoBleach = {"BOTTLE", {579, 533}, {580, 500}, 353, 354, 1, 0, 1, 2, nullptr};
const Hotspot kDemoSaw = {"CHAINSAW", {693, 561}, {730, 535}, 351, 352, 0, 1, 1, 2, nullptr};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"SHELTER DOOR", {640, 524}, {678, 510}, 301, 302, 0, 1, 4, 4, "GO INTO THE SHELTER"},
	{"HOOD", {1217, 522}, {1255, 402}, 303, 304, 0, 1, 1, 2, "OPEN #"},
	{"DOOR", {1495, 523}, {1455, 490}, 305, 306, 0, 0, 1, 2, "TURN ON PICK-UP TRUCK"},
	{"PATH", {585, 609}, {585, 609}, 307, 308, 0, -1, 4, 4, "GO TO THE #"},
	{"SHORE OF LAKE", {221, 494}, {116, 467}, 309, 310, 0, -1, 4, 4, nullptr},
	{"MOOSE", {1588, 503}, {1425, 480}, 311, 312, 0, 0, 1, 3, nullptr},
	{"ROLLED WIRE", {1217, 522}, {1235, 505}, 313, 314, 0, 0, 1, 2, nullptr},
	{"GAS TANK", {579, 533}, {580, 500}, 315, 316, 0, 0, 1, 2, nullptr},
	{"ENGINE", {1217, 522}, {1300, 423}, 317, 318, 0, 0, 1, 2, "CHECK #"},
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
	{kStick, 2, 330, nullptr},
	{kStick, 7, 335, nullptr},
	{kChainsaw, 2, 336, nullptr},
	{kGasTank, 2, 339, nullptr},
	{kGasTank, 3, 339, nullptr},
	{kGasTank, 9, 339, nullptr},
	{kGasTank, 10, 339, nullptr},
	{kPlasticTube, 2, 339, nullptr},
	{kPlasticTube, 3, 339, nullptr},
	{kPlasticTube, 9, 339, nullptr},
	{kPlasticTube, 10, 339, nullptr},
	{kSparkPlug, 9, 338, nullptr},
	{kOilCan, 2, 201, nullptr},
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
	{324, 24}, {325, 25}, {326, 26}, {332, 32}, {333, 33}, {334, 34},
	{335, 35}, {340, 40}, {351, 51},
};

void examineWire(RunawayEngine &vm) {
	if (!vm.flag(kCheckedWire)) {
		vm.approach(1217, 522, 1);
		vm.say(13);
		vm.setFlag(kCheckedWire);
		if (!vm.flag(kAteSushi))
			return;
	}
	if (!vm.flag(kAteSushi)) {
		vm.say(13, 1);
	} else if (vm.flag(kCheckedWire) == 1) {
		vm.reach(6, 3);
		vm.say(13, 2);
		vm.setFlag(kCheckedWire, 2);
	} else {
		vm.say(13, 3);
	}
}

void startTruck(RunawayEngine &vm) {
	if (!vm.flag(kAteSushi) || !vm.flag(kTriedWinch)) {
		vm.say(6);
		return;
	}
	vm.approach(1495, 523, 7);
	if (vm.flag(kFixedTruck))
		vm.say(6, 4);
	else if (!vm.flag(kTriedTruck))
		vm.say(6, 1);
	vm.animate(18, 0, 54);
	if (!vm.flag(kTriedTruck))
		vm.say(6, 12);
	vm.effect(vm.flag(kFixedTruck) ? 98 : 96);
	vm.animate(18, 63, 67);
	vm.delay(600);
	vm.animate(18, 67, 63);
	vm.say(6, vm.flag(kFixedTruck) ? 5 : vm.flag(kTriedTruck) ? 3 : 2);
	vm.animate(16, 0, 40);
	vm.setPosition(1495, 523, 3);
	if (vm.flag(kFixedTruck)) {
		vm.say(6, 6);
		vm.approach(1217, 522, 1);
		vm.animate(52, 0, 25, true);
		vm.say(6, 7);
		vm.animate(52, 26, 92);
		vm.goTo(2091);
	} else if (!vm.flag(kTriedTruck)) {
		vm.setFlag(kTriedTruck);
		vm.say(6, 13);
	}
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 302:
		vm.animate(22, 0, 9);
		vm.effect(94);
		vm.animate(22, 10, 34);
		vm.goTo(2060);
		break;
	case 303:
		vm.say(3, vm.flag(kHoodOpen) ? 3 : vm.flag(kTriedHood));
		break;
	case 304:
		if (vm.flag(kHoodOpen)) {
			if (vm.flag(kFixedTruck)) {
				vm.say(4, 6);
			} else {
				vm.say(4, 5);
				vm.animate(46, 0, 76);
				vm.changeFlag(kHoodOpen, 0);
				vm.give(kStick);
			}
		} else {
			vm.animate(20, 0, 118);
			vm.say(4, vm.flag(kTriedHood));
			if (vm.flag(kTriedHood) < 2)
				vm.setFlag(kTriedHood, vm.flag(kTriedHood) + 1);
		}
		break;
	case 306:
		if (vm.isDemo())
			return false;
		startTruck(vm);
		break;
	case 308:
		if (!vm.flag(kMetWazowski))
			vm.say(8);
		vm.approach(585, 609, 0xff);
		vm.goTo(vm.isDemo() ? 2082 : 2083);
		break;
	case 309:
		vm.say(9, vm.flag(kSeenLake));
		break;
	case 310:
		if (!vm.flag(kSeenLake))
			vm.say(10);
		vm.approach(221, 494, 7);
		vm.animate(35, 0, 30);
		vm.goTo(2090);
		break;
	case 313:
		if (vm.isDemo())
			return false;
		examineWire(vm);
		break;
	case 314:
		if (vm.isDemo())
			return false;
		if (!vm.flag(kAteSushi)) {
			vm.say(14, vm.flag(kCheckedWire) ? 0 : 3);
			break;
		}
		if (!vm.flag(kCheckedWire))
			examineWire(vm);
		vm.approach(1217, 522, 1);
		vm.animate(52, 0, 25);
		vm.animate(52, 93, 111);
		vm.say(14, vm.flag(kTriedWinch) ? 2 : 1);
		vm.setFlag(kTriedWinch);
		break;
	case 315:
		vm.say(15, vm.flag(kSawFuel));
		vm.setFlag(kSawFuel);
		break;
	case 316:
		vm.say(16);
		vm.approach(579, 533, 1);
		vm.reach(6, 3);
		vm.changeFlag(kTookGasTank);
		vm.receive(kGasTank, 16, 1);
		break;
	case 317: case 318:
		if (vm.flag(kFixedTruck)) {
			vm.say(18, 2);
		} else {
			if (action == 318 || !vm.flag(kSawEngine))
				vm.say(action == 317 ? 17 : 18, action == 317 ? 2 : 1);
			vm.approach(1217, 522, 1);
			vm.animate(54, 0, 67);
			vm.say(17, action == 317 && vm.flag(kSawEngine) ? 4 : 3);
			vm.setFlag(kSawEngine);
		}
		break;
	case 330:
		if (!vm.flag(kTriedHood) || vm.flag(kHoodOpen)) {
			vm.say(30, vm.randomVariant(2));
			break;
		}
		vm.say(30, 2);
		if (vm.flag(kClawOnStick)) {
			vm.say(30, 5);
			vm.setFlag(kClawOnStick, 0);
			vm.give(kClaw);
		}
		vm.approach(1217, 522, 1);
		vm.animate(45, 0, 69);
		vm.say(30, 3);
		vm.animate(45, 70, 91);
		vm.say(30, 4);
		vm.changeFlag(kHoodOpen);
		vm.queueTake(kStick);
		break;
	case 336:
		vm.say(36, vm.randomVariant(2));
		break;
	case 338:
		vm.say(38);
		vm.approach(1217, 522, 1);
		vm.animate(47, 0, 92);
		vm.queueTake(kSparkPlug);
		vm.changeFlag(kFixedTruck);
		vm.say(38, 1);
		break;
	case 339:
		if (!vm.has(kGasTank)) {
			vm.say(39, vm.flag(kTriedGas));
			vm.setFlag(kTriedGas);
		} else if (!vm.has(kPlasticTube)) {
			vm.say(39, 2);
			vm.say(39, 3);
		} else if (vm.flag(kFuelMix)) {
			vm.say(39, 7);
		} else {
			vm.say(39, 4);
			vm.approach(1490, 470, 5);
			vm.animate(50, 0, 17);
			vm.effect(104);
			vm.delay(4200);
			vm.say(39, 5);
			vm.animate(50, 18, 29);
			vm.changeFlag(kFuelMix, 1);
			vm.receive(kGasTank, 39, 6);
		}
		break;
	case 331:
		if (!vm.flag(kNeedDisguise) || vm.flag(kCutHead)) {
			vm.say(31, vm.flag(kCutHead) ? 5 + vm.randomVariant(2) : 0);
			break;
		}
		if (!vm.isDemo() && !vm.flag(kFueledSaw)) {
			vm.say(31, vm.flag(kTriedMoose) ? 9 : 7);
			vm.setFlag(kTriedMoose);
			vm.setFlag(kCheckedSaw);
			break;
		}
		vm.say(31, vm.flag(kTriedMoose) ? 8 : 1);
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
	kOutside, 1838, 620, 58, {10, 10, 714, 10},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0, performAction
};

const Room kDemoOutside = {
	kOutside, 1838, 620, 53, {10, 10, 714, 10},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0, performAction
};

void RunawayEngine::drawTruck(uint animation) {
	const uint frame = _animation ? _animationFrame : _heldFrame;
	if (animation == 18 || animation == 16)
		drawGraphic(14, animation == 18 ? frame : 69 + frame);
	// The hood pauses while Brian changes his grip. Its cels are in a
	// separate bank shared by the three attempts to open or close it.
	uint hood = flag(kHoodOpen) ? 49 : 0;
	if (animation == 20) {
		if (frame < 13 || frame >= 115)
			hood = 0;
		else if (frame < 42)
			hood = MIN<uint>(frame - 11, 11);
		else if (frame < 108)
			hood = MIN<uint>(frame - 30, 14);
		else
			hood = MIN<uint>(frame - 93, 20);
	} else if (animation == 45) {
		if (frame < 31)
			hood = CLIP<int>((int)frame + 11, 21, 33);
		else if (frame < 82)
			hood = CLIP<int>((int)frame - 24, 34, 43);
		else
			hood = MIN<uint>(frame - 38, 49);
	} else if (animation == 46) {
		if (frame < 44)
			hood = CLIP<int>(frame + 24, 50, 61);
		else
			hood = frame < 54 ? frame + 18 : 0;
	}
	drawGraphic(12, hood);
	if (animation == 52) {
		if (flag(kFixedTruck))
			drawGraphic(53, frame);
		else
			drawGraphic(51, frame < 93 ? frame : frame - 67);
	} else if (animation == 56) {
		drawGraphic(56, frame);
		drawGraphic(57, frame);
		drawGraphic(55, MIN<uint>(frame, 49));
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
