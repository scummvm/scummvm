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
	{"STATUE'S MOUTH", {525, 467}, {329, 271}, 301, 302, 0, 1, 4, 4, "LEAVE THE STATUE"},
	{"GALLERY", {1446, 336}, {1461, 326}, 303, 304, 0, 0, 4, 4, "CROSS THE GALLERY"},
	{"HAT", {416, 497}, {342, 438}, 305, 306, 0, 1, 1, 2, nullptr},
	{"WHIP", {282, 555}, {248, 528}, 307, 308, 1, 1, 1, 2, nullptr},
	{"LEATHER BAG", {316, 549}, {316, 516}, 309, 310, 1, 1, 1, 2, "OPEN #"},
	{"LARGE BALL OF STONE", {}, {318, 496}, 311, 312, 0, 0, 1, 2, "MOVE LARGE BALL"},
	{"LEGS", {}, {415, 496}, 313, 314, 0, 0, 1, 2, "GET LEG"},
	{"ARM", {}, {248, 528}, 315, 316, 0, 0, 1, 2, nullptr},
};

const ItemAction kItems[] = {
	{kWhip, 7, 318, "KILL OFF THE POOR WRETCH WITH THE WHIP"},
	{kWhip, 8, 318, "KILL OFF THE POOR WRETCH WITH THE WHIP"},
	{kStenchazol, 8, 319, "RETURN SNAKE REPELLENT TO THE POOR WRETCH"},
	{kAdelina, 3, 320, "LEAVE SPIDER UNDER THE HAT"},
	{kStrongBag, 3, 317, "PUT THE HAT IN THE BAG"},
};

void liftHat(RunawayEngine &vm) {
	if (vm.flag(kCaughtSpider)) {
		vm.say(6, vm.flag(kTriedHat) ? 8 + vm.randomVariant(2) : 8);
		vm.setFlag(kTriedHat);
		return;
	}
	if (!vm.flag(kLiftedHat)) {
		vm.say(6);
		vm.animate(19, 1, 18);
		vm.animate(19, 19, 45, true);
		vm.say(6, 1);
		vm.setPosition(416, 497, 7);
		vm.say(6, 2);
		vm.say(6, vm.flag(kVisitedColiseum) ? 4 : 3);
		vm.setFlag(kLiftedHat);
	} else if (vm.flag(kVisitedColiseum)) {
		if (!vm.flag(kTriedSpider)) {
			vm.say(6, 6);
			vm.say(6, 7);
			vm.setFlag(kTriedSpider);
		} else {
			vm.say(6, 6 + vm.randomVariant(2));
		}
	} else if (!vm.flag(kTriedHat) || vm.randomVariant(2)) {
		vm.say(6, 5);
		vm.setFlag(kTriedHat);
	} else {
		vm.sayGlobal(11);
	}
}

void catchSpider(RunawayEngine &vm) {
	if (!vm.flag(kLiftedHat) || vm.flag(kCaughtSpider)) {
		vm.say(17);
		return;
	}
	vm.say(17, 1);
	if (!vm.flag(kVisitedColiseum)) {
		vm.say(17, 2);
		return;
	}
	vm.approach(416, 497, 7);
	vm.say(17, 3);
	vm.animate(21, 1, 30);
	vm.queueTake(kStrongBag);
	vm.receive(kAdelina, 17, 4);
	vm.animate(21, 31, 36);
	vm.changeFlag(kCaughtSpider);
	vm.changeFlag(kTriedHat, 0);
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 26: vm.sayGlobal(21, vm.randomVariant(2)); break;
	case 301:
		vm.say(1, vm.flag(kRaisedCatwalk));
		break;
	case 302:
		vm.animate(15, 0, 68);
		vm.goTo(vm.flag(kRaisedCatwalk) ? 7043 : 7042);
		break;
	case 303:
		vm.say(3, vm.flag(kVisitedGallery));
		break;
	case 304:
		if (!vm.flag(kVisitedGallery)) {
			vm.say(4);
			vm.approach(1446, 336, 1);
		}
		if (!vm.skippingExit()) {
			vm.say(4, vm.flag(kVisitedGallery) ? 3 + vm.randomVariant(2) : 1);
			vm.animate(25, 1, 49);
			vm.panTo(892, 0, 1740);
		}
		if (!vm.flag(kVisitedGallery))
			vm.say(4, 2);
		vm.setFlag(kVisitedGallery);
		vm.goTo(7080);
		break;
	case 305:
		vm.say(5, vm.flag(kCaughtSpider) ? 2 : vm.flag(kLiftedHat));
		break;
	case 306:
		liftHat(vm);
		break;
	case 307:
		vm.say(7, vm.flag(kSawWhip) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawWhip);
		break;
	case 308:
		vm.say(8);
		vm.reach(4, 0);
		vm.changeFlag(kTookWhip);
		if (vm.restoredContentEnabled())
			vm.say(8, 1);
		vm.receive(kWhip, 8, 2);
		break;
	case 309:
		if (vm.flag(kTookStenchazol) && vm.randomVariant(2))
			vm.sayGlobal(19);
		else
			vm.say(9);
		vm.setFlag(kSawLeatherBag);
		break;
	case 310:
		if (vm.flag(kTookStenchazol)) {
			if (vm.randomVariant(10) < 3) {
				vm.say(10, 3);
				vm.animate(13, 1, 24);
				vm.sayGlobal(19);
				vm.animate(13, 45, 62);
			} else {
				vm.sayGlobal(19);
			}
		} else {
			if (!vm.flag(kSawLeatherBag))
				vm.say(9);
			vm.say(10);
			vm.animate(13, 1, 24);
			vm.say(10, 1);
			vm.delay(1000);
			vm.receive(kStenchazol, 10, 2);
			vm.animate(13, 45, 62);
			vm.setFlag(kTookStenchazol);
		}
		break;
	case 311: case 313: case 314: case 315:
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 312:
		switch (vm.flag(kTriedBoulder) ? vm.randomVariant(4) : 1) {
		case 0: vm.sayGlobal(12); break;
		case 1: vm.sayGlobal(6, vm.randomVariant(2)); break;
		case 2: vm.sayGlobal(5); break;
		case 3: vm.say(12); break;
		}
		vm.setFlag(kTriedBoulder);
		break;
	case 316:
		vm.say(16, vm.flag(kSawArm));
		break;
	case 317:
		catchSpider(vm);
		break;
	case 318: case 319:
		vm.say(action - 300);
		break;
	case 320:
		vm.sayGlobal(21, vm.restoredContentEnabled() ? 2 + vm.randomVariant(2) : 3);
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene7070 = {
	kStatueMouth, 2616, 600, 30, {0, 0, 544, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0, performAction
};

void RunawayEngine::enterStatueMouth(uint entry) {
	if (entry == 7071) {
		_position = Common::Point(1471, 326);
		_facing = 5;
		approach(1446, 336, 5);
		return;
	}
	setPosition(525, 467, 3);
	if (!flag(kEnteredMouth)) {
		animate(28, 0, 52);
		say(0);
		animate(28, 63, 68);
		animate(23, 3, 49);
		approach(525, 467, 5);
		say(0, 1);
		approach(457, 512, 7);
		say(0, 2);
		approach(457, 512, 4);
		say(0, 3);
		setFlag(kEnteredMouth);
	} else {
		animate(23, 0, 49);
	}
}

void RunawayEngine::drawStatueMouth() {
	const uint anim = _animation ? _animation : _heldAnimation;
	if (flag(kTookWhip))
		drawGraphic(12);
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const bool lifted = (anim == 19 && frame >= 13 && frame <= 23) ||
			(anim == 21 && frame >= 19 && frame <= 30);
	drawGraphic(17, lifted);
	drawActor();
	const byte zone = walkZone(_position);
	if (zone == 2)
		drawGraphic(9);
	if (zone == 4)
		drawGraphic(11);
	if (_position.x > 1145)
		drawGraphic(10);
	if (_position.x > 1450)
		drawGraphic(27);
	drawGraphic(4, 0, (57 - _camera.x) * 2);
	drawGraphic(5, 0, 300 - _camera.x);
	drawGraphic(6, 0, (300 - _camera.x) * 2);
	drawGraphic(_heldAnimation == 25 ? 8 : 7, 0, (544 - _camera.x) * 2);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
