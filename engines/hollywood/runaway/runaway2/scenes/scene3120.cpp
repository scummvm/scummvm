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
	{"BASEMENT EXIT", {315, 332}, {595, 300}, 301, 302, 0, 1, 4, 4, "LEAVE BASEMENT"},
	{"LAMP", {825, 285}, {888, 268}, 303, 304, 0, 1, 1, 2, "USE #"},
	{"CIRCUIT-BREAKER PANEL", {210, 336}, {210, 336}, 305, 306, 0, 0, 1, 2, "GET TO WORK ON THE CIRCUIT-BREAKER PANEL"},
	{"BIG BOTTLE", {0, 0}, {643, 345}, 307, 308, 0, 0, 1, 2, nullptr},
	{"ROOM UNDER STAIRS", {623, 290}, {618, 287}, 309, 310, -1, -1, 1, 4, "ENTER #"},
	{"GENERATOR", {811, 282}, {811, 282}, 311, 312, 0, 0, 1, 2, "TURN OFF GENERATOR"},
	{"BARRELS", {757, 274}, {757, 274}, 313, 314, 1, 0, 1, 2, nullptr},
	{"BOARDS", {305, 324}, {305, 324}, 315, 316, 0, 0, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kLittleDemon, 3, 321, "LET LITTLE DEMON PLAY AROUND WITH THE CIRCUIT-BREAKER PANEL"},
	{kAolani, 3, 320, "REVIVE AOLANI USING ELECTRIC SHOCK THERAPY"},
	{kToolBox, 3, 318, "FIX CIRCUIT-BREAKER PANEL"},
	{kSteelCable, 4, 319, "USE HOOK AS A BOTTLE-OPENER"},
	{kBeerBottle, 4, 322, nullptr},
	{kAolani, 6, 320, nullptr},
	{kToolBox, 6, 318, "FIX THE GENERATOR"},
	{kCigarHolder, 7, 322, "USE THE CIGAR HOLDER WITH THE TANKS"},
	{0, 5, 317, "STORE # IN THE @"}
};

const Response kResponses[] = {
	{318, 18}, {319, 19}, {320, 20}
};

void searchStoreroom(RunawayEngine &vm) {
	vm.approach(623, 290, 7);
	if (!vm.flag(kSawStore)) {
		vm.say(9);
		vm.setFlag(kSawStore);
	}
	const byte searched = vm.flag(kTookDetector);
	if (searched < 2)
		vm.say(10, searched ? 4 : 0);
	vm.approach(524, 242, 0);
	if (!searched) {
		vm.effect(100);
		vm.delay(850);
		vm.say(10, 2);
		vm.receive(kMetalDetector, 10, 3);
		vm.approach(623, 290, 4);
		vm.say(10, 7);
		vm.changeFlag(kTookDetector);
	} else {
		vm.delay(700);
		vm.say(10, searched == 1 ? 5 : 5 + vm.randomVariant(2));
		vm.approach(623, 290, 4);
		vm.changeFlag(kTookDetector, 2);
	}
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301:
		vm.moveHead(RunawayHeadMovement::kUp, 2);
		vm.say(1);
		break;
	case 302:
		if (!vm.skippingExit())
			vm.say(2, vm.randomVariant(3));
		vm.animate(6, 0, 130);
		vm.goTo(3142);
		break;
	case 303: vm.say(3, !vm.flag(kLampOn)); break;
	case 304: {
		const bool turnOn = !vm.flag(kLampOn);
		const bool firstUse = turnOn && !vm.flag(kUsedBasementLamp);
		if (firstUse)
			vm.say(4);
		if (turnOn)
			vm.animate(16, 0, 29);
		else
			vm.animate(18, 0, 33);
		vm.changeFlag(kLampOn, turnOn);
		vm.setPosition(825, 285, 1);
		if (firstUse) {
			vm.say(4, 1);
			vm.setFlag(kUsedBasementLamp);
		}
		break;
	}
	case 305: case 306:
		vm.approach(210, 336, 0);
		if (action == 305 || !vm.flag(kSawBreaker))
			vm.say(5, vm.flag(kSawBreaker));
		vm.setFlag(kSawBreaker);
		if (action == 306)
			vm.goTo(3170);
		break;
	case 307: vm.say(7, vm.randomVariant(2)); break;
	case 308:
		if (!vm.flag(kTriedBigBottle)) {
			vm.say(7);
			vm.say(8);
			vm.say(8, 1);
			vm.setFlag(kTriedBigBottle);
		} else {
			vm.say(8, 2);
			vm.say(8, 3);
		}
		break;
	case 309:
		vm.approach(623, 290, 7);
		vm.say(9, vm.flag(kSawStore));
		vm.setFlag(kSawStore);
		break;
	case 310: searchStoreroom(vm); break;
	case 311:
		vm.say(11);
		vm.say(11, 1);
		break;
	case 312: vm.say(12, vm.randomVariant(2)); break;
	case 313: case 314:
		if (action == 314)
			vm.approach(757, 274, 0);
		if (action == 313 || !vm.flag(kSawBarrels))
			vm.say(13, vm.flag(kSawBarrels) ? vm.randomVariant(2) : action == 314);
		vm.setFlag(kSawBarrels);
		if (action == 314)
			vm.say(14);
		break;
	case 315:
		vm.say(15, vm.flag(kSawBoards));
		vm.setFlag(kSawBoards);
		break;
	case 316:
		if (!vm.flag(kTriedBoards)) {
			vm.say(16);
			vm.approach(305, 324, 0);
			vm.reach(4, 0, 200);
			vm.say(16, 1);
			vm.setFlag(kTriedBoards);
		} else {
			vm.say(16, 1 + vm.randomVariant(2));
		}
		break;
	case 317: vm.say(17); break;
	case 321: vm.sayGlobal(150, 1); break;
	case 322: vm.sayGlobal(25); break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene3120 = {
	kBasement, 1024, 600, 37, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0, performAction
};

void RunawayEngine::enterBasement(uint entry) {
	if (entry == 3123) {
		_position = Common::Point(640, 284);
		_facing = 4;
		say(0, 2);
		approach(315, 332, 5);
		say(0, 3);
		animate(6, 0, 130);
		goTo(3250);
		return;
	}
	if (entry == 3122) {
		_position = Common::Point(210, 336);
		_facing = 0;
		return;
	}
	_position = Common::Point(315, 332);
	_facing = 5;
	animate(10, 0, 132);
	setPosition(315, 332, 5);
	if (!flag(kVisitedBasement)) {
		delay(1000);
		moveHead(RunawayHeadMovement::kUp, 1);
		approach(315, 332, 3);
		say(0);
		if (_restoredContent)
			say(0, 1);
		setFlag(kVisitedBasement);
	}
}

void RunawayEngine::drawBasement() {
	const uint bank = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	static const byte switches[] = {kBroncoPower, kRestaurantPower, kPhotoPower, kHousePower, kShopPower};
	for (uint i = 0; i < ARRAYSIZE(switches); ++i)
		drawGraphic(22 + i * 2 + ((breakers() & switches[i]) != 0));
	const bool lamp = bank == 16 || bank == 18;
	if (lamp)
		drawGraphic(bank, frame);
	else
		drawGraphic(16, flag(kLampOn) ? 30 : 0);
	const bool lit = lamp && frame >= 17 ? bank == 16 : flag(kLampOn);
	drawGraphic(lit ? 35 : 33, _roomTime / 60);
	if (lamp) {
		drawGraphic(bank == 16 ? 14 : 20, MIN<uint>(29, frame));
	} else if (bank == 6 || bank == 10) {
		drawGraphic(bank, frame);
		drawGraphic(bank + 2, frame);
	} else {
		drawBrian();
	}
	drawGraphic(4);
	if (!bank || bank == kReachAnimation) {
		if (_position.y < 290 || (_position.y < 390 && _position.x < 670))
			drawGraphic(5);
		if (walkZone(_position) == 9)
			drawGraphic(32);
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
