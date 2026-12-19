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

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"EXIT", {774, 433}, {1200, 600}, 301, 302, 0, 1, 4, 4, nullptr},
	{"GUY WHO RESEMBLES A MONK", {479, 396}, {400, 360}, 303, 304, 0, -1, 1, 3, nullptr},
	{"CABLE", {860, 371}, {920, 385}, 305, 306, 0, 0, 1, 2, "PULL #"},
	{"END OF THE CABLE", {774, 433}, {920, 385}, 307, 308, 0, 0, 1, 2, "PULL #"},
	{"CHALKBOARD", {0, 0}, {920, 550}, 311, 312, 0, 0, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kChalkboard, 2, 309, nullptr},
	{kCigarHolder, 2, 313, nullptr},
	{kChalk, 2, 310, nullptr},
	{kTalc, 2, 314, nullptr},
	{kButter, 3, 315, nullptr},
	{kButter, 4, 315, nullptr}
};

const Topic kTopics[] = {
	{0, 0, 10, 12, 2, true, true},
	{0, 1, 0, 13, 2, true, true},
	{0, 2, 11, 14, 3, true, true},
	{0, 3, 255, 16, 1, true, false},
	{10, 0, 10, 18, 2, true, true},
	{10, 1, 10, 19, 2, true, true},
	{10, 2, 0, 20, 1, true, false},
	{11, 0, 11, 21, 3, true, true},
	{11, 1, 11, 22, 3, true, true},
	{11, 2, 11, 24, 2, true, true},
	{11, 3, 11, 26, 4, true, true},
	{11, 4, 0, 28, 1, true, false},
	{20, 0, 20, 38, 39, true, true},
	{20, 1, 30, 40, 41, true, true},
	{20, 2, 20, 42, 43, true, true},
	{20, 3, 31, 46, 47, true, true},
	{20, 4, 255, 48, 49, true, false},
	{30, 0, 30, 50, 51, true, true},
	{30, 1, 30, 52, 53, true, true},
	{30, 2, 20, 54, 0, true, false},
	{31, 0, 255, 55, 69, true, true},
	{31, 1, 255, 57, 69, true, true},
	{31, 2, 255, 59, 69, true, false},
	{40, 0, 40, 75, 75, false, true},
	{40, 1, 40, 77, 77, true, true},
	{40, 2, 50, 79, 79, true, true},
	{40, 3, 40, 80, 80, true, true},
	{40, 4, 255, 82, 82, true, false},
	{50, 0, 50, 84, 84, true, true},
	{50, 1, 50, 85, 85, true, true},
	{50, 2, 50, 86, 86, true, true},
	{50, 3, 40, 87, 87, true, false},
	{51, 0, 51, 88, 88, true, true},
	{51, 1, 255, 89, 89, false, true},
	{52, 0, 52, 91, 91, true, true},
	{52, 1, 52, 93, 93, true, true},
	{52, 2, 52, 95, 95, true, true},
	{52, 3, 52, 97, 97, true, true},
	{52, 4, 40, 99, 99, true, false}
};

void writeOnChalkboard(RunawayEngine &vm, uint line) {
	vm.animate(9, 229, 274);
	vm.animate(9, 275, 288);
	vm.reply(80, line, 29);
	vm.animate(9, 289, 313);
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301: vm.say(1, vm.randomVariant(2)); break;
	case 302:
		vm.animate(7, 0, 40);
		vm.goTo(3157);
		break;
	case 303:
		if (vm.flag(kBroncoFixed)) {
			vm.say(3, 3 + vm.randomVariant(2));
		} else if (vm.flag(kIdentifiedMonk) == 1) {
			vm.say(3, 3);
			vm.setFlag(kIdentifiedMonk, 2);
		} else {
			vm.say(3, vm.randomVariant(vm.flag(kIdentifiedMonk) ? 4 : 3));
		}
		break;
	case 304:
		if (vm.flag(kBroncoFixed)) {
			if (vm.flag(kBroncoFixed) == 1) {
				vm.say(4, 2);
				vm.reply(4, 3, 29);
				vm.say(4, 4);
				vm.reply(4, 5, 29);
				vm.setFlag(kBroncoFixed, 2);
			} else {
				const uint line = vm.randomVariant(2) ? 4 : 6;
				vm.say(4, line);
				vm.reply(4, line + 1, 29);
			}
		} else if (vm.flag(kOutOfChalk) && !vm.flag(kGaveChalk)) {
			vm.say(4, vm.randomVariant(2));
		} else {
			vm.approach(479, 396, 7);
			if (vm.flag(kIdentifiedMonk)) {
				vm.say(80, 73);
				vm.reply(90, vm.flag(kProvedIdentity) ? 74 : 73, 29);
				vm.converse(40);
			} else if (vm.flag(kShowedChalkboard)) {
				vm.say(80, 36);
				vm.animate(9, 181, 217);
				writeOnChalkboard(vm, 37);
				vm.converse(20);
			} else {
				if (!vm.flag(kMetMonk)) {
					for (uint i = 0; i <= 9; ++i) {
						vm.say(80, i);
						if (i >= 4 && i <= 6)
							vm.animate(9, 71, 86);
						if (i == 7 || i == 8)
							vm.animate(9, 47, 69);
					}
					vm.animate(9, 71, 86);
				} else {
					vm.say(80, 11);
					vm.animate(9, 47, 69);
				}
				vm.converse();
			}
		}
		break;
	case 305: vm.say(5, vm.randomVariant(2)); break;
	case 306:
		vm.say(6, vm.flag(kTriedCable) ? 2 : 0);
		vm.approach(860, 371, 1);
		vm.animate(13, 0, 107);
		vm.setPosition(860, 371, 1);
		vm.say(6, vm.flag(kTriedCable) ? 3 : 1);
		vm.setFlag(kTriedCable);
		break;
	case 307:
		if (vm.flag(kSawCable)) {
			vm.say(7, 5);
		} else {
			vm.say(7);
			vm.approach(774, 433, 1);
			vm.animate(18, 0, 51);
			vm.animate(18, 52, 79, true);
			vm.say(7, 1);
			vm.say(7, 2);
			vm.effect(153);
			vm.say(7, 3);
			vm.animate(20, 0, 54);
			vm.animate(5, 0, 67);
			vm.setPosition(774, 433, 1);
			vm.say(7, 4);
			vm.setFlag(kSawCable);
		}
		break;
	case 308:
		if (vm.flag(kSawCable))
			vm.say(8, vm.randomVariant(2));
		else
			performAction(vm, 307);
		break;
	case 309:
		if (!vm.flag(kMetMonk)) {
			vm.sayGlobal(25);
		} else {
			vm.say(9);
			vm.approach(479, 396, 7);
			vm.say(80, 29);
			vm.animate(9, 71, 86);
			vm.say(80, 30);
			vm.queueTake(kChalkboard);
			vm.changeFlag(kShowedChalkboard);
			vm.animate(9, 181, 217);
			writeOnChalkboard(vm, 31);
			vm.say(80, 32);
			writeOnChalkboard(vm, 33);
			vm.say(80, 34);
			writeOnChalkboard(vm, 35);
			vm.converse(20);
		}
		break;
	case 310:
		vm.approach(479, 396, 7);
		vm.say(10);
		vm.queueTake(kChalk);
		vm.changeFlag(kGaveChalk);
		vm.say(10, 1);
		vm.converse(20);
		break;
	case 311:
		vm.say(11);
		vm.say(11, 1);
		break;
	case 312: vm.say(12, vm.randomVariant(2)); break;
	case 313: vm.sayGlobal(10); break;
	case 314:
		if (vm.flag(kOutOfChalk))
			vm.say(14);
		else
			vm.sayGlobal(10);
		break;
	case 315:
		if (!vm.flag(kSawCable)) {
			vm.say(15);
		} else {
			vm.say(15, 1);
			vm.approach(774, 433, 1);
			vm.animate(18, 0, 79);
			vm.say(15, 2);
			vm.changeFlag(kTookCable);
			vm.receive(kSteelCable, 15, 3);
			vm.animate(20, 0, 54);
			vm.animate(5, 0, 67);
			vm.setPosition(774, 433, 7);
		}
		break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene3040 = {
	kMonkShack, 1224, 600, 26, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	kTopics, ARRAYSIZE(kTopics), performAction
};

void RunawayEngine::enterMonkShack() {
	_position = Common::Point(774, 433);
	_facing = 7;
	animate(5, 0, 67);
	setPosition(774, 433, 7);
	approach(950, 580, 7);
	if (!flag(kSawMonk)) {
		say(0);
		changeFlag(kSawMonk);
	}
}

void RunawayEngine::talkToMonk(const Topic &topic) {
	say(80, topic.question);
	if (topic.page < 20) {
		// Before Brian finds a chalkboard the monk can only nod or shake his head.
		if (topic.answer == 1 || topic.answer == 3)
			animate(9, 71, 86);
		if (topic.answer == 2 || topic.answer == 3 || topic.answer == 4)
			animate(9, 47, 69);
		if (topic.answer == 4)
			animate(9, 71, 86);
		if (_restoredContent && (topic.question == 14 || topic.question == 22 || topic.question == 24 || topic.question == 26))
			say(80, topic.question + 1);
		if (topic.question == 16 && !flag(kMetMonk)) {
			say(80, 10);
			changeFlag(kMetMonk);
		}
		return;
	}
	if (topic.page < 40) {
		if (topic.page == 31 && flag(kGaveChalk)) {
			writeOnChalkboard(*this, topic.question + 1);
			if (topic.question != 59) {
				_page = 30;
				return;
			}
			say(80, 61);
			animate(9, 352, 387);
			animate(9, 388, 422);
			changeFlag(kIdentifiedMonk);
			for (uint i = 62; i <= 68; ++i) {
				say(80, i);
				reply(90, i, 29);
			}
			converse(40);
		} else {
			if (topic.answer)
				writeOnChalkboard(*this, topic.answer);
			if (topic.question == 42) {
				say(80, 44);
				writeOnChalkboard(*this, 45);
			} else if (topic.page == 31) {
				say(80, 70);
				writeOnChalkboard(*this, 71);
				say(80, 72);
				changeFlag(kOutOfChalk);
			}
			if (topic.next == 255)
				animate(9, 352, 387);
		}
		return;
	}
	const bool convinced = flag(kProvedIdentity);
	if (topic.answer != 255)
		reply(90, convinced && topic.page == 40 ? topic.answer + 1 : topic.answer, 29);
	if (topic.question == 87) {
		setFlag(kProvedIdentity);
		enableQuestion(75, flag(kKnowsTrap) && !flag(kBroncoFixed));
		enableQuestion(77);
		enableQuestion(80);
	} else if (topic.question == 80 && convinced) {
		_page = 51;
	} else if (topic.question == 77 && convinced) {
		_page = 52;
	} else if (topic.question == 89) {
		say(80, 90);
		goTo(3104);
	} else if (topic.page == 52 && topic.question != 99) {
		say(80, topic.question + 1);
	}
}

void RunawayEngine::drawMonkShack() {
	const uint bank = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	uint monk = _npcFrame;
	if (_animation == 9)
		monk = frame;
	else if (_npcSpeaking && _speechIndex >= 0 && _speechColor == 29 && flag(kIdentifiedMonk))
		monk = 422 + _audio.mouth(_system->getMillis() - _speechStart);
	else if (bank == 9 && frame >= 181)
		monk = frame == 313 ? 217 : frame;
	else if (_dialogue && (_page == 20 || _page == 30 || _page == 31))
		monk = 217;
	if (_position.y > 350 && !flag(kJoshuaHelping))
		drawGraphic(9, monk);
	const bool cable = bank == 5 || bank == 7 || bank == 18 || bank == 20;
	if (bank == 11 || bank == 13)
		drawGraphic(bank, frame);
	else if (!cable)
		drawBrian();
	if (_position.y <= 350 && !flag(kJoshuaHelping))
		drawGraphic(9, monk);
	if (!cable && bank != 13)
		drawGraphic(4);
	// Brian's pull includes the cable. It swings separately after he lets go.
	if (bank != 13 && !flag(kTookCable))
		drawGraphic(15, _overlayFrame);
	if (cable)
		drawGraphic(bank, frame);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
