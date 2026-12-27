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
	{"EXIT", {774, 433}, {1200, 600}, 301, 302, 0, 1, 4, 4, "LEAVE THE SHACK"},
	{"GUY WHO RESEMBLES A MONK", {479, 396}, {400, 360}, 303, 304, 0, -1, 1, 3, nullptr},
	{"CABLE", {860, 371}, {920, 385}, 305, 306, 0, 0, 1, 2, "PULL #"},
	{"END OF THE CABLE", {774, 433}, {920, 385}, 307, 308, 0, 0, 1, 2, "TRY TO LOOSEN CABLE"},
	{"CHALKBOARD", {0, 0}, {920, 550}, 311, 312, 0, 0, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kChalkboard, 2, 309, "GIVE # TO @"},
	{kCigarHolder, 2, 313, "GIVE # TO @"},
	{kChalk, 2, 310, "GIVE # TO @"},
	{kTalc, 2, 314, "GIVE # TO @"},
	{kButter, 3, 315, "USE # WITH CABLE"},
	{kButter, 4, 315, "USE # WITH CABLE"}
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

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301: vm.say(1, vm.randomVariant(2)); break;
	case 302:
		if (vm.flag(kBroncoFixed))
			vm.approach(1150, 599, 3);
		else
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
			vm.approach(950, 580, 7);
			vm.animate(24, 81, 94, true);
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
			vm.animate(24, 106, 125);
		} else if (vm.flag(kOutOfChalk) && !vm.flag(kGaveChalk)) {
			vm.say(4, vm.randomVariant(2));
		} else {
			vm.approach(479, 396, 7);
			vm.animate(11, 301, 304);
			if (vm.flag(kIdentifiedMonk)) {
				vm.animate(9, 388, 421, true);
				vm.say(80, 73);
				vm.reply(90, vm.flag(kProvedIdentity) ? 74 : 73, 29);
				vm.converse(40);
			} else if (vm.flag(kMonkChalkboard)) {
				vm.say(80, 36);
				vm.animate(9, 181, 216);
				vm.writeOnChalkboard(37, true);
				vm.converse(20);
			} else {
				if (!vm.flag(kMetMonk)) {
					vm.say(80, 0);
					vm.delay(2500);
					vm.say(80, 1);
					vm.delay(1800);
					vm.say(80, 2);
					vm.delay(900);
					vm.animate(11, 327, 336);
					vm.approach(479, 396, 4);
					vm.say(80, 3);
					vm.approach(479, 396, 7);
					vm.animate(11, 301, 304);
					for (uint i = 4; i <= 9; ++i) {
						vm.say(80, i);
						if (i == 7 || i == 8)
							vm.animate(9, 47, 69);
						else
							vm.animate(9, 71, 86);
					}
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
			vm.animate(11, 301, 304);
			vm.say(80, 29);
			vm.animate(9, 71, 86);
			vm.say(80, 30);
			vm.queueTake(kChalkboard);
			vm.changeFlag(kMonkChalkboard);
			vm.animate(11, 125, 132);
			vm.animate(9, 131, 154);
			vm.writeOnChalkboard(31, true);
			vm.say(80, 32);
			vm.writeOnChalkboard(33);
			vm.say(80, 34);
			vm.writeOnChalkboard(35);
			vm.converse(20);
		}
		break;
	case 310:
		vm.approach(479, 396, 7);
		vm.animate(11, 301, 304);
		vm.say(10);
		vm.animate(22, 0, 40);
		vm.queueTake(kChalk);
		vm.changeFlag(kGaveChalk);
		vm.animate(9, 531, 546, true);
		vm.say(10, 1);
		vm.converse(20);
		break;
	case 311: case 312:
		if (action == 311)
			vm.say(11);
		if (vm.flag(kMonkChalkboard) == 1) {
			if (action == 311)
				vm.approach(950, 580, 4);
			vm.say(11, 1);
			vm.changeFlag(kMonkChalkboard, 2);
		}
		if (action == 312)
			vm.say(12, vm.randomVariant(2));
		break;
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
	if (flag(kBroncoFixed)) {
		_position = Common::Point(1150, 599);
		_facing = 7;
		approach(950, 580, 7);
		return;
	}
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

void RunawayEngine::writeOnChalkboard(uint line, bool first) {
	if (!first)
		animate(9, 345, 351);

	// Each ten characters of the first subtitle add another writing stroke.
	Common::U32String text;
	const int index = _audio.findLine(speechRoom() * 10000U + 80000 + line * 10);
	if (index >= 0)
		_audio.readLine(index, text);
	for (uint i = 0; i <= text.size() / 10; ++i) {
		if (i & 1)
			animate(9, 229, 248);
		else
			animate(9, 217, 228);
	}

	// Brian reads the board aloud while Joshua holds it up.
	animate(9, 249, 265);
	animate(9, 266, 274, true);
	say(80, line);
	animate(9, 275, 313);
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
		if (topic.question == 16) {
			animate(11, 327, 336);
			if (!flag(kMetMonk)) {
				say(80, 10);
				changeFlag(kMetMonk);
			}
		}
		return;
	}
	if (topic.page < 40) {
		if (topic.page == 31 && flag(kGaveChalk)) {
			writeOnChalkboard(topic.question + 1);
			if (topic.question != 59) {
				_page = topic.page;
				return;
			}
			say(80, 61);
			say(80, 62);
			animate(9, 345, 351);
			animate(9, 547, 599);
			changeFlag(kIdentifiedMonk);
			reply(90, 62, 29);
			for (uint i = 63; i <= 68; ++i) {
				say(80, i);
				reply(90, i, 29);
			}
			converse(40);
		} else {
			if (topic.answer) {
				const bool first = _npcFrame == 8;
				if (first)
					animate(9, 181, 216);
				writeOnChalkboard(topic.answer, first);
			}
			if (topic.question == 42) {
				say(80, 44);
				writeOnChalkboard(45);
			} else if (topic.page == 31) {
				say(80, 70);
				writeOnChalkboard(71);
				animate(9, 345, 387, true);
				say(80, 72);
				animate(9, 71, 86);
				animate(11, 327, 336);
				changeFlag(kOutOfChalk);
			} else if (topic.next == 255) {
				animate(9, 345, 387);
				animate(11, 327, 336);
			}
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
	} else if (topic.question == 82) {
		animate(9, 461, 495);
		animate(11, 327, 336);
	} else if (topic.question == 89) {
		say(80, 90);
		goTo(3104);
	} else if (topic.page == 52 && topic.question != 99) {
		say(80, topic.question + 1);
	}
}

void RunawayEngine::finishMonkAnimation() {
	switch (_animation) {
	case 9:
		// The handoff and subsequent writes have different lead-ins for Brian.
		_npcHold = _animationLast == 154 ? 157 : _animationLast == 351 ? 430 : 0;
		switch (_animationLast) {
		case 313: _npcFrame = 314; break;
		case 421: case 599: _npcFrame = 422; break;
		default: _npcFrame = 8; break;
		}
		break;
	case 11:
		if (_animationLast == 304 || _animationLast == 336)
			_npcTalking = _animationLast == 304;
		break;
	case 13:
		_overlayFrame = 2;
		break;
	case 24:
		_npcFrame = _animationLast == 94 ? 95 : 8;
		break;
	default:
		break;
	}
}

void RunawayEngine::advanceMonk() {
	if (_animation == 9 || _animation == 24 || flag(kJoshuaHelping))
		return;
	if (_npcFrame == 422 || _npcFrame == 95) {
		_npcBlink = !_npcBlink && !randomVariant(20);
	} else if (flag(kBroncoFixed)) {
		if (_npcFrame == 8) {
			const uint pick = randomVariant(10);
			if (pick < 8)
				_npcFrame = pick < 5 ? 9 : 43;
		} else {
			_npcFrame = _npcFrame == 42 || _npcFrame == 79 ? 8 : _npcFrame + 1;
		}
	} else if (_npcFrame >= 314) {
		_npcFrame = _npcFrame == 344 ? 314 : _npcFrame + 1;
	} else if (_npcFrame != 8 || !_npcTalking) {
		_npcFrame = _npcFrame == 45 ? 8 : _npcFrame + 1;
	}
}

void RunawayEngine::drawMonkShack() {
	const uint bank = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	if (flag(kBroncoFixed)) {
		drawGraphic(17);
		drawGraphic(24, _animation == 24 ? frame : _npcFrame + (_npcSpeaking ? mouth : 0));
		if (!_animation && _npcFrame == 95 && _npcBlink)
			drawGraphic(24, 104);
		drawBrian();
		if (!flag(kTookCable))
			drawGraphic(15, _overlayFrame);
		return;
	}

	uint monk = _npcFrame;
	if (_animation == 22 && frame >= 6)
		monk = 496 + frame - 6;
	else if (_animation == 9 || (bank == 9 && frame == 274))
		monk = frame;
	else if (_npcFrame == 422 && _npcSpeaking)
		monk += mouth;

	// Brian's reactions are in a separate bank, timed to Joshua's board.
	uint brian = 305 + (_npcSpeaking ? 0 : mouth);
	if (_animation == 9) {
		if (frame >= 131 && frame <= 154)
			brian = frame + 2;
		else if (frame >= 191 && frame <= 216)
			brian = frame;
		else if (frame >= 217 && frame <= 225 && _npcHold)
			brian = _npcHold + frame - 217;
		else if (frame >= 217 && frame < 250)
			brian = 216;
		else if (frame >= 250 && frame <= 265)
			brian = frame + 3;
		else if (frame >= 275 && frame <= 285)
			brian = 316 + frame - 275;
	}
	if (bank == 9 && frame >= 266 && frame <= 274)
		brian = 269 + (_system->getMillis() - _speechStart) / 80 % 15;

	if (_position.y > 350 && !flag(kJoshuaHelping)) {
		drawGraphic(9, monk);
		if (!_animation && _npcFrame == 422 && _npcBlink)
			drawGraphic(9, 431);
	}
	const bool cable = bank == 5 || bank == 7 || bank == 18 || bank == 20;
	if (bank == 13 || _animation == 11 || _animation == 22)
		drawGraphic(bank, frame);
	else if (_npcTalking)
		drawGraphic(11, brian);
	else if (!cable)
		drawBrian();
	if (_position.y <= 350 && !flag(kJoshuaHelping))
		drawGraphic(9, monk);
	if (!cable && bank != 13 && !_npcTalking)
		drawGraphic(4);
	// Brian's pull includes the cable. It swings separately after he lets go.
	if (bank != 13 && !flag(kTookCable))
		drawGraphic(15, _overlayFrame);
	if (cable)
		drawGraphic(bank, frame);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
