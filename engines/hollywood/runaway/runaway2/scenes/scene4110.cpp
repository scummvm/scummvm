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
	{"ROOM", {607, 287}, {820, 280}, 301, 302, 0, 3, 4, 4, "LEAVE DECK"},
	{"RUTGER", {343, 300}, {230, 230}, 303, 304, 0, 1, 3, 3, nullptr},
	{"BROOM", {129, 413}, {92, 392}, 305, 306, 0, 0, 1, 2, nullptr},
	{"GARDENING SUPPLIES", {418, 300}, {482, 260}, 307, 308, 1, 1, 1, 2, nullptr},
	{"DECK", {806, 447}, {1030, 600}, 309, 310, 0, 1, 4, 4, nullptr},
	{"REFRIGERATOR", {200, 350}, {110, 337}, 311, 312, 1, 1, 1, 2, "OPEN #"},
	{"LIFE PRESERVER", {449, 289}, {472, 234}, 313, 314, 1, 0, 1, 2, nullptr},
	{"BONG", {}, {350, 245}, 315, 316, 0, 0, 1, 2, nullptr},
	{"HELMET", {248, 294}, {223, 273}, 317, 318, 0, 0, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kHelmet, 2, 321, "RETURN # TO @"},
	{kBroom, 2, 338, "GET IN BROOM FIGHT WITH RUTGER"},
	{kTube, 2, 336, "GIVE # TO @"},
	{kTubes, 2, 336, "GIVE # TO @"},
	{kHose, 2, 336, "GIVE # TO @"},
	{kSand, 2, 334, "RETURN # TO @"},
	{kJugs, 2, 333, "GIVE # TO @"},
	{0, 2, 337, "GIVE # TO @"},
	{kSand, 4, 323, "PUT SAND INTO THE PLANTERS"},
	{kBroom, 5, 325, "SWEEP THE DECK"},
	{kJugs, 6, 327, "PUT # IN THE REFRIGERATOR"},
	{0, 6, 328, "PUT # IN THE REFRIGERATOR"},
	{kTube, 8, 331, "LENGTHEN THE MOUTHPIECE OF THE BONG"},
	{kTubes, 8, 331, "LENGTHEN THE MOUTHPIECE OF THE BONG"},
	{kHose, 8, 331, "LENGTHEN THE MOUTHPIECE OF THE BONG"},
	{kJugs, 8, 332, "EMPTY # INTO THE @"},
	{kBroom, 9, 340, nullptr},
	{kHose, 9, 340, nullptr},
	{kTrident, 9, 340, nullptr}
};

const Response kResponses[] = {
	{321, 21}, {323, 23}, {325, 25}, {334, 34}, {336, 36}, {338, 38}
};

const Topic kTopics[] = {
	{0, 0, 255, 15, 255, true, true},
	{0, 1, 0, 16, 16, true, true},
	{0, 2, 10, 17, 17, false, true},
	{0, 3, 0, 18, 18, false, true},
	{0, 4, 11, 19, 19, true, true},
	{0, 5, 11, 20, 20, false, true},
	{0, 6, 20, 21, 21, false, true},
	{0, 7, 0, 22, 22, false, true},
	{0, 8, 255, 24, 24, true, false},
	{10, 0, 10, 30, 30, true, true},
	{10, 1, 10, 31, 31, true, true},
	{10, 2, 0, 32, 32, true, true},
	{10, 3, 0, 33, 33, true, false},
	{11, 0, 11, 40, 40, true, true},
	{11, 1, 11, 41, 41, true, true},
	{11, 2, 11, 42, 42, false, true},
	{11, 3, 11, 43, 43, false, true},
	{11, 4, 11, 44, 44, false, true},
	{11, 5, 0, 45, 45, true, false},
	{20, 0, 0, 50, 50, true, false},
	{20, 1, 0, 52, 50, true, false},
	{20, 2, 255, 53, 53, true, false},
	{30, 0, 255, 60, 60, true, false},
	{30, 1, 0, 61, 50, true, false},
	{30, 2, 0, 62, 50, true, false},
	{40, 0, 0, 63, 50, true, false},
	{40, 1, 0, 64, 50, true, false},
	{40, 2, 255, 65, 65, true, false},
	{90, 0, 90, 81, 81, true, true},
	{90, 1, 90, 82, 81, false, true},
	{90, 2, 90, 83, 83, true, true},
	{90, 3, 90, 84, 84, false, true},
	{90, 4, 255, 85, 85, true, false}
};

void crossDeck(RunawayEngine &vm) {
	static const int steps[] = {1500, 1300, 1200, 1100};
	for (int x : steps) {
		vm.delay(300);
		vm.footstep(5, x, 80);
	}
}

void slipOnDeck(RunawayEngine &vm) {
	vm.effect(122);
	vm.delay(1300);
	vm.effect(123);
	vm.reply(10, 1, 12);
	crossDeck(vm);
	vm.animate(9, 0, 22);
	vm.setPosition(806, 447, 7);
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301: case 303: case 313: case 314:
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 302: vm.approach(740, 284, 2); vm.goTo(4092); break;
	case 304:
		if (vm.flag(kCleaning)) {
			vm.say(4);
			vm.reply(4, 1);
			vm.say(4, 2);
			vm.reply(4, 3);
			vm.say(4, 4);
		} else {
			vm.say(80, 8);
			vm.reply(90, 7);
			vm.converse();
		}
		break;
	case 305:
		if (!vm.flag(kSawBroom))
			vm.approach(129, 413, 7);
		vm.say(5, vm.restoredContentEnabled() && vm.flag(kSawBroom) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawBroom);
		break;
	case 306:
		vm.say(6);
		vm.approach(129, 413, 7);
		vm.reach(5, 5);
		vm.changeFlag(kTookBroom);
		vm.receive(kBroom, 6, 1);
		break;
	case 307: case 308:
		if (vm.flag(kTookSand)) {
			vm.say(action - 300, action == 307 ? 8 : vm.randomVariant(2));
			break;
		}
		vm.say(7);
		vm.reply(7, 1);
		vm.say(7, 2);
		vm.reply(7, 3);
		vm.say(7, 4);
		vm.reply(7, 5);
		vm.say(7, 6);
		vm.approach(418, 300, 1);
		vm.reach(4, 0);
		vm.changeFlag(kTookSand);
		vm.receive(kSand, 7, 7);
		break;
	case 309:
		if (vm.flag(kReturnedFromTank) && !vm.flag(kNeedMagnets))
			vm.say(9, 3);
		else if (vm.flag(kHatchesOpen))
			vm.say(9, 2);
		else
			vm.say(9, vm.flag(kTriedDeckEdge) ? vm.randomVariant(2) : 0);
		break;
	case 310:
		if (vm.flag(kMagnetRequest) == 2) {
			if (vm.flag(kHatchesOpen) && !vm.flag(kCheckedDeckHatch)) {
				vm.say(10, 6);
				vm.animate(7, 0, 19);
				vm.reply(10, 1, 12);
				vm.setFlag(kCheckedDeckHatch);
				vm.goTo(4141);
			} else {
				vm.say(10, 3);
			}
		} else if (vm.flag(kTriedDeckEdge) && vm.randomVariant(4)) {
			vm.say(10, 3);
		} else {
			vm.say(10, vm.flag(kTriedDeckEdge) ? 4 : 0);
			vm.animate(7, 0, 19);
			if (!vm.flag(kTriedDeckEdge))
				crossDeck(vm);
			slipOnDeck(vm);
			vm.approach(806, 447, 4);
			vm.say(10, vm.flag(kTriedDeckEdge) ? 5 : 2);
			vm.setFlag(kTriedDeckEdge);
		}
		break;
	case 311: case 312:
		if (!vm.flag(kSawFridge)) {
			vm.moveHead(RunawayHeadMovement::kDown, 2);
			vm.say(11);
			vm.setFlag(kSawFridge);
			if (action == 312)
				vm.delay(1000);
		} else if (action == 311) {
			if (vm.randomVariant(2))
				vm.say(11);
			else
				vm.sayGlobal(19, 1);
		}
		if (action == 312)
			vm.say(12);
		break;
	case 315:
		vm.say(15, vm.flag(kSawBong) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawBong);
		break;
	case 316: vm.say(16, vm.yachtVerb()); break;
	case 317:
		vm.say(17, vm.flag(kDivePlan) != 0);
		vm.setFlag(kSawHelmet);
		break;
	case 318:
		if (!vm.flag(kTriedHelmet)) {
			if (!vm.flag(kSawHelmet))
				vm.say(17, vm.flag(kDivePlan) != 0);
			vm.say(18);
			vm.reply(18, 1);
			vm.say(18, 2);
			vm.reply(18, 3);
			vm.setFlag(kTriedHelmet);
		} else {
			vm.say(18, 4 + vm.randomVariant(2));
		}
		break;
	case 327:
		if (vm.flag(kJugContents))
			vm.sayGlobal(2);
		else
			vm.say(27);
		break;
	case 332: vm.sayGlobal(vm.flag(kJugContents) ? 2 : 301); break;
	case 333: vm.sayGlobal(vm.flag(kJugContents) ? 10 : 300); break;
	case 328: {
		const uint pick = vm.randomVariant(4);
		if (pick < 2)
			vm.sayGlobal(28);
		else if (pick == 2)
			vm.sayGlobal(1, vm.randomVariant(3));
		else
			vm.sayGlobal(32, vm.randomVariant(2));
		break;
	}
	case 331: vm.say(28); break;
	case 337: vm.sayGlobal(10); break;
	case 340:
		if (vm.flag(kTriedHelmet))
			vm.say(40);
		else
			vm.sayGlobal(26);
		break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene4110 = {
	kDeck, 1024, 600, 18, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics), performAction
};

void RunawayEngine::hearBanging() {
	if (!flag(kDeckDoor) || flag(kHeardBanging))
		return;

	setFlag(kHeardBanging);
	if (!_restoredContent)
		effect(120);
	approach(343, 300, 6);
	if (_restoredContent) {
		// The unfinished question about TV signals is in the wheelhouse speech bank.
		_commands.push({kSay, 40960000});
		_commands.push({kReply, 40960010, 35});
		_commands.push({kSay, 40960020});
		effect(120);
	}
	say(60);
	reply(60, 1);
	reply(60, 2);
	say(60, 3);
	reply(60, 4);
	say(60, 5);
	reply(60, 6);
	approach(189, 367, 1);
	animate(16, 0, 42);
	say(60, 7);
	delay(2000);
	reply(60, 8, 29);
	effect(121);
	animate(16, 52, 71);
	setPosition(189, 367, 1);
}

void RunawayEngine::enterDeck(uint entry) {
	_npcHold = 6 + randomVariant(15);
	_position = Common::Point(343, 300);
	_facing = 6;
	switch (entry) {
	case 4111:
		_position = Common::Point(748, 282);
		if (flag(kMetRutger)) {
			hearBanging();
			approach(450, 320, 6);
		} else {
			approach(343, 300, 6);
			for (uint i = 0; i <= 5; ++i) {
				say(80, i);
				reply(90, i);
			}
			fadeRoom(5000, false, true);
			goTo(4060);
		}
		break;
	case 4112:
		_position = Common::Point(806, 447);
		_facing = 7;
		animate(9, 0, 0);
		slipOnDeck(*this);
		setFlag(kTriedDeckEdge);
		if (!flag(kReturnedFromTank)) {
			approach(806, 447, 4);
			say(0);
			reply(0, 1, 30);
			approach(607, 287, 2);
			setFlag(kReturnedFromTank);
			goTo(4092);
		} else {
			hearBanging();
		}
		break;
	case 4113: case 4114:
		_npcFrame = 89;
		_npcTalking = true;
		fadeRoom(500, true);
		if (entry == 4113) {
			say(80, 6);
			reply(90, 6);
			say(80, 7);
			reply(90, 7);
			setFlag(kMetRutger);
		}
		converse();
		break;
	}
}

void RunawayEngine::talkToRutger(const Topic &topic) {
	switch (topic.question) {
	case 15:
		reply(90, 5);
		fadeRoom(5000, false, true);
		goTo(4060);
		return;
	case 19: setFlag(kAskedHelmet); break;
	case 41: setFlag(kAskedBet); break;
	case 43: setFlag(kRequestedHelmet); break;
	case 50: case 52: case 61: case 62: case 63: case 64: say(80, 51); break;
	case 53: case 60:
		say(80, 54);
		approach(345, 350, 4);
		say(80, 55);
		setFlag(topic.question == 53 ? kFirstReply : kSecondReply);
		break;
	case 65:
		say(80, 66);
		reply(90, 66);
		say(80, 67);
		reply(90, 67);
		say(80, 68);
		approach(248, 294, 7);
		reach(4, 0);
		changeFlag(kTookHelmet);
		receive(kHelmet, 80, 69);
		checkDive(kHelmet);
		break;
	case 81: setFlag(kCalledNames); break;
	case 82: if (!flag(kTookHelmet)) reply(90, 82); break;
	case 85: setFlag(kRutgerFollowUp); break;
	}
	if (_page == 255 && topic.page != 90 && topic.question != 65 && !flag(kRutgerGoodbye)) {
		approach(450, 320, 6);
		say(80, 80);
		approach(343, 300, 6);
		converse(90);
	}
}

void RunawayEngine::advanceRutger() {
	if (_npcFrame == 32 || _npcFrame == 77) {
		if (_npcTalking) {
			_npcFrame = 78;
		} else if (_npcFrame == 77) {
			_npcFrame = 0;
			_npcHold = 6 + randomVariant(15);
		} else if (_npcHold) {
			--_npcHold;
			_npcFrame = 0;
		} else {
			_npcFrame = 33;
		}
	} else if (_npcFrame == 89) {
		if (!_npcTalking)
			_npcFrame = 111;
		else if (_dialogue && !randomVariant(50))
			_npcFrame = 100;
	} else if (_npcFrame >= 100 && _npcFrame <= 110) {
		if (_npcFrame == 110 || !_dialogue)
			_npcDirection = -1;
		if (_npcFrame == 100 && _npcDirection < 0) {
			_npcDirection = 1;
			_npcFrame = 89;
		} else {
			_npcFrame += _npcDirection;
		}
	} else if (++_npcFrame == 127) {
		_npcFrame = 0;
		_npcHold = 6 + randomVariant(15);
	}
}

void RunawayEngine::drawDeck() {
	const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	const bool speaking = _npcSpeaking && _speechColor == 35 && _speechIndex >= 0;
	if (flag(kTookBroom))
		drawGraphic(14);
	if (flag(kTookSand))
		drawGraphic(15);
	if (flag(kTookHelmet))
		drawGraphic(13);
	drawGraphic(11, speaking ? 89 + mouth : _npcFrame);
	if (!_animation && _heldAnimation == 16 && _heldFrame == 42 && !_npcSpeaking)
		drawGraphic(16, 42 + mouth);
	else
		drawActor();
	const byte zone = walkZone(_position);
	if (zone == 4 || zone == 5)
		drawGraphic(5);
	drawGraphic(4);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
