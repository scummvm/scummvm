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
	{"DOOR", {181, 442}, {158, 422}, 301, 302, 0, 1, 4, 4, nullptr},
	{"WOODEN FIGURE", {644, 601}, {751, 532}, 303, 304, 0, 0, 1, 2, "SIT INSIDE THE FIGURE"},
	{"TURTLE SHELLS", {365, 450}, {343, 420}, 306, 307, 1, 1, 1, 2, nullptr},
	{"PILE OF STONE", {0, 0}, {169, 713}, 308, 309, 0, 0, 1, 2, nullptr},
	{"TIKI", {0, 0}, {287, 427}, 310, 318, 0, 0, 1, 2, nullptr},
	{"TIKI", {0, 0}, {425, 410}, 310, 318, 0, 0, 1, 2, nullptr},
	{"TIKI", {0, 0}, {37, 461}, 310, 311, 0, 0, 1, 2, nullptr},
	{"TIKI", {0, 0}, {77, 477}, 310, 311, 0, 0, 1, 2, nullptr},
	{"COOKING UTENSILS", {0, 0}, {532, 500}, 312, 313, 0, 0, 1, 2, "TAKE SOME KITCHEN ITEMS"},
	{"PRIMITIVE DRESSING TABLE", {455, 457}, {495, 428}, 314, 315, 1, -1, 1, 2, "TAKE SOMETHING FROM THE PRIMITIVE DRESSING TABLE"}
};

const ItemAction kItems[] = {
	{kAolani, 2, 316, "STICK AOLANI ONTO THE WOODEN FIGURE"},
	{kTurtleShell, 3, 320, "LEAVE THE TURTLE SHELL IN ITS PLACE"},
	{kAolani, 4, 317, "LEAVE AOLANI ON THE PILE OF STONE"}
};

const Response kResponses[] = {
	{317, 16}
};

const Topic kTopics[] = {
	{0, 0, 0, 10, 11, true, true},
	{0, 1, 10, 13, 14, true, false},
	{0, 2, 255, 15, 0, false, false},
	{0, 3, 0, 17, 18, false, false},
	{0, 4, 0, 20, 18, false, true},
	{0, 5, 255, 21, 22, true, false},
	{10, 0, 10, 25, 26, true, false},
	{10, 1, 10, 27, 0, true, false},
	{10, 2, 0, 29, 255, true, false}
};

void wakeKai(RunawayEngine &vm) {
	if (!vm.flag(kMetFigure)) {
		vm.say(5);
		vm.approach(644, 601, 1);
		vm.say(80);
		vm.say(80, 1);
	}
	vm.say(80, 2);
	const bool alternate = vm.randomVariant(2);
	vm.reply(90, alternate ? 3 : 2, 33);
	vm.effect(147);
	if (alternate)
		vm.animate(17, 86, 123);
	else
		vm.animate(17, 0, 24);
	vm.reply(90, 4, 33);
	if (!vm.flag(kMetFigure))
		vm.changeFlag(kMetFigure);
	vm.converse();
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301: vm.say(1, vm.randomVariant(2)); break;
	case 302:
		vm.animate(10, 1, 38);
		vm.goTo(3201);
		break;
	case 303:
		if (!vm.flag(kSawFigure)) {
			vm.say(3);
			vm.setFlag(kSawFigure);
		}
		vm.say(3, vm.flag(kKaiInHut) ? 3 : 1 + vm.randomVariant(2));
		break;
	case 304:
		if (!vm.flag(kSawFigure)) {
			vm.say(3);
			vm.setFlag(kSawFigure);
		}
		vm.say(4, vm.flag(kKaiInHut) ? 2 : vm.flag(kTriedFigure) ? vm.randomVariant(2) : 0);
		vm.setFlag(kTriedFigure);
		break;
	case 305: wakeKai(vm); break;
	case 306:
		vm.say(6, vm.flag(kSawShells) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawShells);
		break;
	case 307:
		if (vm.flag(kTookShell)) {
			vm.say(7, 2);
		} else {
			if (!vm.flag(kSawShells))
				vm.say(6);
			vm.say(7);
			vm.reach(4, 0);
			vm.changeFlag(kTookShell);
			vm.receive(kTurtleShell, 7, 1);
		}
		break;
	case 308:
		vm.say(8, vm.flag(kSawStones) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawStones);
		break;
	case 309:
		if (vm.randomVariant(2))
			vm.sayGlobal(6, vm.randomVariant(2));
		else
			vm.sayGlobal(7);
		break;
	case 310: vm.say(10, vm.randomVariant(4)); break;
	case 311: case 318: {
		const uint pick = vm.randomVariant(4);
		if (pick == 3)
			vm.sayGlobal(14, action == 311 ? vm.randomVariant(3) : 0);
		else
			vm.say(11, pick ? pick + 1 : (action == 318 ? 1 : 0));
		break;
	}
	case 312: case 313: vm.say(action - 300, vm.randomVariant(2)); break;
	case 314: {
		const byte looks = vm.flag(kSawDressingTable);
		vm.say(14, looks < 2 ? looks : 1 + vm.randomVariant(2));
		if (looks < 2)
			vm.setFlag(kSawDressingTable, looks + 1);
		break;
	}
	case 315:
		if (!vm.flag(kSawDressingTable)) {
			vm.say(14);
			vm.setFlag(kSawDressingTable);
		}
		vm.approach(455, 457, 1);
		vm.say(15, vm.flag(kUsedDressingTable) ? vm.randomVariant(2) : 0);
		vm.setFlag(kUsedDressingTable);
		break;
	case 316: vm.say(16, vm.flag(kKaiInHut)); break;
	case 320: vm.sayGlobal(21, vm.randomVariant(2)); break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene3180 = {
	kRitualHut, 1024, 900, 19, {0, 0, 0, 116},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics), performAction
};

const Hotspot kKaiAtHut = {"KAI", {644, 601}, {751, 532}, 304, 305, 0, 1, 3, 3, "SPEAK WITH KAI"};

void RunawayEngine::enterRitualHut(uint entry) {
	if (entry == 3182) {
		setFlag(kKaiInHut);
		_position = Common::Point(416, 601);
		_facing = 3;
		animate(15, 0, 0);
		reply(0, 1, 33);
		say(0, 2);
		reply(0, 3, 33);
		animate(15, 11, 67);
		say(0, 4);
		approach(519, 625, 3);
		say(0, 5);
		effect(147);
		animate(17, 0, 24);
		reply(0, 6, 33);
		setPosition(519, 625, 1);
		for (uint i = 7; i <= 11; i += 2) {
			say(0, i);
			reply(0, i + 1, 33);
		}
		animate(17, 123, 86);
		setPosition(519, 625, 4);
		say(0, 13);
		return;
	}

	_position = Common::Point(181, 442);
	_facing = 3;
	animate(8, 1, 51);
	setPosition(181, 442, 3);
	if (entry == 3181) {
		approach(321, 567, 3);
		say(18);
		approach(644, 601, 1);
		reply(18, 1, 33);
		for (uint i = 2; i <= 8; i += 2) {
			say(18, i);
			reply(18, i + 1, 33);
		}
		animate(13, 1, 31);
		queueTake(kSpellBook);
		animate(17, 172, 172);
		reply(18, 10, 33);
		effect(146);
		animate(17, 183, 253);
		approach(185, 699, 5);
		movie(39);
		goTo(3035);
	} else if (!flag(kVisitedHut)) {
		say(0);
		setFlag(kVisitedHut);
	}
}

void RunawayEngine::talkToFigure(const Topic &topic) {
	auto gesture = [this](uint line, uint followUp) {
		animate(17, 125, 129);
		if (line)
			reply(90, line, 33);
		if (followUp)
			reply(90, followUp, 33);
		animate(17, 129, 125);
	};
	say(80, topic.question);
	switch (topic.question) {
	case 10:
		reply(90, 10, 33);
		gesture(11, 12);
		break;
	case 13:
		if (!flag(kAskedBook))
			reply(90, 13, 33);
		gesture(14, 0);
		setFlag(kAskedBook);
		break;
	case 15:
		reply(90, 15, 33);
		say(80, 16);
		animate(17, 123, 86);
		break;
	case 17:
		reply(90, 17, 33);
		gesture(18, 0);
		reply(90, 19, 33);
		setFlag(kAskedGrave);
		enableQuestion(17, false);
		enableQuestion(20, !flag(kFoundGrave));
		break;
	case 20:
		reply(90, 20, 33);
		gesture(18, 0);
		break;
	case 21: {
		const bool wave = flag(kMetFigure) < 2 || randomVariant(2);
		reply(90, _restoredContent && !wave ? topic.answer : 21, 33);
		if (wave)
			gesture(0, 0);
		setFlag(kMetFigure, 2);
		animate(17, 123, 86);
		break;
	}
	case 25:
		reply(90, 25, 33);
		gesture(26, 0);
		setFlag(kAskedGrimarium);
		break;
	case 27:
		reply(90, 27, 33);
		if (!flag(kHeardAboutBurial)) {
			say(80, 28);
			reply(90, 28, 33);
			setFlag(kHeardAboutBurial);
			enableQuestion(17);
		}
		break;
	default:
		break;
	}
}

void RunawayEngine::advanceKai() {
	if (_animation == 17) {
		_npcBlink = false;
		return;
	}
	// Kai comes out of the figure while Brian approaches with the book.
	if (_entry == 3181 && _position.x > 525 && _npcFrame < 24) {
		if (!_npcFrame)
			_audio.playEffect(147);
		++_npcFrame;
		return;
	}
	_npcBlink = !_npcBlink && (_npcFrame == 24 || _npcFrame == 129 || _npcFrame == 172) && !randomVariant(15);
	// While the player reads the choices, Kai can lean to either side.
	// He finishes the gesture once Brian asks the next question.
	if (_npcFrame >= 35 && _npcFrame <= 77) {
		if (_dialogue && (_npcFrame == 51 || _npcFrame == 74))
			return;
		if (_npcFrame == 53 || _npcFrame == 77)
			_npcFrame = 24;
		else
			++_npcFrame;
	} else if (_dialogue && _npcFrame == 24) {
		_npcHold += 80;
		if (_npcHold >= (11 + _topicIndices.size()) * 1000)
			_npcFrame = randomVariant(2) ? 35 : 55;
	} else {
		_npcHold = 0;
	}
}

void RunawayEngine::drawRitualHut() {
	const uint bank = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	if (flag(kTookShell))
		drawGraphic(5);
	const uint mouth = _npcSpeaking && _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	uint kai = _npcFrame;
	if (_animation == 17)
		kai = frame;
	else if (bank == 13)
		kai = 140 + frame;
	if (kai == 24 || kai == 129 || kai == 172) {
		drawGraphic(17, kai + mouth);
		if (_npcBlink)
			drawGraphic(17, kai + 9);
	} else {
		drawGraphic(17, kai);
	}
	if (bank == 15)
		drawGraphic(15, !frame ? mouth : frame);
	drawGraphic(6, bank == 8 ? frame : bank == 10 ? 86 + frame : 0);
	if (bank == 8 || bank == 10 || bank == 13) {
		drawGraphic(bank, frame);
		if (bank == 8)
			drawGraphic(12);
	} else {
		drawBrian();
	}
	drawGraphic(4, 0, 0, 166 - _camera.y);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
