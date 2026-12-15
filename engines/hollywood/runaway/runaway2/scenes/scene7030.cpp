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
	{"PATH", {}, {}, 301, 301, 0, 0, 4, 4, "GO TO THE #"},
	{"DOOR", {467, 329}, {465, 295}, 302, 303, 0, -1, 4, 4, "GO THROUGH #"},
	{"O'CONNOR", {648, 405}, {725, 335}, 304, 305, 0, 0, 3, 3, "TALK TO #"},
	{"BOXES", {392, 340}, {290, 305}, 306, 307, 1, 1, 1, 2, "SEARCH #"},
	{"BOXES", {595, 340}, {620, 305}, 306, 307, 1, 1, 1, 2, "SEARCH #"},
	{"HUMMER", {}, {795, 335}, 308, 309, 0, 0, 1, 2, nullptr},
	{"HUMMER", {}, {75, 550}, 308, 309, 0, 0, 1, 2, nullptr},
};

const ItemAction kItems[] = {
	{kCatalyzingGlove, 3, 324, nullptr},
	{kNeuralizer, 3, 320, nullptr},
	{kDuctTape, 3, 322, nullptr},
	{kWhip, 3, 323, nullptr},
	{kWorkGlove, 3, 324, nullptr},
	{kNoItem, 3, 321, nullptr},
};

const Topic kTopics[] = {
	{0, 0, 0, 40, 40, true, true},
	{0, 1, 10, 41, 41, false, true},
	{0, 2, 0, 42, 42, false, true},
	{0, 3, 0, 43, 43, false, true},
	{0, 4, 11, 44, 44, true, true},
	{0, 5, 12, 45, 45, false, true},
	{0, 6, 0, 46, 46, true, true},
	{0, 7, 255, 47, 47, true, false},
	{10, 0, 10, 50, 50, true, true},
	{10, 1, 10, 51, 51, true, true},
	{10, 2, 10, 52, 52, true, true},
	{11, 0, 11, 60, 60, true, true},
	{11, 1, 11, 62, 62, true, true},
	{11, 2, 11, 65, 65, true, true},
	{11, 3, 11, 66, 66, true, true},
	{11, 4, 0, 67, 67, true, false},
	{12, 0, 12, 70, 70, true, true},
	{12, 1, 12, 71, 71, true, true},
};

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301:
		vm.say(1, vm.randomVariant(3));
		break;
	case 302:
		vm.say(2);
		break;
	case 303:
		if (vm.flag(kChallenged) && !vm.flag(kErasedMemory)) {
			vm.say(3, vm.flag(kWarnedOnce) ? 1 + vm.randomVariant(2) : 0);
			vm.setFlag(kWarnedOnce);
		} else {
			vm.approach(467, 329, 1);
			vm.goTo(7051);
		}
		break;
	case 304:
		vm.say(4, !vm.flag(kChallenged) ? 0 : vm.flag(kErasedMemory) ? 2 : 1);
		break;
	case 305:
		vm.approach(648, 405, 3);
		vm.say(80, 10);
		vm.reply(90, 10);
		vm.goTo(7039);
		break;
	case 306:
		vm.say(6, vm.flag(kSearchedCrates) ? 1 + vm.randomVariant(4) : 0);
		vm.setFlag(kSearchedCrates);
		break;
	case 307:
		if (!vm.flag(kSearchedCrates))
			vm.say(6);
		vm.setFlag(kSearchedCrates);
		vm.say(7, vm.randomVariant(3));
		break;
	case 308: case 309:
		vm.say(action - 300, vm.flag(kSawHummers));
		vm.setFlag(kSawHummers);
		break;
	case 320:
		if (!vm.flag(kChallenged)) {
			vm.say(20);
		} else if (vm.flag(kErasedMemory)) {
			vm.say(21, vm.randomVariant(2));
		} else {
			vm.say(20, 1);
			vm.say(20, 2);
			vm.approach(648, 405, 3);
			vm.say(20, 3);
			vm.goTo(7038);
		}
		break;
	case 321:
		if (vm.flag(kErasedMemory))
			vm.say(21, vm.randomVariant(2));
		else
			vm.sayGlobal(10);
		break;
	case 322:
		vm.say(22);
		break;
	case 323:
		if (vm.flag(kTriedWhip)) {
			vm.say(23, 3);
		} else {
			vm.approach(648, 405, 3);
			vm.say(23);
			vm.setFlag(kTriedWhip);
			vm.goTo(7037);
		}
		break;
	case 324:
		vm.say(24);
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene7030 = {
	kHummers, 1564, 600, 13, {0, 0, 540, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0, performAction
};

const Room kScene7039 = {
	kOConnor, 1024, 600, 9, {0, 0, 0, 0},
	nullptr, 0, nullptr, 0, nullptr, 0,
	kTopics, ARRAYSIZE(kTopics), nullptr
};

void RunawayEngine::enterHummers(uint entry) {
	if (_room->id == kOConnor) {
		setPosition(345, 440, 1);
		_npcFrame = entry == 7039 && !flag(kMetOConnor) ? 126 : 0;
		if (entry == 7037) {
			reply(23, 1);
			say(23, 2);
			goTo(7032);
		} else if (entry == 7038) {
			reply(20, 4);
			animate(5, 0, 72);
			say(20, 5);
			animate(5, 83, 110);
			movie(43);
			animate(5, 187, 189);
			animate(5, 190, 241, true);
			say(20, 7);
			setPosition(345, 440, 1);
			for (uint i = 8; i <= 14; i += 2) {
				say(20, i);
				reply(20, i + 1);
			}
			setFlag(kErasedMemory);
			goTo(7034);
		} else {
			if (!flag(kMetOConnor)) {
				reply(90, 6);
				for (uint i = 7; i <= 9; ++i) {
					say(80, i);
					reply(90, i);
				}
			} else {
				reply(90, 11);
			}
			converse();
		}
		return;
	}

	if (entry <= 7031) {
		setPosition(467, 329, 5);
		approach(500, 345, 4);
		if (!flag(kMetOConnor)) {
			say(80);
			for (uint i = 0; i < 5; ++i)
				reply(90, i);
			approach(648, 405, 3);
			say(80, 5);
			reply(90, 5);
			goTo(7039);
		} else {
			approach(580, 380, 3);
		}
	} else {
		setPosition(648, 405, 3);
		if (entry == 7033)
			say(80, 35);
		if (entry == 7034) {
			say(20, 16);
			receive(kMarbles, 20, 17);
		}
	}
}

void RunawayEngine::talkToOConnor(const Topic &topic) {
	if (topic.question == 47 && !flag(kMetOConnor)) {
		say(80, 20);
		reply(90, 20);
		reply(90, 28);
		say(80, 21);
		reply(90, 21);
		animate(7, 0, 11);
		receive(kEnvelope, 80, 22);
		setPosition(345, 440, 1);
		for (uint i = 23; i <= 27; ++i) {
			say(80, i);
			reply(90, i);
		}
		setFlag(kMetOConnor);
		goTo(7032);
		return;
	}
	say(80, topic.question);
	reply(90, topic.answer);
	switch (topic.question) {
	case 52: case 62:
		for (uint i = topic.question + 1; i <= topic.question + 2U; ++i) {
			say(80, i);
			reply(90, i);
		}
		break;
	case 60:
		say(80, 61);
		setFlag(kAskedCIA);
		break;
	case 71:
		reply(90, 72);
		break;
	default:
		break;
	}
	if (topic.next != 255) {
		_page = topic.next;
		converse(255);
	} else if (has(kNeuralizer) && !flag(kChallenged)) {
		reply(90, 30);
		say(80, 30);
		reply(90, 31);
		say(80, 31);
		reply(90, 32);
		if (flag(kAskedCIA))
			reply(90, 33);
		say(80, 33);
		reply(90, 34);
		say(80, 34);
		reply(90, 35);
		setFlag(kChallenged);
		goTo(7033);
	} else {
		goTo(7032);
	}
}

void RunawayEngine::drawHummers() {
	const bool speaking = _speechIndex >= 0;
	const uint mouth = speaking ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	if (_room->id == kOConnor) {
		const uint anim = _animation ? _animation : _heldAnimation;
		if (anim == 7)
			drawGraphic(3, 149 + MIN<uint>(17, (_animation ? _animationFrame : _heldFrame) + 5));
		else
			drawGraphic(3, _npcFrame == 22 && _npcSpeaking ? 22 + mouth : _npcFrame);
		drawActor();
		return;
	}
	drawGraphic(11, _roomTime / 60);
	drawGraphic(9, _roomTime / 60);
	drawGraphic(7, speaking && _npcSpeaking ? mouth : _npcFrame);
	drawActor();
	drawGraphic(4, 0, _camera.x / 4);
	drawGraphic(5, 0, 50 - _camera.x / 8);
	drawGraphic(6, 0, 135 - _camera.x / 4);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
