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
	{"LADDER", {541, 807}, {479, 469}, 301, 302, 0, 1, 4, 4, "CLIMB #"},
	{"PROFESSOR SIMON'S HOUSE", {1010, 850}, {1010, 850}, 303, 304, 0, -1, 4, 4, nullptr},
	{"FROZEN RIVER", {730, 894}, {730, 894}, 305, 306, 0, -1, 4, 4, nullptr},
	{"AXE", {147, 681}, {83, 665}, 307, 308, 0, 0, 1, 2, nullptr},
	{"PART OF THE FOREST ARCHIBALD CAME FROM", {826, 781}, {761, 651}, 309, 310, 0, 0, 1, 4, nullptr},
};

const ItemAction kItems[] = {
	{kFirewood, 4, 312, nullptr},
	{kWhistle, 5, 313, "BLOW #"},
	{kMooseHead, 4, 314, nullptr},
	{kOilCan, 5, 315, nullptr},
	{kNoItem, 4, 311, nullptr},
};

const Hotspot kRoofHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"DOOR", {381, 465}, {399, 358}, 301, 302, 0, 1, 4, 4, "ENTER CABIN"},
	{"LAMP", {487, 428}, {484, 227}, 303, 304, 0, -1, 1, 2, "TURN ON #"},
	{"ANEMOMETER", {}, {783, 73}, 305, 306, 0, -1, 1, 2, nullptr},
	{"BARREL", {597, 444}, {645, 408}, 307, 308, 0, 0, 1, 2, nullptr},
	{"PLASTIC TUBE", {532, 435}, {628, 383}, 309, 310, 1, 0, 1, 2, nullptr},
	{"BLEACH", {532, 435}, {549, 427}, 313, 314, 0, 1, 1, 2, nullptr},
};

const ItemAction kRoofItems[] = {
	{kPlasticTube, 4, 312, nullptr},
	{kNoItem, 4, 311, nullptr},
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
		if (!vm.flag(kEnteredTower))
			vm.say(2);
		vm.animate(9, 0, 119);
		vm.goTo(2051);
		break;
	case 303: case 305:
		vm.say(action == 303 ? 3 : 4, vm.randomVariant(2));
		break;
	case 304:
		vm.approach(1010, 850, 0xff);
		vm.goTo(2011);
		break;
	case 306:
		vm.approach(730, 894, 0xff);
		vm.goTo(2031);
		break;
	case 307: case 308:
		vm.say(action == 307 ? 5 : 6, vm.has(kChopsticks) || vm.flag(kDeliveredSticks) ? 2 : 0);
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
			vm.approach(147, 681, 7);
			vm.say(10, 3);
			vm.queueTake(kFirewood);
			vm.animate(13, 0, 295);
			vm.receive(kChopsticks, 10, 6);
			vm.say(10, 7);
		}
		break;
	case 313:
		vm.summonArchibald();
		break;
	case 314: case 315:
		vm.say(action - 302, vm.randomVariant(2));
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
		vm.say(16, vm.flag(kTriedLamp) ? 2 : vm.flag(kSawLamp));
		vm.setFlag(kSawLamp);
		break;
	case 304:
		if (!vm.flag(kTriedLamp)) {
			vm.say(17);
			vm.approach(487, 428, 1);
			vm.animate(14, 0, 39);
			vm.changeFlag(kTriedLamp);
			vm.say(17, 1);
		} else {
			vm.say(17, 2 + vm.randomVariant(2));
		}
		break;
	case 305:
		vm.say(18, vm.randomVariant(3));
		break;
	case 306:
		vm.say(19);
		break;
	case 307: case 308:
		if (!vm.flag(kCheckedBarrel)) {
			vm.approach(597, 444, 3);
			vm.say(20);
			vm.say(20, 1);
			vm.setFlag(kCheckedBarrel);
		} else if (action == 307) {
			vm.say(20, 2);
		}
		if (action == 308)
			vm.say(21, vm.randomVariant(3));
		break;
	case 309:
		vm.say(22, vm.flag(kTriedGas));
		break;
	case 310:
		vm.say(23, vm.flag(kTriedGas));
		vm.approach(532, 435, 3);
		vm.reach(4, 0);
		vm.changeFlag(kTookTube);
		vm.receive(kPlasticTube, 23, 2);
		break;
	case 311: case 312:
		vm.say(action - 287, vm.flag(kFuelMix) != 0);
		break;
	case 313:
		vm.say(26);
		vm.approach(532, 435, 3);
		vm.say(26, 1);
		vm.say(26, 2);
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
		if (entry == 2044)
			reply(90, 1);
		animate(11, 0, 105);
		if (entry == 2044) {
			approach(826, 781, 7);
			animate(21, 0, 60);
			for (uint i = 2; i <= 6; ++i) {
				say(80, i);
				reply(90, i);
			}
			converse();
		}
		break;
	case 2043:
		_position = Common::Point(730, 894);
		_facing = 7;
		approach(568, 835, 7);
		break;
	case 2049:
		_position = Common::Point(381, 465);
		_facing = 5;
		effect(64);
		animate(8, 0, 29);
		break;
	}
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
	animate(17, 0, 84);
	animate(21, 0, 60);
	if (bringing) {
		const bool complete = count + bringing == ARRAYSIZE(ingredients);
		say(80, !complete ? 7 : flag(kAgreedPrice) ? 8 : 65);
		animate(23, 0, 29);
		for (const Ingredient &ingredient : ingredients) {
			if (!has(ingredient.item))
				continue;
			animate(25, ingredient.frame, ingredient.frame + 14);
			queueTake(ingredient.item);
			setFlag(ingredient.delivered);
		}
		animate(23, 45, 50);
		reply(90, 8);
		if (complete && !flag(kAgreedPrice)) {
			reply(90, 65);
			say(80, 66);
			reply(90, 66);
			say(80, 67);
			animate(23, 194, 254);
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
		animate(23, 194, 254);
		queueTake(kPhone);
		setFlag(kOrderedSushi);
		break;
	default:
		break;
	}
	_page = topic.next;
	if (_page != 255) {
		converse(255);
	} else if (!flag(kMetArchibald)) {
		animate(23, 94, 124, true);
		say(80, 62);
		animate(23, 125, 159, true);
		reply(90, 62);
		animate(23, 160, 193, true);
		say(80, 63);
		receive(kWhistle, 80, 64);
		changeFlag(kMetArchibald);
	} else {
		animate(21, 182, 251);
		if (flag(kOrderedSushi)) {
			say(80, 50);
			goTo(2062);
		}
	}
}

void RunawayEngine::drawTower() {
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	if (_room->id == kTowerRoof) {
		drawGraphic(6, _roomTime / 80);
		if (flag(kTookTube))
			drawGraphic(13);
		if (flag(kTriedLamp) || (anim == 14 && frame >= 25)) {
			drawGraphic(16);
			if (!flag(kTookTube))
				drawGraphic(17);
			drawGraphic(flag(kTookBleach) ? 20 : 21);
		} else if (flag(kTookBleach)) {
			drawGraphic(18);
		}
		drawActor();
		drawGraphic(5);
		if (!flag(kTookBleach))
			drawGraphic(19);
		return;
	}
	const bool chopping = anim == 13;
	if (!chopping && _position.y > 690)
		drawGraphic(15, has(kChopsticks) || flag(kDeliveredSticks) ? 2 : 1);
	const bool handover = anim == 25;
	const bool trading = anim == 23 && frame <= 50;
	if (anim == 21 && frame != 60) {
		drawGraphic(21, frame);
	} else if (handover) {
		const uint elapsed = frame % 15;
		drawGraphic(21, elapsed < 5 ? 146 : 146 + elapsed - 5);
	} else if (trading) {
		drawGraphic(21, frame < 30 ? 115 + frame : 163 + frame - 45);
	} else if (anim == 23 && frame >= 94 && frame <= 193) {
		drawGraphic(21, MIN<uint>(251, frame + 88));
	} else if (_npcTalking || anim == 21 || anim == 23 || (_entry == 2044 && !flag(kMetArchibald) && anim != 11)) {
		const uint mouth = _npcSpeaking && _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
		drawGraphic(21, 60 + mouth);
	}

	if (chopping)
		drawGraphic(19, frame);
	if (anim == 21)
		drawBrian();
	else if (handover) {
		drawGraphic(23, 30 + frame % 15);
		drawGraphic(25, frame);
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
