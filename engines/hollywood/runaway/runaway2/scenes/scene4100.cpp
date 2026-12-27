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
	{"HALLWAY", {0, 480}, {0, 550}, 301, 302, 0, 3, 4, 4, nullptr},
	{"SATURN", {1115, 515}, {1300, 465}, 303, 304, 0, 1, 3, 3, nullptr},
	{"MUG", {1067, 496}, {1075, 453}, 305, 306, 0, 1, 1, 2, "TAKE A PEN FROM THE MUG"},
	{"SKETCH PAD", {1115, 515}, {1300, 515}, 307, 308, 0, 0, 1, 2, nullptr},
	{"STATUE", {595, 416}, {595, 416}, 309, 310, 0, 1, 1, 2, nullptr},
	{"WHAT MAY BE A NEW INVENTION BY SATURN", {1115, 515}, {1300, 515}, 311, 312, 0, 0, 1, 2, nullptr},
	{"STRANGE YELLOW DEVICE", {1115, 515}, {1300, 465}, 313, 314, 0, 0, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kHelmet, 2, 320, "GIVE # TO @"},
	{kTubes, 2, 334, "GIVE # TO @"},
	{kHose, 2, 320, "GIVE # TO @"},
	{kJugs, 2, 336, "GIVE # TO @"},
	{kHourglass, 2, 322, "GIVE # TO @"},
	{kTrident, 2, 339, "GIVE # TO @"},
	{kWatchFork, 2, 321, "GIVE # TO @"},
	{kSketchPad, 2, 323, "GIVE # TO @"},
	{kArticle, 2, 320, "GIVE # TO @"},
	{kMagnets, 2, 335, "GIVE # TO @"},
	{kMarker, 2, 323, "GIVE # TO @"},
	{0, 2, 325, "GIVE # TO @"},
	{kSand, 3, 327, "FILL THE MUG WITH SAND"},
	{kSaw, 3, 333, nullptr},
	{kMarker, 3, 328, "LEAVE THE MARKER PEN WHERE IT WAS"},
	{kSaw, 4, 333, nullptr},
	{kMarker, 4, 338, nullptr},
	{kHelmet, 5, 329, "PUT # ONTO @"},
	{kTube, 5, 330, "PUT # ONTO @"},
	{kTubes, 5, 330, "PUT # ONTO @"},
	{kHose, 5, 330, "PUT # ONTO @"},
	{kTrident, 5, 331, nullptr},
	{kSaw, 5, 333, nullptr},
	{kSaw, 6, 333, nullptr},
	{kSaw, 7, 333, nullptr}
};

const Response kResponses[] = {
	{301, 1}, {320, 20}, {323, 23}, {327, 27}, {329, 29}, {330, 30}, {335, 35}, {338, 38}, {339, 39}
};

const Topic kTopics[] = {
	{0, 0, 10, 10, 10, true, true},
	{0, 1, 11, 11, 11, true, true},
	{0, 2, 0, 12, 12, false, true},
	{0, 3, 12, 15, 15, true, true},
	{0, 4, 13, 16, 16, false, true},
	{0, 5, 20, 17, 17, false, true},
	{0, 6, 0, 18, 18, false, true},
	{0, 7, 255, 21, 21, true, false},
	{10, 0, 10, 30, 30, true, true},
	{10, 1, 10, 31, 31, false, true},
	{10, 2, 0, 32, 32, true, false},
	{11, 0, 11, 35, 35, true, true},
	{11, 1, 11, 44, 44, true, true},
	{11, 2, 11, 45, 45, true, true},
	{11, 3, 0, 47, 255, true, false},
	{12, 0, 12, 50, 50, true, true},
	{12, 1, 12, 51, 51, true, true},
	{12, 2, 12, 52, 52, true, true},
	{12, 3, 0, 54, 54, true, false},
	{13, 0, 13, 60, 60, true, true},
	{13, 1, 13, 61, 61, true, true},
	{13, 2, 13, 62, 62, true, true},
	{13, 3, 0, 63, 63, true, false},
	{20, 0, 0, 70, 70, true, true},
	{20, 1, 255, 72, 72, true, true},
	{20, 2, 0, 75, 70, true, true},
	{30, 0, 0, 80, 70, true, true},
	{30, 1, 255, 81, 81, true, true},
	{30, 2, 0, 84, 70, true, true}
};

void askAboutDevice(RunawayEngine &vm, bool alternateIntro = false) {
	if (!vm.flag(kSawDevice)) {
		if (alternateIntro) {
			vm.say(0);
			vm.reply(0, 1);
			vm.say(0, 2);
		} else {
			vm.say(4);
			vm.reply(4, 1);
		}
		vm.delay(400);
		vm.reply(4, 2);
		vm.say(4, 3);
		vm.reply(4, 4);
		vm.setFlag(kSawDevice);
	} else if (vm.randomVariant(2)) {
		vm.say(4, 5);
		vm.reply(4, 2);
	} else {
		vm.say(4, 6);
		vm.reply(4, 7);
	}
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 302:
		vm.approach(250, 480, 6);
		vm.effect(30);
		vm.goTo(4123);
		break;
	case 303: vm.say(3, vm.randomVariant(2)); break;
	case 304:
		if (!vm.flag(kCleaning)) {
			vm.say(80, 8);
			vm.reply(90, 8);
			vm.converse();
		} else {
			askAboutDevice(vm);
		}
		break;
	case 305:
		vm.say(5, vm.flag(kSawMug));
		vm.setFlag(kSawMug);
		break;
	case 306:
		if (!vm.flag(kTookMarker)) {
			vm.say(6);
			vm.approach(1067, 496, 1);
			vm.say(6, 1);
			vm.reply(6, 2);
			vm.approach(1067, 496, 0);
			vm.reach(5, 0);
			vm.changeFlag(kTookMarker);
			vm.receive(kMarker, 6, 3);
		} else {
			vm.say(6, 4 + vm.randomVariant(2));
		}
		break;
	case 307: vm.say(7, vm.flag(kAskedPad) != 0); break;
	case 308:
		if (vm.flag(kAskedPad) == 2) {
			vm.say(8, 12);
			break;
		}
		if (vm.flag(kAskedPad) && !vm.flag(kAskedLunch) && vm.randomVariant(2)) {
			vm.say(8, 6);
			break;
		}
		if (!vm.flag(kAskedPad) || !vm.flag(kAskedLunch)) {
			vm.say(8, vm.flag(kAskedPad) ? 4 : 0);
			vm.approach(1115, 515, 1);
			vm.say(8, vm.flag(kAskedPad) ? 5 : 1);
			if (!vm.flag(kAskedPad) || vm.randomVariant(2)) {
				vm.reply(8, 2);
				vm.delay(vm.flag(kAskedPad) ? 2000 : 500);
			}
			vm.reply(8, 3);
			vm.setFlag(kAskedPad);
		}
		if (vm.flag(kAskedLunch)) {
			vm.approach(1115, 515, 1);
			vm.say(8, 7);
			vm.reply(8, 8);
			vm.say(8, 9);
			vm.reply(8, 10);
			vm.say(8, 11);
			vm.setFlag(kAskedPad, 2);
		}
		break;
	case 309:
		vm.say(9, vm.flag(kTookTrident) ? 2 : vm.flag(kSawStatue));
		vm.setFlag(kSawStatue);
		break;
	case 310:
		if (vm.flag(kTookTrident)) {
			if (vm.randomVariant(2))
				vm.sayGlobal(7);
			else {
				vm.say(10);
				vm.delay(400);
				vm.say(10, 3);
			}
			break;
		}
		if (!vm.flag(kSawStatue)) {
			vm.say(9);
			vm.setFlag(kSawStatue);
		}
		vm.say(10);
		vm.delay(700);
		vm.say(10, 1);
		vm.reach(5, 0);
		vm.changeFlag(kTookTrident);
		vm.receive(kTrident, 10, 2);
		break;
	case 311:
		vm.say(11, vm.flag(kSawDevice));
		if (!vm.flag(kSawDevice)) {
			vm.approach(1115, 515, 1);
			askAboutDevice(vm, vm.restoredContentEnabled());
		}
		break;
	case 312:
		if (!vm.flag(kSawDevice)) {
			vm.say(12, 10);
		} else if (vm.flag(kMagnetRequest) < 2) {
			if (vm.flag(kAskedMagnets)) {
				vm.say(12, 3);
				if (vm.restoredContentEnabled())
					vm.say(12, 4);
			} else {
				vm.approach(1115, 515, 1);
				vm.say(12);
				vm.reply(12, 1);
				vm.say(12, 2);
				vm.setFlag(kAskedMagnets);
			}
		} else {
			vm.approach(1115, 515, 1);
			vm.say(12, vm.flag(kAskedMagnets) ? 5 : 11);
			vm.reply(12, 6);
			vm.approach(1179, 531, 1);
			vm.reach(5, 0);
			vm.changeFlag(kTookMagnets);
			vm.receive(kMagnets, 12, 7);
			if (vm.flag(kAskedMagnets)) {
				vm.say(12, 8);
				vm.reply(12, 9);
			}
		}
		break;
	case 313:
		vm.say(13, vm.flag(kAskedSub));
		if (vm.flag(kAskedSub)) {
			vm.approach(vm.position().x, vm.position().y, 4);
			vm.say(13, 2);
		}
		break;
	case 314: vm.say(14, vm.randomVariant(2)); break;
	case 321:
		if (vm.flag(kAskedPad) != 2) {
			vm.sayGlobal(10);
			break;
		}
		vm.say(21);
		vm.approach(1115, 515, 1);
		vm.say(21, 1);
		vm.animate(23, 0, 0);
		vm.animate(23, 0, 13);
		vm.reply(21, 2);
		vm.say(21, 3);
		vm.movie(63);
		vm.animate(7, 23, 23);
		vm.say(21, 11);
		vm.reply(21, 12);
		vm.reply(21, 13);
		vm.animate(7, 177, 185);
		vm.animate(7, 186, 200, true);
		vm.fadeRoom(500, false);
		vm.delay(1000);
		vm.animate(7, 205, 217, true);
		vm.fadeRoom(500, true);
		vm.setPosition(1115, 515, 1);
		vm.say(21, 20);
		vm.reply(21, 21);
		vm.say(21, 22);
		vm.reply(21, 23);
		vm.approach(1182, 549, 1);
		vm.reach(5, 3);
		vm.queueTake(kWatchFork);
		vm.changeFlag(kTookPad);
		vm.receive(kSketchPad, 21, 24);
		break;
	case 322: vm.say(22); break;
	case 325: vm.sayGlobal(11, 2); break;
	case 328: case 331: vm.sayGlobal(21); break;
	case 333:
		if (vm.randomVariant(2))
			vm.sayGlobal(2);
		else
			vm.sayGlobal(14, vm.randomVariant(3));
		break;
	case 334: vm.sayGlobal(26); break;
	case 336:
		if (vm.flag(kJugContents) == 2)
			vm.say(22);
		else
			vm.sayGlobal(vm.flag(kJugContents) ? 26 : 300);
		break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene4100 = {
	kWorkshop, 1828, 600, 25, {100, 0, 704, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics), performAction
};

void RunawayEngine::enterWorkshop(uint entry) {
	_position = Common::Point(1115, 515);
	_facing = 1;
	if (entry == 4102) {
		fadeRoom(500, true);
		reply(0, 3);
		say(0, 4);
		reply(0, 5);
	} else if (entry == 4101) {
		_position = Common::Point(220, 480);
		_facing = 3;
		effect(30);
		approach(320, 500, 3);
		if (flag(kMetRutger) && !flag(kMetSaturn)) {
			say(80);
			approach(1115, 515, 1);
			for (uint i = 1; i <= 4; ++i) {
				say(80, i);
				reply(90, i);
			}
			setFlag(kMetSaturn);
			converse();
		}
	}
}

void RunawayEngine::talkToSaturn(const Topic &topic) {
	switch (topic.question) {
	case 12:
		setFlag(kAskedSaturnAboutJoshua);
		if (topic.answer == 12) {
			say(80, 13);
			reply(90, 13);
		}
		break;
	case 15: setFlag(kAskedSub); break;
	case 35:
		say(80, 36);
		delay(3000);
		say(80, 37);
		reply(90, 37);
		say(80, 38);
		animate(7, 128, 148);
		reply(90, 38);
		animate(7, 159, 168);
		reply(90, 39);
		reply(90, 40);
		animate(7, 170, 175);
		setPosition(1115, 515, 1);
		reply(90, 41);
		say(80, 42);
		reply(90, 42);
		say(80, 43);
		reply(90, 43);
		if (!flag(kDivePlan))
			setFlag(kDivePlan);
		break;
	case 45:
		if (_restoredContent) {
			say(80, 46);
			reply(90, 46);
		}
		break;
	case 70: case 75: case 80: case 84: say(80, 71); break;
	case 72:
		say(80, 73);
		approach(320, 500, 5);
		say(80, 74);
		setFlag(kFirstMessage);
		break;
	case 81:
		say(80, 82);
		reply(90, 82);
		say(80, 83);
		setFlag(kSecondMessage);
		break;
	}
	if (_page == 255 && flag(kDivePlan) == 1) {
		say(80, 25);
		reply(90, 25);
		setFlag(kDivePlan, 2);
	}
}

void RunawayEngine::advanceSaturn() {
	if (!flag(kMetRutger) || _animation == 7 || _heldAnimation == 7)
		return;

	// Saturn works on the table, welds behind his mask, or prepares magnets.
	// Each activity has its own transition to and from a speaking pose.
	if (_npcFrame == 23 || _npcFrame == 89 || _npcFrame == 243) {
		if (!_npcTalking) {
			_npcDirection = -1;
			--_npcFrame;
		}
	} else if (_npcDirection < 0) {
		if (_npcFrame == 20 || _npcFrame == 86 || _npcFrame == 240) {
			_npcFrame = _npcFrame == 20 ? 0 : _npcFrame == 86 ? 60 : 220;
			_npcDirection = 1;
		} else {
			--_npcFrame;
		}
	} else if (_npcFrame == 0) {
		if (_npcTalking)
			_npcFrame = 20;
		else if (randomVariant(2))
			_npcFrame = randomVariant(5) < 2 ? 1 : 36;
	} else if (_npcFrame == 60) {
		if (_npcTalking)
			_npcFrame = 86;
		else if (randomVariant(5) < 3)
			_npcFrame = randomVariant(3) ? 103 : 61;
	} else if (_npcFrame == 220) {
		_npcFrame = _npcTalking ? 240 : 221;
	} else if (_npcFrame == 18 || _npcFrame == 126) {
		_npcFrame = 0;
	} else if (_npcFrame == 83) {
		_npcFrame = 60;
	} else if (_npcFrame == 239) {
		_npcFrame = 220;
	} else {
		switch (_npcFrame) {
		case 10: _audio.playEffect(76 + randomVariant(2)); break;
		case 5: case 13: if (randomVariant(5)) _audio.playEffect(73); break;
		case 61: _audio.playEffect(70 + randomVariant(3)); break;
		case 112: _audio.playEffect(79); break;
		case 119: _audio.playEffect(78); break;
		}
		++_npcFrame;
	}
}

void RunawayEngine::drawWorkshop() {
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	if (_position.y < 440)
		drawActor();
	drawGraphic(5);
	if (flag(kTookTrident))
		drawGraphic(9);
	if (flag(kMetRutger)) {
		uint saturn = anim == 7 ? frame : _npcFrame;
		const bool fork = anim == 7 && (frame == 23 || (frame >= 177 && frame < 189));
		const bool working = anim == 7 && frame >= 177;
		if (_npcSpeaking && (saturn == 23 || saturn == 89 || saturn == 148 || saturn == 243))
			saturn += mouth;
		drawGraphic(21, flag(kTookMarker) ? 2 : 1);
		drawGraphic(7, saturn);
		if (saturn >= 61 && saturn <= 83)
			drawGraphic(10, saturn - 60);
		if (!flag(kCleaning) && !working) {
			drawGraphic(14, 1);
			if (!flag(kTookPad))
				drawGraphic(12, 1);
		}
		if (fork)
			drawGraphic(16, 1);
		if (flag(kMagnetRequest) && !flag(kTookMagnets))
			drawGraphic(19, flag(kMagnetRequest));
	}
	drawGraphic(18);
	if (anim == 7)
		drawBrian();
	else if (!_animation && anim == 23 && !_npcSpeaking && _speechIndex >= 0)
		drawGraphic(23, 14 + mouth);
	else if (_position.y >= 440)
		drawActor();
	drawGraphic(4, 0, 50 - _camera.x / 2);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
