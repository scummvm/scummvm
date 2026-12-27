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
	{"ROOM", {160, 346}, {210, 335}, 301, 302, 0, 3, 4, 4, "GO INTO THE #"},
	{"BACK EXIT", {405, 289}, {370, 280}, 303, 304, 0, 0, 4, 4, "GO TO #"},
	{"STAIRS", {811, 351}, {795, 345}, 305, 306, 0, 3, 4, 4, "GO OUTSIDE"},
	{"STATUE", {622, 500}, {500, 435}, 307, 308, 1, -1, 1, 2, "MOVE #"},
	{"SYMBOL", {}, {375, 330}, 309, 310, 0, 0, 1, 2, "TOUCH #"},
	{"SYMBOLS", {}, {295, 330}, 311, 312, 0, 0, 1, 2, "TOUCH #"},
	{"SYMBOLS", {}, {900, 405}, 311, 312, 0, 0, 1, 2, "TOUCH #"},
};

const ItemAction kItems[] = {
	{kSunglasses, 4, 322, "PUT SUNGLASSES ON @"},
	{kDuctTape, 4, 320, "TIE @ WITH #"},
	{kWhip, 4, 321, "SPANK @"},
	{kStenchazol, 2, 323, nullptr},
};

void backExit(RunawayEngine &vm) {
	if (vm.flag(kDroveOffSoldiers) == 2) {
		vm.say(4, 25);
		return;
	}
	const bool met = vm.flag(kMetSoldiers);
	vm.say(4, met ? 18 + vm.randomVariant(2) : 0);
	vm.approach(405, 289, 0xff, false);
	if (!met) {
		vm.say(4, 11);
		vm.effect(45);
		vm.say(4, 12);
		vm.reply(4, 1, 34);
		vm.effect(47);
		vm.reply(4, 2, 17);
		vm.say(4, 3);
		vm.reply(4, 4, 43);
		vm.reply(4, 5, 17);
		vm.say(4, 6);
		vm.reply(4, 7, 17);
		vm.say(4, 8);
		vm.effect(46);
		vm.reply(4, 9, 34);
		vm.setFlag(kMetSoldiers);
	} else {
		vm.delay(220);
		vm.effect(45);
		vm.effect(47);
		if (vm.randomVariant(2)) {
			vm.reply(4, 20, 34);
			vm.reply(4, 21, 17);
			vm.say(4, 8);
		} else {
			vm.reply(4, 22, 17);
			vm.reply(4, 23, 34);
			vm.say(4, 24);
		}
		vm.effect(46, true);
	}
	vm.approach(377, 350, 4);
	if (!met)
		vm.say(4, 10);
}

void distractSoldiers(RunawayEngine &vm) {
	if (!vm.flag(kNeedDistraction)) {
		vm.sayGlobal(25);
		return;
	}
	const bool tried = vm.flag(kDroveOffSoldiers);
	vm.say(23, tried && vm.flag(kOpenedStenchazol) ? 8 : 0);
	vm.approach(405, 289, 0xff, false);
	if (!vm.flag(kOpenedStenchazol)) {
		vm.say(23, 1);
		vm.say(23, 2);
		vm.approach(377, 350, 4);
		vm.say(23, 3);
		vm.setFlag(kDroveOffSoldiers);
		return;
	}
	vm.effect(45, true);
	if (!tried)
		vm.say(23, 1);
	vm.effect(49, true);
	vm.queueTake(kStenchazol);
	vm.effect(48, true);
	vm.effect(46, true);
	vm.approach(377, 350, 4);
	vm.say(23, 4);
	vm.reply(23, 5, 34);
	vm.reply(23, 6, 17);
	vm.say(23, 7);
	vm.setFlag(kDroveOffSoldiers, 2);
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301: case 305: case 321: case 322:
		vm.say(action - 300);
		break;
	case 302:
		vm.goTo(7021);
		break;
	case 303:
		vm.say(3, !vm.flag(kMetSoldiers) ? 0 : vm.flag(kVisitedColiseum) ? 1 + vm.randomVariant(2) : 1);
		break;
	case 304:
		backExit(vm);
		break;
	case 306:
		if (!vm.flag(kMetOConnor)) {
			vm.say(6);
			vm.approach(811, 351, 0xff, false);
		}
		vm.goTo(7031);
		break;
	case 307:
		vm.say(7, vm.flag(kSawGod) ? 1 + vm.randomVariant(2) : 0);
		vm.setFlag(kSawGod);
		break;
	case 308:
		if (!vm.flag(kSawGod)) {
			vm.approach(622, 500, 7);
			vm.say(8);
			vm.say(7);
			vm.setFlag(kSawGod);
		} else if (vm.flag(kTriedGod) < 3) {
			vm.say(8, 1 + vm.randomVariant(3));
			vm.setFlag(kTriedGod, vm.flag(kTriedGod) + 1);
		} else {
			vm.approach(vm.position().x, vm.position().y, 4);
			vm.say(8, 4);
			vm.approach(622, 500, 7);
			vm.animate(9, 0, 15);
			vm.say(8, 5 + vm.randomVariant(3));
			vm.animate(9, 25, 40);
			vm.approach(622, 500, 4);
			if (vm.randomVariant(100) < 66)
				vm.say(8, 8 + vm.randomVariant(2));
			else
				vm.sayGlobal(27);
			vm.setFlag(kTriedGod, 0);
		}
		break;
	case 310: {
		const uint choice = vm.randomVariant(100);
		if (choice < 66)
			vm.say(10, choice < 33 ? 0 : 1);
		else
			vm.sayGlobal(6, vm.randomVariant(2));
		break;
	}
	case 309: case 311:
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 312: {
		const uint variant = vm.templeActions().symbols;
		vm.say(12, variant);
		if (variant == 2) {
			vm.approach(vm.position().x, vm.position().y, 4);
			vm.say(12, 3);
		}
		vm.setFlag(kReadSymbols);
		vm.templeActions().symbols = vm.randomVariant(3);
		break;
	}
	case 320:
		vm.say(20);
		vm.approach(vm.position().x, vm.position().y, 4);
		vm.say(20, 1);
		break;
	case 323:
		distractSoldiers(vm);
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene7050 = {
	kCrypt, 1024, 600, 11, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0, performAction
};

void RunawayEngine::enterCrypt(uint entry) {
	if (entry == 7050) {
		setPosition(750, 398, 5);
		return;
	}
	if (entry == 7051) {
		_position = Common::Point(811, 351);
		_facing = 5;
		approach(735, 415, 5);
	} else {
		_position = Common::Point(160, 346);
		_facing = 3;
		if (!flag(kVisitedCrypt)) {
			approach(290, 375, 3);
			reply(0, 0, 34);
			say(0, 1);
			approach(370, 320, 0);
			static const byte colors[] = {34, 17, 43, 34, 17, 43, 34};
			for (uint i = 0; i < ARRAYSIZE(colors); ++i)
				reply(0, i + 2, colors[i]);
			delay(2000);
			reply(0, 9, 17);
			approach(370, 320, 4);
			say(0, 11);
			setFlag(kVisitedCrypt);
			return;
		}
		approach(340, 385, 3);
		if (flag(kVisitedColiseum) && flag(kVisitedCrypt) < 2) {
			startBackgroundDialogue(70500200, 34, 7, 17);
			setFlag(kVisitedCrypt, 2);
			return;
		}
	}
	if (flag(kDroveOffSoldiers) == 2 && flag(kVisitedCrypt) < 3) {
		delay(500);
		if (entry == 7051)
			approach(735, 415, 7);
		else
			approach(340, 385, 0);
		say(0, 10);
		setFlag(kVisitedCrypt, 3);
	}
}

void RunawayEngine::talkBehindExit() {
	// The guards share a shuffled set of exchanges with the coliseum.
	if (!_guardTopics) {
		_guardTopics = 0x1ff;
		if (!flag(kVisitedColiseum))
			_guardTopics &= ~(1 << 6);
	}
	uint topic;
	do {
		topic = randomVariant(9);
	} while (!(_guardTopics & (1 << topic)));
	_guardTopics &= ~(1 << topic);
	startBackgroundDialogue(22100 + topic * 100, 34, 2, 17);
}

void RunawayEngine::drawCrypt() {
	drawActor();
	const byte zone = walkZone(_position);
	if (zone == 10)
		drawGraphic(7);
	else if (zone == 7)
		drawGraphic(6);
	else if (zone == 1)
		drawGraphic(8);
	if (_position.y < 450)
		drawGraphic(5);
	drawGraphic(4);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
