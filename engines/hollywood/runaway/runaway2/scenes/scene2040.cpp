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
	{"LADDER", {541, 807}, {515, 780}, 301, 302, 0, 1, 4, 4, "GO UP TO THE CABIN"},
	{"PROFESSOR SIMON'S HOUSE", {1010, 850}, {1010, 850}, 303, 304, 0, 3, 4, 4, "GO TO PROFESSOR SIMON'S HOUSE"},
	{"FROZEN RIVER", {730, 894}, {520, 5000}, 305, 306, 0, 3, 4, 4, nullptr},
	{"AXE", {147, 681}, {70, 710}, 307, 308, 0, 0, 1, 2, nullptr},
	{"PART OF THE FOREST ARCHIBALD CAME FROM", {826, 781}, {735, 690}, 309, 310, 0, 0, 1, 4, nullptr},
};

const ItemAction kItems[] = {
	{kFirewood, 4, 312, "CUT # WITH @"},
	{kWhistle, 5, 313, "CALL ARCHIBALD"},
	{kSalmon, 4, 314, "CUT # WITH @"},
	{kOilCan, 5, 315, "THROW OIL ON THE GROUND TO MAKE ARCHIBALD SLIP"},
	{kNoItem, 4, 311, "CUT # WITH @"},
};

const Hotspot kRoofHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"DOOR", {381, 465}, {415, 425}, 301, 302, 0, 1, 4, 4, "GO INTO THE CABIN"},
	{"LAMP", {487, 428}, {486, 475}, 303, 304, 0, -1, 1, 2, "TURN ON THE #"},
	{"ANEMOMETER", {}, {785, 475}, 305, 306, 0, -1, 1, 2, nullptr},
	{"BARREL", {597, 444}, {640, 475}, 307, 308, 0, 0, 1, 2, nullptr},
	{"PLASTIC TUBE", {597, 444}, {640, 475}, 309, 310, 1, 0, 1, 2, nullptr},
	{"BLEACH", {532, 435}, {544, 475}, 313, 314, 0, 1, 1, 2, nullptr},
};

const ItemAction kRoofItems[] = {
	{kPlasticTube, 4, 312, "LEAVE # ON THE @"},
	{kNoItem, 4, 311, "LEAVE # ON THE @"},
};

const Topic kTopics[] = {
	{0, 1, 10, 10, 10, false, true},
	{0, 2, 0, 11, 11, false, true},
	{0, 3, 0, 12, 12, true, true},
	{0, 4, 11, 13, 13, false, true},
	{0, 5, 30, 14, 14, false, true},
	{0, 6, 21, 15, 15, true, true},
	{0, 7, 0, 16, 16, false, true},
	{0, 8, 12, 17, 17, false, true},
	{0, 9, 255, 19, 19, true, false},
	{10, 0, 10, 20, 20, true, true},
	{10, 1, 10, 21, 21, true, true},
	{10, 2, 10, 22, 22, true, true},
	{10, 3, 10, 23, 23, true, true},
	{10, 4, 0, 24, 24, true, true},
	{11, 0, 11, 25, 25, true, true},
	{11, 1, 11, 26, 26, true, true},
	{11, 2, 20, 27, 27, true, true},
	{11, 3, 11, 29, 29, true, true},
	{12, 0, 12, 30, 30, true, true},
	{12, 1, 12, 31, 31, true, true},
	{12, 2, 255, 32, 32, true, true},
	{12, 3, 255, 33, 33, false, true},
	{20, 0, 20, 34, 34, true, true},
	{20, 1, 20, 35, 35, true, true},
	{20, 2, 30, 36, 36, true, true},
	{20, 3, 31, 37, 37, true, true},
	{21, 0, 21, 38, 38, false, true},
	{21, 1, 21, 39, 39, true, true},
	{21, 2, 21, 40, 40, true, true},
	{21, 3, 21, 41, 41, true, true},
	{21, 4, 21, 42, 42, true, true},
	{21, 5, 0, 43, 43, true, true},
	{30, 0, 30, 51, 51, false, true},
	{30, 1, 30, 52, 52, false, true},
	{30, 2, 30, 53, 53, false, true},
	{30, 3, 30, 54, 54, false, true},
	{30, 4, 20, 55, 55, true, true},
	{31, 0, 31, 57, 58, true, true},
	{31, 1, 31, 59, 59, true, true},
	{31, 2, 31, 60, 60, true, true},
	{31, 3, 0, 61, 61, true, true},
};

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301:
		vm.say(1, !vm.flag(kLookedLadder) ? 0 : vm.flag(kEnteredTower) ? 2 : 1);
		vm.setFlag(kLookedLadder);
		break;
	case 302:
		if (!vm.flag(kEnteredTower)) {
			vm.moveHead(RunawayHeadMovement::kUp, 1);
			vm.say(2);
		}
		vm.animate(9, 0, vm.flag(kEnteredTower) ? 119 : 111);
		if (!vm.flag(kEnteredTower))
			vm.effect(67, true);
		vm.goTo(2051);
		break;
	case 303: case 305:
		vm.say(action == 303 ? 3 : 4, vm.randomVariant(2));
		break;
	case 304:
		vm.goTo(2011);
		break;
	case 306:
		vm.goTo(2031);
		break;
	case 307:
		vm.say(5, (vm.has(kChopsticks) || vm.flag(kDeliveredSticks) ? 2 : 0) + vm.randomVariant(2));
		break;
	case 308:
		vm.say(6, vm.has(kChopsticks) || vm.flag(kDeliveredSticks) ? 1 + vm.randomVariant(2) : 0);
		break;
	case 309: case 310:
		vm.say(action - 302, vm.randomVariant(2));
		break;
	case 311:
		vm.say(9, vm.randomVariant(3));
		break;
	case 312:
		if (!vm.flag(kAskedSushiRecipe)) {
			vm.say(10, vm.randomVariant(2));
		} else if (vm.has(kChopsticks) || vm.flag(kDeliveredSticks)) {
			vm.say(10, 4 + vm.randomVariant(2));
		} else {
			vm.say(10, 2);
			vm.approach(147, 681, 5);
			vm.say(10, 3);
			vm.queueTake(kFirewood);
			vm.animate(13, 0, 252);
			vm.receive(kChopsticks, 10, 6);
			vm.animate(13, 262, 304);
			vm.setPosition(147, 681, 4);
			vm.say(10, 7);
		}
		break;
	case 313:
		vm.summonArchibald();
		break;
	case 314:
		vm.say(12, vm.flag(kAskedSushiRecipe) ? 2 : vm.randomVariant(2));
		break;
	case 315:
		vm.say(13, vm.randomVariant(2));
		break;
	default:
		return false;
	}
	return true;
}

bool performRoofAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301:
		vm.say(14, vm.randomVariant(2));
		break;
	case 302:
		vm.animate(10, 0, 25);
		vm.goTo(2052);
		break;
	case 303:
		vm.say(16, !vm.flag(kSawLamp) ? 0 : vm.flag(kTriedLamp) ? 2 : 1);
		vm.setFlag(kSawLamp);
		break;
	case 304:
		if (!vm.flag(kTriedLamp)) {
			vm.say(17);
			vm.approach(487, 428, 0);
			vm.animate(14, 0, 24);
			vm.changeFlag(kTriedLamp);
			vm.animate(14, 25, 39);
			vm.say(17, 1);
		} else {
			vm.say(17, vm.flag(kTriedLamp) == 1 ? 2 : 3);
			vm.setFlag(kTriedLamp, 2);
		}
		break;
	case 305:
		vm.moveHead(RunawayHeadMovement::kUp, 1);
		vm.say(18, vm.flag(kSawAnemometer) ? 1 + vm.randomVariant(2) : 0);
		vm.setFlag(kSawAnemometer);
		break;
	case 306:
		vm.say(19);
		break;
	case 307: case 308:
		if (!vm.flag(kCheckedBarrel)) {
			vm.approach(597, 444, 1);
			vm.say(20);
			vm.moveHead(RunawayHeadMovement::kDown, 1);
			vm.say(20, 1);
			vm.setFlag(kCheckedBarrel);
		} else if (action == 307) {
			vm.say(20, 2);
		}
		if (action == 308) {
			vm.say(21, vm.flag(kCheckedBarrel) == 2 ? 1 + vm.randomVariant(2) : 0);
			vm.setFlag(kCheckedBarrel, 2);
		}
		break;
	case 309:
		vm.say(22, vm.flag(kCheckedBarrel) ? vm.randomVariant(2) : 1);
		break;
	case 310:
		vm.say(23, vm.flag(kTriedGas));
		vm.approach(597, 444, 1);
		vm.reach(4, 4);
		vm.changeFlag(kTookTube);
		vm.receive(kPlasticTube, 23, 2);
		break;
	case 311: case 312:
		vm.say(action - 287, vm.flag(kFuelMix) != 0);
		break;
	case 313:
		if (!vm.flag(kSawBleach)) {
			vm.say(26);
			vm.approach(532, 435, 3);
			vm.moveHead(RunawayHeadMovement::kDown, 1);
			vm.say(26, 1);
			vm.setFlag(kSawBleach);
		} else {
			vm.say(26, 2);
		}
		break;
	case 314:
		vm.say(27);
		vm.reach(4, 0);
		vm.changeFlag(kTookBleach);
		vm.receive(kBleach, 27, 1);
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Hotspot kTowerLadder = {"LADDER", {541, 807}, {515, 780}, 301, 302, 0, 1, 1, 4, "GO UP TO THE CABIN"};

const Room kScene2040 = {
	kTower, 1044, 920, 33, {10, 10, 10, 310},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	kTopics, ARRAYSIZE(kTopics), performAction
};

const Room kScene2049 = {
	kTowerRoof, 1044, 620, 22, {10, 10, 10, 10},
	kRoofHotspots, ARRAYSIZE(kRoofHotspots), kRoofItems, ARRAYSIZE(kRoofItems), nullptr, 0,
	nullptr, 0, performRoofAction
};

void RunawayEngine::enterTower(uint entry) {
	setFlag(kVisitedTower);
	switch (entry) {
	case 2040:
		_position = Common::Point(826, 781);
		_facing = 7;
		break;
	case 2041:
		_position = Common::Point(990, 860);
		_facing = 5;
		approach(771, 853, 5);
		break;
	case 2042: case 2044:
		_position = Common::Point(541, 807);
		_facing = 3;
		if (entry == 2044) {
			_audio.playMusic(5, true);
			animate(11, 0, 105, true);
			reply(90, 1);
			approach(826, 781, 7);
			for (uint i = 2; i <= 6; ++i) {
				say(80, i);
				reply(90, i);
			}
			converse();
		} else {
			animate(11, 0, 105);
		}
		break;
	case 2043:
		_position = Common::Point(730, 894);
		_facing = 7;
		approach(568, 835, 7);
		break;
	case 2049: {
		static const byte steps[] = {1, 2, 3, 15, 16, 0, 0, 0, 0};
		setFlag(kVisitedRoof);
		_position = Common::Point(381, 465);
		_facing = 5;
		_npcFrame = 66;
		_overlayFrame = 21;
		_audio.playEffect(64);
		_walk.startInPlace(_position, _facing, steps, ARRAYSIZE(steps));
		waitForWalk();
		break;
	}
	}
}

void RunawayEngine::checkSushiIngredients() {
	if (!flag(kAskedSushiRecipe) || flag(kCheckedIngredients))
		return;
	setFlag(kCheckedIngredients);
	const bool salmon = has(kSalmon) && !flag(kDeliveredSalmon);
	const bool mat = has(kBambooMat) && !flag(kDeliveredMat);
	const bool leaf = has(kLeaf) && !flag(kDeliveredLeaf);
	if (!salmon && !mat && !leaf)
		return;
	approach(785, 800, 4);
	say(11, 6);
	if (salmon) {
		say(11, 13);
		if (!mat && !leaf)
			return;
		approach(785, 840, 4);
	}
	say(11, 7);
	if (mat) {
		showItem(kBambooMat);
		say(11, 8);
		if (leaf) {
			say(11, 12);
			hideItem(false);
			say(11, 9);
		}
	}
	if (leaf) {
		showItem(kLeaf);
		say(11, 10);
	}
	say(11, mat && leaf ? 11 : 12);
	hideItem();
}

// Brian holds the final pose of each exchange while Archibald takes the item.
void RunawayEngine::beginHandover() {
	animate(23, 0, 29);
	animate(21, 145, 146);
}

void RunawayEngine::handOverItem(Item item, uint frame) {
	animate(25, frame, frame + 14);
	animate(21, 156, 162);
	queueTake(item);
}

void RunawayEngine::endHandover() {
	animate(23, 45, 50);
	animate(21, 169, 181);
	animate(21, 60, 60);
}

void RunawayEngine::summonArchibald() {
	if (flag(kAteSushi)) {
		say(11, 4 + randomVariant(2));
		return;
	}
	static const struct Ingredient {
		Item item;
		Flag delivered;
		byte frame;
	} ingredients[] = {
		{kSalmon, kDeliveredSalmon, 30}, {kLeaf, kDeliveredLeaf, 60},
		{kChopsticks, kDeliveredSticks, 15}, {kBambooMat, kDeliveredMat, 0}
	};
	uint count = 0, bringing = 0;
	for (const Ingredient &ingredient : ingredients) {
		if (flag(ingredient.delivered))
			++count;
		else if (flag(kAskedSushiRecipe) && has(ingredient.item))
			++bringing;
	}
	say(11, (bringing ? 2 : 0) + randomVariant(2));
	approach(826, 781, 7);
	if (flag(kMetArchibald) < 2) {
		animate(17, 0, 43);
		delay(600);
		animate(17, 44, 52);
		animate(17, 85, 90);
		animate(17, 73, 84);
		setFlag(kMetArchibald, 2);
	} else {
		animate(17, 0, 10);
		animate(17, 53, 64);
		delay(600);
		animate(17, 65, 84);
	}
	animate(21, 0, 60);
	if (bringing) {
		const bool complete = count + bringing == ARRAYSIZE(ingredients);
		say(80, !complete ? 7 : flag(kAgreedPrice) ? 8 : 65);
		beginHandover();
		for (const Ingredient &ingredient : ingredients) {
			if (!has(ingredient.item) || flag(ingredient.delivered))
				continue;
			handOverItem(ingredient.item, ingredient.frame);
			setFlag(ingredient.delivered);
		}
		if (complete && flag(kAgreedPrice))
			animate(23, 194, 254);
		endHandover();
		reply(90, 8);
		if (complete && !flag(kAgreedPrice)) {
			reply(90, 65);
			say(80, 66);
			reply(90, 66);
			say(80, 67);
			beginHandover();
			animate(23, 194, 254);
			endHandover();
		}
	}
	say(80, 9);
	converse();
}

void RunawayEngine::talkToArchibald(const Topic &topic) {
	say(80, topic.question);
	if (topic.question == 57)
		say(80, 58);
	reply(90, topic.answer);
	switch (topic.question) {
	case 17:
		say(80, 18);
		break;
	case 27:
		say(80, 28);
		reply(90, 28);
		break;
	case 35: case 36:
		setFlag(kAskedSushiRecipe);
		break;
	case 61:
		setFlag(kAgreedPrice);
		break;
	case 32:
		say(80, 33);
		reply(90, 33);
		for (uint i = 44; i <= 49; ++i) {
			say(80, i);
			reply(90, i);
		}
		say(80, 67);
		beginHandover();
		handOverItem(kPhone, 45);
		endHandover();
		setFlag(kOrderedSushi);
		break;
	default:
		break;
	}
	_page = topic.next;
	if (_page != 255) {
		converse(255);
		return;
	}
	animate(21, 182, 192);
	if (!flag(kMetArchibald)) {
		animate(23, 94, 99);
		animate(23, 100, 124, true);
		say(80, 62);
		animate(23, 125, 159, true);
		reply(90, 62);
		animate(23, 160, 193, true);
		say(80, 63);
		receive(kWhistle, 80, 64);
		changeFlag(kMetArchibald);
	} else {
		animate(21, 212, 254);
	}
	checkSushiIngredients();
	if (flag(kOrderedSushi)) {
		say(80, 50);
		goTo(2062);
	} else {
		if (flag(kDeliveredSalmon) && flag(kDeliveredLeaf) && flag(kDeliveredSticks) && flag(kDeliveredMat)) {
			approach(826, 781, 4);
			say(80, 68);
		}
		_commands.push({kRoomSound, 0});
	}
}

void RunawayEngine::advanceTowerRoof() {
	if (!_npcFrame) {
		if (!randomVariant(30)) {
			_audio.playEffect(65);
			_npcFrame = 1;
		}
	} else if (_npcFrame == 75 && randomVariant(10)) {
		_npcFrame = 61;
	} else {
		if (_npcFrame == 120)
			_audio.playEffect(66);
		_npcFrame = (_npcFrame + 1) % 136;
	}
}

void RunawayEngine::updateTowerDialogue(uint elapsed) {
	_roomTimer -= MIN<uint32>(_roomTimer, elapsed);
	if (_roomTimer)
		return;

	const uint line = randomVariant(2) ? 70 : 72;
	_dialogue = false;
	animate(23, 51, 58);
	animate(23, 59, 65, true);
	say(80, line);
	reply(90, line);
	reply(90, line + 1);
	animate(23, 76, 93);
	converse(255);
	_roomTimer = (10 + randomVariant(3)) * 1000;
}

void RunawayEngine::advanceArchibald() {
	// Archibald calls up to Brian while he's still climbing down.
	if (_npcFrame >= 313) {
		if (_npcFrame == 313) {
			if (_speechIndex < 0 || !_npcSpeaking)
				_npcFrame = 322;
		} else if (++_npcFrame > 345) {
			_npcFrame = 0;
		}
		return;
	}
	// On the first goodbye Archibald keeps walking while Brian stops to speak.
	if (_npcFrame >= 255) {
		switch (_npcFrame) {
		case 268: case 280: case 288: case 296: case 303: case 310:
			animationFootstep(3, 21, _npcFrame);
			break;
		case 293:
			_audio.playEffect(146);
			break;
		default:
			break;
		}
		if (++_npcFrame > 312)
			_npcFrame = 0;
	} else if (!_dialogue) {
		_npcFrame = 0;
	} else if (_npcFrame >= 71) {
		if (++_npcFrame > 114)
			_npcFrame = 0;
	} else if (!_npcHold) {
		_npcHold = 50 + randomVariant(50);
		_npcFrame = 71;
	} else {
		--_npcHold;
		_npcFrame = randomVariant(25) ? 0 : 69;
	}
}

void RunawayEngine::updateTowerRoofBackground() {
	// The doorframe and railing masks copy their pixels from the room background.
	if (flag(kTookTube))
		_graphics[13].draw(_background, Common::Point());
	if (flag(kTriedLamp)) {
		_graphics[16].draw(_background, Common::Point());
		if (!flag(kTookTube))
			_graphics[17].draw(_background, Common::Point());
		_graphics[flag(kTookBleach) ? 20 : 21].draw(_background, Common::Point());
	} else if (flag(kTookBleach)) {
		_graphics[18].draw(_background, Common::Point());
	}
}

void RunawayEngine::drawTower() {
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	if (_room->id == kTowerRoof) {
		const uint door = anim == 10 ? MAX<int>(0, (int)frame - 5) : _overlayFrame;
		drawGraphic(8, door);
		drawGraphic(6, _npcFrame);
		drawActor();
		if (anim == 10 && frame >= 8)
			drawGraphic(12);
		drawGraphic(5);
		if (anim != 10 && anim != 14 && !flag(kTookBleach))
			drawGraphic(19);
		return;
	}
	const bool chopping = anim == 13;
	const bool waiting = anim == 23 && frame >= 51 && frame <= 93;
	const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	if (!chopping && _position.y > 690)
		drawGraphic(15, has(kChopsticks) || flag(kDeliveredSticks) ? 2 : 1);
	if (anim == 21 && frame != 60) {
		drawGraphic(21, frame);
	} else if (anim == 25) {
		const uint elapsed = frame % 15;
		drawGraphic(21, elapsed <= 5 ? 146 : 146 + elapsed - 5);
	} else if (anim == 23 && frame <= 50) {
		drawGraphic(21, frame < 30 ? 115 + frame : 163 + frame - 45);
	} else if (waiting) {
		// The two actors turn together, then hold their speaking poses.
		if (frame <= 65)
			drawGraphic(21, MIN<uint>(192, frame + 131) + (frame == 65 && _npcSpeaking ? mouth : 0));
		else
			drawGraphic(21, frame <= 84 ? frame + 127 : 60);
	} else if (anim == 23 && frame >= 194) {
		drawGraphic(21, frame <= 238 ? 146 : 147 + frame - 239);
	} else if (_npcFrame >= 255) {
		drawGraphic(21, _npcFrame == 313 && _npcSpeaking ? 313 + mouth : _npcFrame);
	} else if (_npcTalking || anim == 21) {
		drawGraphic(21, _dialogue && _npcFrame ? _npcFrame : 60 + (_npcSpeaking ? mouth : 0));
	}

	if (chopping)
		drawGraphic(19, frame);
	if (anim == 21 && frame >= 145 && frame <= 181)
		drawGraphic(23, frame <= 146 ? 29 : frame <= 162 ? 44 : 50);
	else if (anim == 21)
		drawBrian();
	else if (anim == 25) {
		drawGraphic(23, 30 + frame % 15);
		drawGraphic(25, frame);
	} else if (waiting && frame == 65 && !_npcSpeaking) {
		drawGraphic(23, 65 + mouth);
	} else {
		drawActor();
	}
	if (!chopping && _position.y <= 690) {
		drawGraphic(7);
		drawGraphic(15, has(kChopsticks) || flag(kDeliveredSticks) ? 2 : 1);
	}
	if (_position.y <= 808) drawGraphic(8);
	if (_position.y <= 758) drawGraphic(5);
	drawGraphic(4, 0, 30);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
