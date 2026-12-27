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
	{"CONTAINER", {231, 435}, {300, 370}, 301, 302, 0, 0, 1, 2, "OPEN #"},
	{"BASEMENT DOORS", {514, 506}, {660, 320}, 303, 304, 0, 0, 1, 2, "OPEN #"},
	{"BEACH", {190, 699}, {100, 700}, 305, 306, 0, 3, 4, 4, nullptr},
	{"BOARD", {514, 506}, {620, 345}, 307, 308, 0, 0, 1, 2, "BREAK #"},
	{"STEEL CABLE", {514, 506}, {595, 420}, 309, 310, 0, 0, 1, 2, "PULL ON #"},
	{"BASEMENT ENTRANCE", {514, 506}, {640, 400}, 311, 312, 0, 1, 4, 4, "ENTER THE BASEMENT"}
};

const ItemAction kItems[] = {
	{kLittleDemon, 4, 317, nullptr},
	{kSteelCable, 4, 313, "HOOK # TO THE @"},
	{kRope, 4, 314, "TIE # TO THE @"},
	{kToolBox, 4, 315, nullptr},
	{0, 1, 318, "THROW # AT THE CONTAINER"}
};

const Response kResponses[] = {
	{309, 9}, {315, 15}
};

void searchContainer(RunawayEngine &vm) {
	const bool again = vm.flag(kSearchedBin);
	vm.say(2, again ? 5 + vm.randomVariant(2) : 0);
	vm.approach(231, 435, 1);
	if (!again)
		vm.say(2, 1);
	vm.animate(5, 0, 37);
	if (again) {
		vm.say(2, 7 + vm.randomVariant(2));
	} else {
		vm.say(2, 2);
		vm.receive(kButter, 2, 3);
		vm.say(2, 4);
		vm.changeFlag(kSearchedBin);
	}
	vm.animate(5, 48, 68);
}

void openBasement(RunawayEngine &vm) {
	if (vm.flag(kBasementOpen)) {
		vm.say(4, 5);
		vm.say(4, 6);
	} else if (!vm.flag(kBrokeBoard)) {
		vm.say(4);
	} else {
		vm.approach(514, 506, 1);
		vm.say(4, 1);
		vm.animate(26, 0, 40);
		vm.animate(26, 41, 138, true);
		vm.say(4, 2);
		vm.animate(26, 139, 179, true);
		vm.say(4, 3);
		vm.animate(26, 190, 208, true);
		vm.say(4, 4);
		vm.say(12);
		vm.animate(26, 209, 217);
		vm.changeFlag(kBasementOpen);
		vm.goTo(3121);
	}
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301: vm.say(1, vm.randomVariant(2)); break;
	case 302: searchContainer(vm); break;
	case 303:
		vm.say(3, vm.flag(kBasementOpen) ? 2 : vm.flag(kSawDoors));
		vm.setFlag(kSawDoors);
		break;
	case 304: openBasement(vm); break;
	case 305: vm.say(5, vm.randomVariant(2)); break;
	case 306:
		vm.approach(190, 699, 5);
		vm.goTo(3156);
		break;
	case 307: vm.say(7, vm.flag(kBrokeBoard) ? 1 + vm.randomVariant(2) : 0); break;
	case 308: vm.say(8, vm.flag(kBrokeBoard)); break;
	case 310:
		if (!vm.flag(kPulledCable))
			vm.say(10);
		vm.approach(514, 506, 1);
		vm.say(10, vm.flag(kPulledCable) ? 4 : 1);
		vm.animate(24, 57, 184);
		vm.animate(24, 185, 204, true);
		vm.say(10, 2);
		vm.say(10, vm.flag(kPulledCable) ? 5 : 3);
		vm.setFlag(kPulledCable);
		break;
	case 311: vm.say(11, vm.flag(kLampOn)); break;
	case 312:
		vm.say(12, 1);
		vm.animate(17, 0, 31);
		vm.goTo(3121);
		break;
	case 313:
		if (vm.flag(kBrokeBoard)) {
			vm.sayGlobal(2);
		} else {
			vm.say(13);
			vm.approach(514, 506, 1);
			vm.animate(22, 0, 61);
			vm.queueTake(kSteelCable);
			vm.changeFlag(kCableOnBoard);
		}
		break;
	case 314:
		if (vm.flag(kBrokeBoard))
			vm.sayGlobal(2);
		else
			vm.say(14, vm.flag(kCableOnBoard));
		break;
	case 317: vm.sayGlobal(150, vm.randomVariant(2)); break;
	case 318: vm.sayGlobal(17); break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene3140 = {
	kBasementDoors, 1024, 700, 28, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0, performAction
};

void RunawayEngine::enterBasementDoors(uint entry) {
	if (entry == 3143) {
		_position = Common::Point(514, 506);
		_facing = 5;
		animate(15, 0, 33);
		setPosition(514, 506, 5);
		byte power = breakers();
		const bool lit = power & kHousePower;
		if (!lit) {
			// Brian restores Lokelani's lights, switching off a spare circuit if needed.
			power |= kHousePower;
			if (breakersOverloaded(power)) {
				if (power & kRestaurantPower)
					power &= ~kRestaurantPower;
				else if (power & kShopPower)
					power &= ~kShopPower;
				else
					power &= ~kPhotoPower;
			}
			changeFlag(kBreakerSwitches, power);
		}
		say(0, lit);
		approach(494, 526, 5);
		goTo(3033);
	} else if (entry == 3142) {
		_position = Common::Point(514, 506);
		_facing = 5;
		setFlag(kBrokeBoard);
		setFlag(kBasementOpen);
		animate(15, 0, 33);
	} else {
		_position = Common::Point(190, 699);
		_facing = 1;
		approach(430, 550, 1);
	}
}

void RunawayEngine::drawBasementDoors() {
	const uint bank = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const bool open = flag(kBasementOpen);
	// The lid and each half of the door move on separate tracks.
	uint lid = 0;
	if (bank == 5 && frame > 12 && frame < 58)
		lid = frame - 12;
	drawGraphic(7, lid);
	if (open || bank == 26)
		drawGraphic(13, 1);
	drawGraphic(9, bank == 26 ? CLIP<int>((int)frame - 67, 0, 35) : open ? 35 : 0);
	drawGraphic(11, bank == 26 ? CLIP<int>((int)frame - 13, 0, 41) : open ? 41 : 0);
	if (!open && bank != 26)
		drawGraphic(13, flag(kBrokeBoard));
	if (bank != 22 && bank != 24)
		drawGraphic(20, flag(kCableOnBoard));
	if (bank) {
		drawGraphic(bank, frame);
		if (_position.x < 250)
			drawGraphic(19);
	} else {
		drawBrian();
	}
	drawGraphic(4);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
