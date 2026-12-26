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
	{"KOALA", {555, 469}, {699, 370}, 301, 302, 0, 0, 1, 3, nullptr},
	{"TOYS", {555, 469}, {767, 519}, 303, 304, 0, 0, 1, 2, nullptr},
	{"POSTER", {555, 469}, {767, 519}, 305, 306, 0, 0, 1, 2, nullptr},
	{"POSTER", {555, 469}, {644, 390}, 307, 308, 0, 0, 1, 2, nullptr},
	{"POSTER", {555, 469}, {91, 502}, 309, 310, 0, 0, 1, 2, nullptr},
	{"VIDEO GAME CONSOLE", {555, 469}, {699, 370}, 311, 312, 0, 0, 1, 2, "TAKE THE VIDEO GAME CONSOLE"},
	{"DOOR", {543, 567}, {543, 599}, 313, 314, 0, -1, 4, 4, nullptr},
	{"DOOR", {543, 567}, {543, 599}, 313, 314, 0, -1, 4, 4, nullptr},
	{"STUFFED ANIMAL", {543, 567}, {699, 370}, 325, 326, 0, 0, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kLittleDemon, 1, 315, nullptr},
	{kAolani, 1, 320, "GIVE THE SICK PARROT TO KOALA AS A GIFT"},
	{kTalc, 1, 322, nullptr},
	{kLittleDemon, 2, 323, "RELEASE LITTLE DEMON AMONG THE TOYS"}
};

const Response kResponses[] = {
	{307, 7}, {309, 9}, {322, 22}, {323, 23}
};

const Topic kTopics[] = {
	{0, 0, 0, 1, 2, false, true},
	{0, 1, 0, 3, 4, true, true},
	{0, 2, 0, 5, 6, false, true},
	{0, 3, 10, 7, 255, true, true},
	{0, 4, 0, 8, 9, true, true},
	{0, 5, 0, 10, 11, true, true},
	{0, 6, 0, 12, 13, false, true},
	{0, 7, 0, 14, 15, true, true},
	{0, 8, 255, 17, 255, true, false},
	{10, 0, 0, 18, 19, false, true},
	{10, 1, 0, 20, 21, true, true},
	{10, 2, 0, 22, 23, false, true},
	{10, 3, 0, 24, 25, false, true},
	{10, 4, 255, 17, 255, true, false}
};

void useConsole(RunawayEngine &vm) {
	if (!vm.flag(kAskedGPS)) {
		vm.say(12);
		return;
	}
	const byte attempt = vm.flag(kConsole);
	if (!attempt)
		vm.say(11, 1);
	const uint line = attempt < 2 ? 1 : attempt == 2 ? 3 : 5;
	vm.say(12, line);
	vm.animate(4, 109, 121);
	vm.animate(6, 132, 160);
	vm.setPosition(555, 469, 1);
	vm.say(12, line + 1);
	vm.setFlag(kConsole, attempt < 2 ? 2 : 3);
}

void useLittleDemon(RunawayEngine &vm) {
	if (!vm.flag(kConsole)) {
		vm.say(15);
		return;
	}
	if (vm.flag(kConsole) == 1) {
		vm.say(15, 4);
		vm.approach(555, 469, 1);
		vm.animate(4, 109, 120);
		vm.say(15, 5);
		vm.animate(6, 132, 160);
		vm.setPosition(555, 469, 1);
		vm.say(12, 2);
		vm.delay(160);
		vm.say(15, 6);
		vm.delay(160);
		vm.say(15, 7);
	} else {
		vm.say(15, 1);
		vm.approach(555, 469, 1);
	}
	vm.effect(230);
	vm.animate(6, 161, 259);
	vm.queueTake(kLittleDemon);
	vm.goTo(3056);
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301: vm.say(1, vm.flag(kConsole) > 1); break;
	case 302: {
		const uint pick = vm.randomVariant(3);
		if (pick < 2)
			vm.say(2, pick);
		else if (vm.restoredContentEnabled())
			vm.say(80);
		vm.approach(555, 469, 1);
		vm.animate(4, 109, 120);
		vm.converse();
		break;
	}
	case 303:
		if (vm.randomVariant(2)) {
			vm.say(3);
		} else {
			vm.moveHead(RunawayHeadMovement::kDown, 1);
			vm.say(3, 1);
		}
		break;
	case 304:
		if (vm.flag(kConsole) > 1)
			vm.say(4, 2);
		else if (!vm.flag(kSawToys)) {
			vm.say(4);
			vm.setFlag(kSawToys);
		} else
			vm.say(4, vm.randomVariant(2));
		break;
	case 305: vm.say(5, vm.randomVariant(2)); break;
	case 306: case 308: case 310:
		if (vm.randomVariant(2))
			vm.sayGlobal(4);
		else
			vm.say(action - 300);
		break;
	case 311:
		if (!vm.flag(kAskedGPS)) {
			vm.say(11);
		} else if (!vm.flag(kConsole)) {
			vm.say(11, 1);
			vm.setFlag(kConsole);
		} else {
			vm.say(11, 2);
		}
		break;
	case 312: useConsole(vm); break;
	case 313: vm.say(13, vm.randomVariant(2)); break;
	case 314:
		if (!vm.flag(kConsole) && !vm.flag(kLeavingKoala)) {
			vm.approach(vm.position().x, vm.position().y, 4);
			vm.say(14);
			vm.setFlag(kLeavingKoala);
		} else if (vm.flag(kConsole) > 1 && vm.flag(kLeavingKoala) < 2) {
			vm.approach(vm.position().x, vm.position().y, 4);
			vm.say(14, 1);
			vm.setFlag(kLeavingKoala, 2);
		}
		vm.approach(543, 567, 4, false);
		vm.goTo(3053);
		break;
	case 315: useLittleDemon(vm); break;
	case 320: vm.say(20, vm.flag(kConsole) > 1); break;
	case 325:
		vm.say(24, vm.flag(kSawManatee) ? 1 + vm.randomVariant(2) : 0);
		vm.setFlag(kSawManatee);
		break;
	case 326:
		if (vm.flag(kConsole) < 2)
			vm.say(vm.randomVariant(2) ? 12 : 6);
		else
			vm.say(4, vm.randomVariant(3));
		break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene3210 = {
	kKoala, 1024, 600, 8, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics), performAction
};

void RunawayEngine::enterKoala() {
	_position = Common::Point(543, 567);
	_facing = 0;
	if (!flag(kVisitedKoala))
		say(0);
	approach(555, 469, 1);
	if (!flag(kVisitedKoala)) {
		animate(4, 109, 120);
		say(0, 1);
		koalaResponse(1, 0, 2, true);
		koalaResponse(0, 0, 3, false);
		animate(4, 120, 109);
		approach(555, 469, 4);
		say(0, 4);
		if (!flag(kConsole))
			say(0, 5);
		setFlag(kVisitedKoala);
	}
}

void RunawayEngine::koalaResponse(uint sound, uint row, uint line, bool first) {
	// Koala looks up from the console once, then turns back for each answer.
	if (first)
		animate(6, 61, 70);
	else
		animate(6, 86, 80);
	animate(6, 71, 80, true);
	effect(108 + sound, true);
	animate(6, 80, 87, true);
	say(row, line);
}

void RunawayEngine::talkToKoala(const Topic &topic) {
	say(80, topic.question);
	if (topic.question == 17) {
		animate(4, 120, 109);
		setPosition(555, 469, 1);
		return;
	}
	if (topic.answer == 255)
		return;

	// Koala answers with the sounds of his game. Brian interprets them.
	uint sound = randomVariant(4);
	switch (topic.question) {
	case 3: sound = 1; break;
	case 5: sound = 0; break;
	case 12: sound = 4; break;
	case 14: sound = 2 + randomVariant(2); break;
	default: break;
	}
	koalaResponse(sound, 80, topic.question == 14 ? 13 + sound : topic.answer, _npcFrame < 80 || _npcFrame >= 122);
}

void RunawayEngine::advanceKoala() {
	if (_animation == 6)
		return;

	_npcBlink = !_npcBlink && (_npcFrame == 80 || _npcFrame == 87) && !randomVariant(15);
	if (_npcFrame == 80 && _commandDelay)
		return;
	if (_npcFrame >= 80 && _npcFrame <= 97) {
		if (_npcFrame == 87) {
			if (!_npcBlink && !randomVariant(50)) {
				_npcFrame = 88;
				_npcHold = _audio.playAt(112 + randomVariant(3), 679, 0, 346, 153);
			}
		} else if (_npcFrame == 92) {
			if (!_npcHold)
				_npcFrame = 94;
		} else {
			_npcFrame = _npcFrame == 97 ? 87 : _npcFrame + 1;
		}
		_npcHold -= MIN<uint>(_npcHold, 80);
		return;
	}

	switch (_npcFrame) {
	case 0: case 32: {
		const uint pick = randomVariant(10);
		_npcFrame = pick < 5 ? 1 : pick < 8 ? 33 : 43;
		break;
	}
	case 31: case 41: case 59: case 130:
		_npcFrame = randomVariant(2) ? 32 : 0;
		break;
	default:
		++_npcFrame;
		if ((_npcFrame <= 31 && !randomVariant(14)) || (_npcFrame >= 34 && _npcFrame <= 41 && !randomVariant(16)))
			_audio.playAt(221 + randomVariant(9), 679, 0, 346, 128);
		if (_npcFrame == 46)
			_audio.playEffect(115 + randomVariant(3));
		break;
	}
}

void RunawayEngine::drawKoala() {
	const uint bank = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	if (bank == 6 && frame >= 132) {
		drawGraphic(6, frame);
		if (frame < 155 || frame >= 161)
			drawGraphic(4, MIN<uint>(205, frame));
		else
			drawBrian();
		return;
	}

	const uint koala = _animation == 6 ? frame : _npcFrame;
	drawGraphic(6, koala);
	if (!_animation && _npcBlink)
		drawGraphic(6, koala == 87 ? 260 : 261);
	if (bank == 4 || _npcTalking) {
		const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
		drawGraphic(4, _animation == 4 ? frame : 121 + mouth);
	} else {
		drawBrian();
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
