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
	{"GALLERY", {}, {512, 599}, 301, 302, 0, 0, 4, 4, "RETURN TO THE STATUE'S MOUTH"},
	{"GALLERY", {}, {512, 599}, 301, 302, 0, 0, 4, 4, "RETURN TO THE STATUE'S MOUTH"},
	{"OPENING", {}, {512, 0}, 303, 304, 0, 0, 4, 4, "LOOK THROUGH THE OPENING"},
	{"OPENING", {}, {512, 0}, 303, 304, 0, 0, 4, 4, "LOOK THROUGH THE OPENING"},
};

const ItemAction kItems[] = {
	{kAdelina, 3, 306, "THROW ADELINA THROUGH THE SLOT"},
	{kAdelina, 4, 306, "THROW ADELINA THROUGH THE SLOT"},
	{kNoItem, 3, 305, "THROW # THROUGH THE OPENING"},
	{kCatalyzingGlove, 4, 1, nullptr},
	{kMarbles, 4, 1, "THROW # THROUGH THE OPENING"},
	{kSocketCam, 4, 1, "THROW # THROUGH THE OPENING"},
	{kWorkGlove, 4, 1, "THROW # THROUGH THE OPENING"},
	{kNoItem, 4, 305, "THROW # THROUGH THE OPENING"},
};

void lookThroughOpening(RunawayEngine &vm) {
	if (!vm.skippingExit()) {
		vm.animate(16, 1, 17);
		vm.delay(180);
	}
}

void swapSpider(RunawayEngine &vm) {
	vm.sayGlobal(230, 3);
	vm.animate(14, 1, 49);
	vm.sayGlobal(231);
	vm.delay(4000);
	vm.replyGlobal(231, 1, 34);
	vm.queueTake(kAdelina);
	vm.animate(14, 50, 112, true);
	vm.replyGlobal(231, 2, 28);
	vm.replyGlobal(231, 3, 28);
	vm.replyGlobal(231, 4, 17);
	vm.replyGlobal(231, 5, 28);
	vm.sayGlobal(231, 7);
	vm.animate(14, 112, 137);
	vm.animate(8, 15, 30);
	vm.movie(51);
	vm.animate(10, 0, 27);
	vm.setPosition(470, 485, 4);
	vm.give(kStrongBag);
	vm.changeFlag(kSwappedSpider);
	vm.changeFlag(kRaisedCatwalk);
	vm.showItem(kWorkGlove);
	vm.sayGlobal(231, 8);
	vm.hideItem();
	vm.sayGlobal(230, 4);
	vm.approach(470, 485, 0);
	vm.sayGlobal(230, 5);
	lookThroughOpening(vm);
	vm.goTo(7012);
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301:
		vm.say(1);
		break;
	case 302:
		vm.animate(6, 1, 51);
		vm.goTo(7071);
		break;
	case 303:
		if (vm.flag(kVisitedColiseum))
			vm.say(3, 1 + vm.randomVariant(2));
		else
			vm.say(3, vm.flag(kSawOpening) ? 2 * vm.randomVariant(2) : 0);
		vm.setFlag(kSawOpening);
		break;
	case 304:
		lookThroughOpening(vm);
		vm.goTo(7010);
		break;
	case 306:
		if (!vm.flag(kSawCrate)) {
			vm.sayGlobal(230);
		} else if (vm.flag(kDroveOffSoldiers) == 2) {
			swapSpider(vm);
		} else {
			vm.sayGlobal(230, vm.flag(kNeedDistraction) ? 2 : 1);
			vm.setFlag(kNeedDistraction);
		}
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene7080 = {
	kOpening, 1024, 600, 18, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0, performAction
};

void RunawayEngine::enterOpening(uint entry) {
	setPosition(470, 485, 0);
	if (entry >= 7081 && entry <= 7084) {
		animate(16, 17, 31);
		if (entry != 7083)
			approach(470, 485, 4);
	}
	switch (entry) {
	case 7080:
		if (!flag(kVisitedOpening)) {
			animate(4, 0, 0);
			say(0);
		}
		animate(4, 1, 65);
		setPosition(470, 485, 0);
		if (!flag(kVisitedOpening)) {
			reply(0, 1, 36);
			say(0, 2);
			lookThroughOpening(*this);
			setFlag(kVisitedOpening);
			goTo(7011);
		}
		break;
	case 7082:
		animate(12, 1, 1);
		animate(12, 1, 15);
		say(4, 25);
		animate(12, 15, 53);
		for (uint i = 0; i < 4; ++i)
			animate(12, 54, 74);
		animate(12, 54, 88);
		say(4, 26);
		animate(12, 99, 104);
		say(4, 27);
		animate(12, 115, 130);
		setPosition(470, 485, 4);
		say(4, 28);
		reply(4, 29, 36);
		startWalk(470, 485, 0);
		reply(4, 30, 28);
		waitForWalk();
		lookThroughOpening(*this);
		goTo(7010);
		break;
	case 7083:
		swapSpider(*this);
		break;
	case 7084:
		sayGlobal(232, 9);
		break;
	case 7085:
		animate(8, 9, 9);
		say(8);
		animate(8, 10, 30);
		movie(52);
		animate(10, 0, 27);
		setPosition(470, 485, 4);
		receive(kWalkieTalkie, 8, 1);
		setFlag(kTookRadio);
		break;
	}
}

void RunawayEngine::drawOpening() {
	drawActor();
}

} // End of namespace Runaway2
} // End of namespace Hollywood
