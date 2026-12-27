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
	{"HUMMER", {520, 550}, {520, 550}, 301, 302, 0, 0, 1, 2, "BORROW THE #"},
	{"PALM TREE", {1290, 464}, {1300, 415}, 303, 304, -1, 0, 1, 2, "CLIMB UP THE #"},
	{"O'CONNOR", {564, 575}, {430, 550}, 305, 306, 0, 1, 1, 3, nullptr},
	{"BEACH", {1090, 395}, {200, 0}, 307, 309, 0, 3, 4, 4, nullptr},
	{"HIGHWAY", {1590, 680}, {1600, 700}, 308, 310, 0, 3, 4, 4, nullptr},
	{"BOOK", {370, 568}, {335, 560}, 311, 312, 0, 0, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kCigarHolder, 2, 315, nullptr},
	{kLittleDemon, 3, 322, "GIVE # TO @"},
	{kMetalDetector, 3, 321, nullptr},
	{kChalkboard, 3, 317, "GIVE # TO @"},
	{kAolani, 3, 319, "GIVE # TO @"},
	{kBeerBottle, 3, 316, "GIVE # TO @"},
	{kRope, 3, 313, "GIVE # TO @"},
	{kToolBox, 3, 320, "GIVE # TO @"},
	{kChalk, 3, 317, "GIVE # TO @"},
	{kCoordinates, 3, 318, "GIVE # TO @"},
	{kGPS, 3, 318, "GIVE # TO @"},
	{kPignonPhoto, 6, 314, "PUT # IN THE BOOK"},
	{kSouvenir, 6, 314, "PUT # IN THE BOOK"},
	{kDoctoredPhoto, 6, 314, "PUT # IN THE BOOK"}
};

const Response kResponses[] = {
	{307, 7}, {316, 15}, {317, 16}, {318, 17}, {320, 19}, {321, 20},
	{322, 21}
};

const Topic kTopics[] = {
	{0, 0, 10, 10, 10, true, true},
	{0, 1, 13, 11, 11, false, true},
	{0, 2, 11, 12, 12, true, true},
	{0, 3, 21, 13, 13, false, true},
	{0, 4, 12, 14, 14, false, true},
	{0, 5, 0, 15, 15, false, true},
	{0, 6, 0, 19, 16, false, true},
	{0, 7, 0, 21, 21, false, true},
	{0, 8, 0, 27, 27, false, true},
	{0, 9, 255, 28, 28, true, false},
	{10, 0, 10, 35, 35, true, true},
	{10, 1, 10, 36, 36, true, true},
	{11, 0, 11, 37, 37, true, true},
	{11, 1, 21, 38, 38, true, true},
	{12, 0, 255, 45, 45, true, true},
	{12, 1, 255, 46, 46, true, true},
	{12, 2, 255, 48, 48, true, true},
	{13, 0, 13, 55, 55, true, true},
	{13, 1, 13, 56, 56, true, true},
	{21, 0, 21, 60, 60, true, true},
	{21, 1, 21, 62, 62, true, true},
	{21, 2, 21, 63, 63, true, true},
	{21, 3, 21, 65, 65, false, true},
	{21, 4, 21, 68, 68, false, true},
	{21, 5, 0, 66, 66, true, false}
};

void climbPalm(RunawayEngine &vm) {
	vm.animate(7, 189, 216);
	vm.setPosition(564, 575, 1);
	vm.panTo(576, 0, 900);
	vm.animate(23, 0, 76);
	vm.changeFlag(kSoldierInTree);
	vm.panTo(52, 0, 900);
	vm.setRoomTimer(30000 + 1000 * vm.randomVariant(15));
}

void resumeReading(RunawayEngine &vm) {
	vm.animate(7, 175, 188);
	vm.animate(7, 140, 126);
}

void returnFromPalm(RunawayEngine &vm, bool usedHummer) {
	const Common::Point pos = usedHummer ? Common::Point(773, 462) : vm.position();
	vm.approach(pos.x, pos.y, runawayFacingTo(pos, kHotspots[2].lookAt));
	vm.moveHead(RunawayHeadMovement::kUp, 4);
	if (usedHummer)
		vm.say(2, 9);
	else
		vm.say(30, vm.randomVariant(3));
	vm.delay(1000);
	if (pos != kHotspots[3].approach)
		vm.say(30, 3 + vm.randomVariant(3));
	vm.approach(564, 575, 1);
	vm.panTo(52, 0, 900);
	vm.animate(7, 220, 335);
	vm.changeFlag(kSoldierInTree, 0);
	vm.setPosition(564, 575, 5);
	if (usedHummer) {
		vm.say(2, 10);
		vm.reply(2, 11, 18);
		vm.say(2, 12);
	} else {
		vm.reply(12, 7 + vm.randomVariant(3), 18);
		vm.say(12, 10 + vm.randomVariant(2));
		vm.reply(90, 28, 18);
	}
	resumeReading(vm);
}

void useHummer(RunawayEngine &vm) {
	if (vm.flag(kBrokeBoard)) {
		vm.say(2, 5 + vm.randomVariant(2));
	} else if (!vm.flag(kSoldierInTree)) {
		vm.say(2, vm.randomVariant(2));
	} else if (!vm.flag(kCableOnBoard)) {
		vm.say(2, 2);
	} else {
		vm.say(2, 3);
		vm.approach(520, 550, 7);
		vm.animate(15, 0, 36);
		vm.movie(28);
		vm.animate(17, 0, 37);
		vm.setPosition(520, 550, 3);
		vm.say(2, 4);
		vm.approach(773, 462, 5);
		vm.animate(19, 0, 52);
		vm.receive(kSteelCable, 2, 8);
		vm.changeFlag(kCableOnBoard, 0);
		vm.changeFlag(kBrokeBoard);
		returnFromPalm(vm, true);
	}
}

void speakToSoldier(RunawayEngine &vm) {
	vm.animate(7, 128, 164);
	if (!vm.flag(kMetBeachSoldier)) {
		for (uint i = 0; i < 4; ++i) {
			vm.say(80, i);
			vm.reply(90, i, 18);
		}
		vm.say(80, 4);
		vm.delay(1000);
		vm.setFlag(kMetBeachSoldier);
	}
	vm.say(80, 5);
	vm.reply(90, 5, 18);
	vm.converse();
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301: vm.say(1, vm.flag(kBrokeBoard) ? 2 : vm.randomVariant(2)); break;
	case 302: useHummer(vm); break;
	case 303: case 304:
		if (!vm.flag(kSawPalm)) {
			vm.approach(1290, 464, 0);
			vm.say(3);
			vm.setFlag(kSawPalm);
		} else if (action == 303) {
			vm.say(3, vm.randomVariant(3));
		}
		if (action == 304)
			vm.say(4, vm.randomVariant(vm.flag(kGaveRope) ? 3 : 2));
		break;
	case 305: vm.say(5, vm.randomVariant(3)); break;
	case 306: speakToSoldier(vm); break;
	case 308: vm.say(8, vm.randomVariant(2)); break;
	case 309: case 310:
		if (vm.flag(kSoldierInTree))
			returnFromPalm(vm, false);
		if (action == 309)
			vm.approach(1090, 395, 0);
		else
			vm.approach(1590, 680, 3);
		vm.goTo(action == 309 ? 3159 : 3160);
		break;
	case 311:
		// Brian swaps the photo while O'Connor is distracted by Aolani.
		if (!vm.flag(kReadManual))
			vm.say(10);
		else if (vm.restoredContentEnabled() && vm.flag(kRetrievedAolani))
			vm.say(10, 4);
		else if (vm.flag(kSawPignon))
			vm.say(10, vm.flag(kSawPignon) + vm.randomVariant(2));
		else
			vm.say(10, 2);
		vm.setFlag(kReadManual);
		break;
	case 312:
		if (vm.flag(kSawPignon) == 1) {
			vm.say(11, 3);
			vm.approach(370, 568, 0);
			vm.say(11, 4);
			vm.animate(11, 0, 27);
			vm.receive(kPignonPhoto, 11, 5);
			vm.animate(11, 28, 46);
			vm.say(11, 6);
			vm.changeFlag(kSawPignon, 2);
		} else {
			vm.say(11, vm.randomVariant(2));
		}
		break;
	case 313:
		if (!vm.flag(kKnowsLumberjack)) {
			vm.say(12);
			break;
		}
		vm.say(12, 1);
		vm.approach(564, 575, 5);
		vm.say(12, 2);
		vm.animate(7, 128, 164);
		vm.animate(9, 437, 467);
		vm.animate(9, 468, 478, true);
		vm.reply(12, 3, 18);
		vm.animate(7, 479, 512);
		vm.setPosition(564, 575, 4);
		vm.say(12, 4);
		vm.setPosition(564, 575, 7);
		vm.say(12, 5);
		vm.reply(12, 6, 18);
		vm.queueTake(kRope);
		vm.changeFlag(kGaveRope);
		climbPalm(vm);
		break;
	case 314: vm.say(13, vm.has(kDoctoredPhoto) ? 2 : vm.randomVariant(2)); break;
	case 315:
		if (!vm.flag(kSawPalm)) {
			vm.sayGlobal(25);
		} else if (!vm.flag(kKnowsChalk)) {
			vm.sayGlobal(32, 1);
		} else if (vm.flag(kChalkMould) == 1 || vm.has(kChalk) || vm.flag(kGaveChalk)) {
			vm.sayGlobal(173, 5);
		} else {
			vm.say(14);
			vm.approach(1290, 464, 0);
			vm.animate(13, 0, 62);
			if (vm.flag(kChalkMould) == 2) {
				vm.say(14, 2);
				vm.makeChalk();
			} else {
				vm.changeFlag(kChalkMould, 1);
				vm.say(14, 1);
			}
		}
		break;
	case 319: vm.say(18, vm.flag(kAskedHut) == 2); break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene3090 = {
	kBeachHummer, 1600, 700, 29, {0, 0, 576, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics), performAction
};

void RunawayEngine::enterBeachHummer(uint entry) {
	if (entry == 3092) {
		_position = Common::Point(450, 540);
		_facing = 7;
		say(50);
		reply(50, 1, 18);
		animate(25, 10, 63, true);
		say(50, 2);
		animate(25, 64, 79, true);
		reply(50, 6, 18);
		reply(50, 3, 18);
		animate(27, 10, 45, true);
		say(50, 4);
		animate(27, 46, 56);
		movie(38);
		goTo(7000);
		return;
	}
	_position = Common::Point(1090, 395);
	_facing = 4;
	if (flag(kLostAolani) && !flag(kRetrievedAolani)) {
		approach(1080, 470, 4);
		say(0, 1);
		approach(370, 568, 1);
		say(0, 2);
		animate(7, 128, 164);
		reply(0, 3, 18);
		animate(11, 46, 0);
		setPosition(370, 568, 1);
		queueTake(kDoctoredPhoto);
		animate(7, 374, 391);
		panTo(576, 0, 3000);
		animate(21, 5, 13);
		animate(21, 14, 46, true);
		say(0, 4);
		say(0, 5);
		receive(kAolani, 0, 6);
		animate(21, 69, 90);
		setPosition(1125, 483, 1);
		approach(1125, 483, 5);
		say(0, 7);
		animate(7, 164, 164);
		startWalk(564, 575, 7);
		reply(0, 8, 18);
		waitForWalk();
		say(0, 9);
		for (uint i = 10; i <= 16; i += 2) {
			reply(0, i, 18);
			if (i == 14)
				effect(242);
			say(0, i + 1);
		}
		resumeReading(*this);
		approach(564, 599, 4);
		say(0, 18);
		changeFlag(kRetrievedAolani);
	} else if (flag(kMetBeachSoldier)) {
		approach(1083, 428, 4);
	} else {
		approach(1080, 470, 5);
		say(0);
		approach(564, 575, 5);
		speakToSoldier(*this);
	}
}

void RunawayEngine::talkToBeachSoldier(const Topic &topic) {
	say(80, topic.question);
	reply(90, topic.question == 19 ? 19 + randomVariant(2) : topic.answer, 18);
	switch (topic.question) {
	case 15:
		reply(90, 16, 18);
		say(80, 17);
		reply(90, 17, 18);
		say(80, 18);
		setFlag(kKnowsChalk);
		break;
	case 21:
		for (uint i = 22; i <= 26; ++i) {
			say(80, i);
			reply(90, i, 18);
		}
		setFlag(kAskedGPS);
		break;
	case 28: resumeReading(*this); break;
	case 36:
		setFlag(kKnowsLumberjack);
		enableQuestion(11);
		break;
	case 38:
		setFlag(kAskedPignon);
		enableQuestion(13);
		break;
	case 45: case 46: case 48:
		if (topic.question == 46)
			say(80, 47);
		climbPalm(*this);
		break;
	case 56: case 63:
		say(80, topic.question + 1);
		reply(90, topic.question + 1, 18);
		break;
	case 60: case 68:
		animate(7, 175, 188);
		animate(7, 392, 420);
		movie(36);
		animate(7, 427, 436);
		animate(7, 405, 392);
		animate(7, 141, 164);
		if (topic.question == 60) {
			say(80, 61);
			reply(90, 61, 18);
			changeFlag(kSawPignon);
			enableQuestion(65);
			enableQuestion(68);
		}
		break;
	default:
		break;
	}
}

void RunawayEngine::advanceBeachHummer() {
	if (_entry == 3092)
		return;
	if (flag(kSoldierInTree) && !_inventory && canSaveGameStateCurrently()) {
		_roomTimer -= MIN<uint32>(80, _roomTimer);
		if (!_roomTimer)
			returnFromPalm(*this, false);
	}
	if (_animation == 7 || _npcFrame >= 128 || flag(kSoldierInTree))
		return;

	// O'Connor reverses the two short gestures, but plays the page turns through.
	if (!_npcFrame) {
		const uint pick = randomVariant(100);
		_npcFrame = pick < 25 ? 14 : pick < 40 ? 47 : pick < 50 ? 88 : pick < 60 ? 106 : 0;
		_npcDirection = 1;
		_npcHold = 0;
	} else if (_npcHold) {
		--_npcHold;
	} else if (_npcFrame == 105 || _npcFrame == 127 || (_npcDirection < 0 && (_npcFrame == 15 || _npcFrame == 47))) {
		_npcFrame = 0;
	} else {
		_npcFrame += _npcDirection;
		if (_npcFrame == 20 || _npcFrame == 53)
			_npcDirection = -1;
		if (_npcFrame == 53)
			_npcHold = 5 + randomVariant(10);
		if (_npcFrame == 97 || _npcFrame == 118)
			_audio.playEffect(68 + randomVariant(2));
	}
}

void RunawayEngine::drawBeachHummer() {
	const uint bank = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	if (_entry == 3092) {
		// O'Connor advances to frame 90 as Brian starts moving on frame 10.
		uint soldier = bank == 27 ? 80 + frame : bank == 25 ? frame : 0;
		if (!_animation && _npcSpeaking && (soldier == 0 || soldier == 79))
			soldier += mouth;
		drawGraphic(5, soldier < 21);
		drawGraphic(25, soldier);
		drawGraphic(27, bank == 27 ? frame : !_npcSpeaking ? mouth : 0);
		return;
	}
	const bool away = flag(kSoldierInTree) || bank == 23;
	if (flag(kCableOnBoard) && bank == 17)
		drawGraphic(19, 52);
	const uint pose = _animation == 7 ? frame : _npcFrame;
	drawGraphic(5, away || (pose >= 143 && pose < 183) || (pose >= 189 && pose < 392) || pose >= 437);
	if (bank == 11 && flag(kLostAolani)) {
		drawGraphic(7, frame > 37 ? 164 : 373 - frame);
	} else if (_animation == 7) {
		drawGraphic(7, frame);
	} else if (bank == 9) {
		drawGraphic(7, frame < 468 ? frame : 468 + (_npcSpeaking ? mouth : 0));
	} else if (!away) {
		drawGraphic(7, _npcFrame == 164 && _npcSpeaking ? 164 + mouth : _npcFrame);
	}
	if (bank == 23)
		drawGraphic(23, frame);
	if (bank && bank != 7 && bank != 23)
		drawGraphic(bank, bank == 21 && frame == 46 && !_npcSpeaking ? 46 + mouth : frame);
	else
		drawBrian();
	if (walkZone(_position) == 4)
		drawGraphic(4);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
