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

#include "common/system.h"

namespace Hollywood {
namespace Runaway2 {

namespace {

enum CampEvent {
	kReturnedWithOrders = 1,
	kTriedLeavingPost = 2,
	kUsedNotebook = 4
};

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"TANKS", {0, 0}, {383, 414}, 301, 302, 0, 0, 1, 2, nullptr},
	{"BOXES", {0, 0}, {1150, 440}, 303, 304, 0, 0, 1, 2, nullptr},
	{"HELMET", {0, 0}, {1150, 440}, 305, 306, 0, 0, 1, 2, nullptr},
	{"TELEPHONE", {0, 0}, {790, 480}, 307, 308, 0, 0, 1, 2, nullptr},
	{"MUG WITH PENS", {0, 0}, {920, 500}, 309, 310, 0, 0, 1, 2, nullptr},
	{"NOTEBOOK", {831, 535}, {864, 500}, 311, 312, 0, 0, 1, 2, "WRITE ON THE #"},
	{"THERMOS", {0, 0}, {1150, 440}, 313, 314, 0, 0, 1, 2, nullptr},
	{"SIGN", {0, 0}, {750, 410}, 315, 316, 0, 0, 1, 2, nullptr},
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"TENT ENTRANCE", {375, 312}, {221, 352}, 319, 320, 0, 0, 1, 4, "ENTER THE TENT"},
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"REST OF THE CAMP", {0, 0}, {1366, 599}, 322, 323, 0, 0, 4, 4, "TAKE A STROLL THROUGH THE CAMP"}
};

const ItemAction kItems[] = {
	{kLittleDemon, 1, 326, "RELEASE # AMONG THE @"},
	{kMetalDetector, 2, 327, nullptr},
	{kButter, 4, 329, "STICK @ WITH #"},
	{kTalc, 4, 330, "DUST # OVER THE @"},
	{kCoordinates, 6, 332, "RETURN # TO @"},
	{kAolani, 7, 333, "REVIVE # USING COFFEE"},
	{kLittleDemon, 10, 325, "RELEASE # IN THE COLONEL'S TENT"}
};

const Response kResponses[] = {
	{326, 24}, {327, 25}, {329, 27}
};

const Topic kTopics[] = {
	{0, 0, 255, 0, 0, true, true},
	{0, 1, 255, 2, 2, false, true},
	{0, 2, 255, 4, 4, false, true},
	{0, 3, 255, 5, 5, true, true},
	{0, 4, 255, 6, 6, true, true},
	{0, 5, 255, 7, 7, false, true},
	{0, 6, 255, 8, 8, true, false}
};

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301: vm.say(1, vm.flag(kSawBarrels) ? vm.randomVariant(2) : 0); break;
	case 302: vm.say(2); break;
	case 303: vm.say(3, vm.randomVariant(2)); break;
	case 304: vm.say(4, vm.randomVariant(2)); break;
	case 305: vm.say(5, vm.randomVariant(2)); break;
	case 306:
		if (vm.randomVariant(2))
			vm.say(6, vm.restoredContentEnabled() ? vm.randomVariant(2) : 0);
		else
			vm.say(4);
		break;
	case 307: vm.say(7, vm.randomVariant(2)); break;
	case 308: vm.say(8, vm.randomVariant(2)); break;
	case 309: vm.say(9, vm.randomVariant(2)); break;
	case 310: vm.say(10); break;
	case 311:
		if (vm.flag(kWroteOrders) || vm.flag(kOrderedSearch))
			vm.say(11, 1 + vm.randomVariant(2));
		else
			vm.say(11, vm.flag(kReadNotebook));
		vm.setFlag(kReadNotebook);
		break;
	case 312:
		if (vm.flag(kOrderedSearch)) {
			vm.say(12, 2);
			break;
		}
		vm.say(12, (vm.flag(kCampEvents) & kUsedNotebook) != 0);
		vm.setFlag(kCampEvents, vm.flag(kCampEvents) | kUsedNotebook);
		vm.converse();
		break;
	case 313: vm.say(13, vm.randomVariant(2)); break;
	case 314: vm.say(14); break;
	case 315: vm.say(15, vm.randomVariant(2)); break;
	case 316: vm.say(16); break;
	case 319: vm.say(17, vm.flag(kMetColonel) ? 1 + vm.randomVariant(2) : 0); break;
	case 320: vm.say(18, vm.randomVariant(2)); break;
	case 321:
		if (!(vm.flag(kCampEvents) & kTriedLeavingPost)) {
			vm.say(21);
			vm.say(21, 1);
			vm.setFlag(kCampEvents, vm.flag(kCampEvents) | kTriedLeavingPost);
		} else if (vm.randomVariant(100) < 80) {
			vm.say(21, vm.randomVariant(4));
		} else {
			vm.sayGlobal(14, vm.randomVariant(3));
		}
		break;
	case 322:
		vm.say(19);
		vm.approach(vm.position().x, vm.position().y, 5);
		vm.say(19, 1);
		vm.approach(vm.position().x, vm.position().y, 3);
		vm.say(19, 2);
		vm.say(19, 3);
		break;
	case 323: vm.say(20, vm.randomVariant(2)); break;
	case 325: vm.say(21, 1); break;
	case 330:
		vm.say(28);
		vm.say(28, 1);
		break;
	case 332:
		if (vm.randomVariant(2))
			vm.sayGlobal(11, 3);
		else
			vm.sayGlobal(31);
		break;
	case 333:
		if (vm.flag(kAskedHut))
			vm.say(31);
		else
			vm.sayGlobal(2);
		break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene3190 = {
	kMilitaryCamp, 1468, 700, 14, {0, 0, 344, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics), performAction
};

void RunawayEngine::enterMilitaryCamp(uint entry) {
	// Leslie reports each order on the visit after Brian writes it.
	if (flag(kWroteOrders) == 1)
		setFlag(kWroteOrders, 2);
	if (flag(kOrderedSearch) == 1)
		setFlag(kOrderedSearch, 2);
	_roomTimer = (25 + randomVariant(10)) * 1000;
	_campPhoneCaption = randomVariant(2);
	setFlag(kVisitedCamp, entry == 3191);
	_position = Common::Point(790, 555);
	_facing = 1;
	if (entry == 3191)
		return;

	_position = Common::Point(1467, 699);
	_facing = 7;
	if (!flag(kMetColonel)) {
		animate(6, 38, 76, true);
		reply(0, 0, 26);
		effect(174 + randomVariant(5));
		delay(1000);
		reply(0, 1, 37);
		animate(6, 201, 206);
		reply(0, 2, 37);
		effect(174 + randomVariant(5));
		delay(1000);
		animate(6, 205, 201);
		reply(0, 3, 37);
		startWalk(790, 555, 1);
		effect(174 + randomVariant(5));
		delay(1000);
		animate(6, 11, 20);
		reply(0, 5, 37);
		effect(174 + randomVariant(5));
		animate(6, 38, 76);
		reply(0, 6, 37);
		effect(174 + randomVariant(5));
		animate(6, 38, 76);
		waitForWalk();
		animate(6, 77, 106);
		reply(0, 7, 37);
		say(0, 8);
		reply(0, 9, 37);
		animate(6, 149, 200);
		reply(0, 10, 37);
		reply(0, 11, 36);
		reply(0, 12, 37);
		reply(0, 13, 36);
		reply(0, 14, 37);
		reply(0, 15, 36);
		reply(0, 16, 36);
	} else {
		// On later visits Leslie can already be away from the telephone.
		if (randomVariant(100) < 70) {
			animate(6, 38, 76, true);
			reply(0, 22, 26);
			animate(6, 201, 206);
			reply(0, 23 + randomVariant(2), 37);
			const uint voice = randomVariant(5);
			effect(174 + voice);
			delay(1000);
			animate(6, 205, 201);
			reply(0, 3, 37);
			startWalk(790, 555, 1);
			delay(500);
			const uint gesture = randomVariant(100);
			if (gesture < 30) {
				animate(6, 11, 20);
			} else if (gesture < 60) {
				animate(6, 21, 37);
			} else {
				effect(174 + (voice + 1 + randomVariant(4)) % 5);
				delay(1000);
				reply(0, gesture < 80 ? 4 : 5, 37);
			}
			const uint answer = randomVariant(100);
			reply(0, answer < 35 ? 6 : answer < 70 ? 25 : 26, 37);
			animate(6, 38, 76);
			waitForWalk();
			animate(6, 77, 106);
		} else {
			_npcFrame = 110;
			reply(0, 22, 26);
			delay(500);
			startWalk(790, 555, 1);
			animate(6, 111, 129);
			waitForWalk();
			animate(6, 130, 138);
		}
		reply(0, 27 + randomVariant(3), 37);
		reply(0, 30, 37);
		animate(6, 149, 200);
		reply(0, 31, 37);
		reply(0, 32 + randomVariant(4), 36);
		reply(0, 36, 37);
		reply(0, 37, 36);
	}
	changeFlag(kVisitedCamp);
}

void RunawayEngine::leaveMilitaryCamp() {
	approach(_position.x, _position.y, 7);
	if (!flag(kMetColonel)) {
		reply(0, 17, 37);
		reply(0, 18, 37);
		reply(0, 19, 36);
		reply(0, 20, 37);
		reply(0, 21, 36);
	} else {
		if (flag(kWroteOrders) == 2 && !(flag(kCampEvents) & kReturnedWithOrders)) {
			reply(0, 38, 37);
			reply(0, 39, 36);
			changeFlag(kCampEvents, flag(kCampEvents) | kReturnedWithOrders);
		}
		if (flag(kOrderedSearch) == 2 && !has(kCoordinates)) {
			reply(0, 40, 37);
			approach(_position.x, _position.y, 4);
			say(0, 41);
			startWalk(831, 535, 1);
			reply(0, 42, 36);
			waitForWalk();
			animate(12, 0, 101);
			receive(kCoordinates, 0, 45);
			animate(12, 102, 127);
			setPosition(831, 535, 1);
		}
	}
	reply(0, 43, 36);
	reply(0, 44, 37);
	say(0, 46);
	approach(375, 312, 0xff, false);
	goTo(3010);
}

void RunawayEngine::drawMilitaryCamp() {
	const uint bank = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	uint soldier = bank == 10 || bank == 12 ? 218 : 217;
	if (_animation == 6) {
		soldier = frame;
	} else if (!flag(kVisitedCamp) && _npcFrame != 217) {
		soldier = _npcFrame;
		if (_npcSpeaking && _speechIndex >= 0 && _speechColor == 37)
			soldier += _audio.mouth(_system->getMillis() - _speechStart);
	}
	drawGraphic(6, soldier);
	if (bank == 10 || bank == 12)
		drawGraphic(bank, frame);
	else
		drawBrian();
	drawGraphic(4);
	if (_position.y < 385)
		drawGraphic(5);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
