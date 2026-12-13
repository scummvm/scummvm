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
	{"DOOR", {-200, 590}, {-100, 590}, 301, 302, 0, -1, 4, 4, "LEAVE THE SHELTER"},
	{"FIREPLACE", {0, 0}, {550, 430}, 303, 304, 0, 0, 1, 2, "STOKE THE FIRE"},
	{"OIL CAN", {551, 448}, {565, 430}, 305, 306, 0, 0, 1, 2, nullptr},
	{"HOCKEY STICK", {424, 452}, {424, 380}, 350, 351, 1, 1, 1, 2, nullptr},
	{"FIREWOOD", {863, 504}, {980, 500}, 309, 310, 0, 0, 1, 2, nullptr},
	{"KNIFE", {324, 474}, {325, 430}, 311, 312, 0, 1, 1, 2, nullptr},
	{"JOSHUA", {560, 463}, {635, 450}, 313, 314, 0, 0, 1, 3, nullptr},
	{"FRYING PAN", {0, 0}, {290, 430}, 315, 316, 0, 0, 1, 2, nullptr},
	{"BUCKET", {126, 485}, {110, 430}, 317, 318, 0, 0, 1, 2, nullptr},
	{"BOOKS", {863, 504}, {895, 480}, 319, 320, 0, 0, 1, 2, nullptr},
	{"CANTEEN", {0, 0}, {855, 490}, 321, 322, 0, 0, 1, 2, nullptr},
	{"BUNK BED", {0, 0}, {780, 435}, 323, 324, 0, 0, 1, 2, "USE #"},
	{"CANDLE", {0, 0}, {630, 430}, 325, 326, 0, 0, 1, 2, nullptr},
	{"CUP", {520, 450}, {520, 430}, 327, 328, 0, 0, 1, 2, nullptr},
	{"BOTTLE", {485, 452}, {485, 430}, 329, 330, 0, 0, 1, 2, nullptr},
	{"TABLE", {0, 0}, {415, 500}, 331, 332, 0, 0, 1, 2, "MOVE #"},
	{"KITCHEN CABINET", {242, 480}, {240, 430}, 333, 334, 0, -1, 1, 2, "TAKE BOTTLES FROM THE KITCHEN CABINET"},
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"TUNIC", {0, 0}, {895, 480}, 337, 338, 0, 0, 1, 2, nullptr},
};

const ItemAction kItems[] = {
	{kPhone, 2, 342, "THROW # AT THE @"},
	{kPhone, 7, 344, "GIVE # TO @"},
	{kWallet, 2, 342, "THROW # AT THE @"},
	{kClaw, 2, 342, "THROW # AT THE @"},
	{kStick, 2, 341, "THROW # AT THE @"},
	{kStick, 7, 346, "HIT @ WITH #"},
	{kChainsaw, 2, 342, "THROW # AT THE @"},
	{kMooseHead, 2, 342, "THROW # AT THE @"},
	{kAntlers, 2, 342, "THROW # AT THE @"},
	{kAntlers, 7, 346, "HIT @ WITH #"},
	{kBottle, 2, 342, "THROW # AT THE @"},
	{kKnife, 2, 342, "THROW # AT THE @"},
	{kOilCan, 2, 341, "THROW # AT THE @"},
	{kOilCan, 17, 348, "KEEP # IN THE @"},
	{kFirewood, 2, 341, "THROW # AT THE @"},
	{kFirewood, 5, 200, nullptr},
	{kFirewood, 7, 346, "HIT @ WITH #"},
	{kBleach, 2, 342, "THROW # AT THE @"},
};

const Response kResponses[] = {
	{301, 1}, {303, 3}, {304, 4}, {305, 5}, {306, 6}, {309, 9},
	{310, 10}, {311, 11}, {312, 12}, {313, 13}, {314, 62}, {315, 16},
	{316, 17}, {317, 18}, {318, 19}, {319, 20}, {320, 21}, {321, 22},
	{322, 23}, {323, 24}, {324, 25}, {325, 26}, {326, 27}, {327, 28},
	{328, 29}, {329, 75}, {330, 31}, {331, 32}, {332, 33}, {333, 34},
	{334, 35}, {337, 36}, {338, 37}, {341, 40}, {342, 41}, {344, 43},
	{346, 45}, {348, 47}, {350, 64}, {351, 65},
};

const Topic kTopics[] = {
	{0, 0, 10, 60, 60, false, true},
	{0, 1, 10, 61, 61, false, true},
	{0, 2, 0, 62, 62, false, true},
	{0, 3, 0, 63, 63, false, true},
	{0, 4, 0, 64, 64, false, true},
	{0, 5, 0, 65, 65, false, true},
	{0, 6, 0, 66, 66, false, true},
	{0, 7, 0, 67, 67, false, true},
	{0, 8, 0, 25, 25, false, true},
	{0, 9, 255, 68, 68, true, false},
	{10, 0, 10, 71, 71, true, true},
	{10, 1, 10, 72, 72, true, true},
	{10, 2, 10, 73, 73, true, true},
	{10, 3, 255, 74, 74, true, false},
};

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301:
		vm.say(1, vm.flag(kLeftShelter) ? 1 : 0);
		break;
	case 302:
		if (!vm.flag(kLeftShelter))
			vm.say(2);
		vm.setFlag(kLeftShelter);
		vm.approach(-200, 590, 0xff);
		vm.effect(94);
		vm.goTo(2072);
		break;
	case 303:
		vm.say(3, vm.randomVariant(3));
		break;
	case 306:
		vm.say(6);
		vm.approach(551, 448, 1);
		vm.reach(6, 4);
		vm.changeFlag(kTookOil);
		vm.showItem(kOilCan);
		vm.say(6, 1);
		vm.hideItem();
		break;
	case 310:
		vm.say(10, vm.has(kFirewood) ? 2 : 0);
		if (!vm.has(kFirewood)) {
			vm.approach(863, 504, 1);
			vm.reach(4, 5);
			vm.showItem(kFirewood);
			vm.say(10, 1);
			vm.hideItem();
		}
		break;
	case 312:
		vm.say(12);
		vm.reach(5, 5);
		vm.changeFlag(kTookKnife);
		vm.showItem(kKnife);
		vm.say(12, 1);
		vm.hideItem();
		break;
	case 314: {
		const uint variant = vm.flag(kMetJoshua) ? 2 + vm.randomVariant(4) : 2;
		vm.say(62, 0);
		vm.say(62, 1);
		vm.reply(62, variant);
		vm.setFlag(kMetJoshua);
		vm.converse(variant);
		break;
	}
	case 317:
	case 319: {
		const Flag seen = action == 317 ? kLookedBucket : kLookedBooks;
		const uint row = action == 317 ? 18 : 20;
		if (!vm.flag(seen)) {
			vm.say(row, 0);
			vm.say(row, 1);
			vm.setFlag(seen);
		}
		vm.say(row, 2);
		break;
	}
	case 350:
		vm.say(64);
		vm.setFlag(kSawStick);
		break;
	case 351:
		if (!vm.flag(kSawStick))
			vm.say(64);
		vm.reach(5, 0);
		vm.changeFlag(kTookStick);
		vm.showItem(kStick);
		vm.say(65);
		vm.hideItem();
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene2060 = {
	kShelter, 1024, 625, 26, {0, 25, 0, 25},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics), performAction
};

void RunawayEngine::advanceJoshua() {
	if (_entry == 2062) {
		// Joshua eats the fish on the floor, then runs out of the shelter.
		if (_npcFrame == 0) {
			if (randomVariant(100) < 80)
				_npcFrame = 1;
		} else if (_npcFrame == 17) {
			const uint choice = randomVariant(100);
			if (choice < 40)
				_npcFrame = 76;
			else if (choice < 90)
				_npcFrame = 26;
		} else if (_npcFrame == 93 || _npcFrame == 30) {
			_npcFrame = _npcFrame == 93 ? 17 : 0;
		} else {
			++_npcFrame;
		}
		return;
	}
	switch (_npcFrame) {
	case 0: {
		const uint choice = randomVariant(100);
		_npcFrame = choice < 35 ? 1 : choice < 40 ? 21 : choice < 50 ? 35 : 0;
		break;
	}
	case 18: case 31: case 52: case 81:
		_npcFrame = 0;
		break;
	case 26:
		if (!randomVariant(10))
			++_npcFrame;
		break;
	case 43:
		_npcFrame = randomVariant(3) ? 39 : 47;
		_audio.playAmbientEffect(120);
		break;
	case 63:
		if (!_npcTalking)
			_npcFrame = 73;
		break;
	default:
		++_npcFrame;
		break;
	}
}

void RunawayEngine::drawShelterEnding() {
	const uint bank = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	if (!_endingCloseup) {
		drawGraphic(18, bank == 18 ? frame : _npcFrame);
		drawGraphic(16, bank == 16 ? frame : 194 + _roomTime / 60 % 19);
	} else {
		const byte mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
		drawGraphic(24, bank == 24 ? frame : _npcSpeaking ? 3 + mouth : 3);
		drawGraphic(22, bank == 24 ? frame - 8 : !_npcSpeaking ? mouth : 0);
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
