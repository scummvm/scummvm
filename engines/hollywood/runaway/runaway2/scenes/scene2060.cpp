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
	{"FIREWOOD", {863, 504}, {980, 500}, 309, 310, 0, 1, 1, 2, nullptr},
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
	{"LEFTOVER SUSHI", {}, {415, 500}, 339, 340, 0, 0, 1, 2, "EAT THE LEFTOVER SUSHI"},
};

const ItemAction kItems[] = {
	{kPhone, 7, 344, "GIVE # TO @"},
	{kSalmon, 2, 343, "COOK # IN THE @"},
	{kSalmon, 7, 345, "GIVE # TO @"},
	{kStick, 2, 341, "THROW # AT THE @"},
	{kStick, 7, 346, "HIT @ WITH #"},
	{kAntlers, 7, 346, "HIT @ WITH #"},
	{kOilCan, 2, 341, "THROW # AT THE @"},
	{kOilCan, 17, 348, "KEEP # IN THE @"},
	{kFirewood, 2, 341, "THROW # AT THE @"},
	{kFirewood, 5, 200, nullptr},
	{kFirewood, 7, 346, "HIT @ WITH #"},
	{kGasTank, 7, 346, "HIT @ WITH #"},
	{kWhistle, 7, 347, nullptr},
	{kChopsticks, 2, 341, "THROW # AT THE @"},
	{kBambooMat, 2, 341, "THROW # AT THE @"},
	{kNoItem, 2, 342, "THROW # AT THE @"},
	{kNoItem, 17, 1, "KEEP # IN THE @"},
};

const Response kResponses[] = {
	{304, 4}, {305, 5}, {311, 11}, {321, 22}, {322, 23},
	{325, 26}, {326, 27}, {328, 29}, {329, 75}, {330, 31}, {331, 32},
	{332, 33}, {334, 35}, {341, 40}, {344, 43}, {346, 45}, {347, 46}, {348, 47},
};

const Topic kTopics[] = {
	{0, 0, 0, 0, 0, true, true},
	{0, 1, 0, 1, 1, true, true},
	{0, 2, 0, 3, 3, true, true},
	{0, 3, 0, 5, 5, true, true},
	{0, 4, 11, 6, 6, true, true},
	{0, 5, 255, 7, 7, true, true},
	{11, 0, 11, 8, 8, true, true},
	{11, 1, 11, 10, 10, true, true},
	{11, 2, 11, 11, 11, true, true},
	{11, 3, 30, 13, 13, true, true},
	{11, 4, 21, 14, 14, true, true},
	{11, 5, 20, 17, 17, true, true},
	{11, 6, 255, 38, 38, false, true},
	{20, 0, 20, 19, 19, true, true},
	{20, 1, 20, 20, 20, true, true},
	{20, 2, 20, 21, 21, true, true},
	{20, 3, 255, 22, 22, true, true},
	{21, 0, 30, 24, 24, true, true},
	{21, 1, 21, 25, 25, true, true},
	{21, 2, 255, 26, 26, true, true},
	{30, 0, 30, 27, 27, true, true},
	{30, 1, 30, 28, 28, true, true},
	{30, 2, 40, 29, 29, true, true},
	{30, 3, 255, 30, 30, true, true},
	{40, 0, 40, 31, 31, true, true},
	{40, 1, 40, 32, 32, true, true},
	{40, 2, 255, 33, 33, true, true},
};

const Topic kDemoTopics[] = {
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
		vm.approach(-200, 590, 0xff, false);
		vm.effect(94);
		vm.goTo(vm.isDemo() ? 2072 : 2073);
		break;
	case 303:
		vm.say(3, vm.randomVariant(3));
		break;
	case 306:
		vm.say(6);
		vm.approach(551, 448, 0);
		vm.reach(6, 4);
		vm.changeFlag(kTookOil);
		vm.showItem(kOilCan);
		vm.say(6, 1);
		vm.hideItem();
		break;
	case 309:
		vm.say(9, vm.randomVariant(2));
		break;
	case 315: case 318: case 323: case 333:
		vm.say(action - 299, vm.randomVariant(2));
		break;
	case 310:
		vm.say(10, vm.has(kFirewood) ? 2 : 0);
		if (!vm.has(kFirewood)) {
			vm.approach(863, 504, 1);
			vm.reach(4, 5);
			vm.showItem(kFirewood);
			vm.say(10, vm.has(kChopsticks) || vm.flag(kDeliveredSticks) ? 3 : 1);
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
	case 313:
		if (vm.isDemo()) {
			const bool metWazowski = vm.flag(kMetWazowski);
			const uint roll = vm.randomVariant(100);
			if (roll < (metWazowski ? 33u : 50u))
				vm.say(13);
			else
				vm.say(61, metWazowski && roll >= 66);
		} else {
			const bool askedForSushi = vm.flag(kJoshuaTalks);
			const bool needsSalmon = vm.flag(kAskedSushiRecipe) && !vm.flag(kCaughtSalmon) && !vm.flag(kDeliveredSalmon);
			const bool extra = vm.restoredContentEnabled() && (!askedForSushi || needsSalmon);
			const uint variant = vm.randomVariant(extra ? 3 : 2);
			if (variant == 2)
				vm.say(61, askedForSushi);
			else
				vm.say(13, (askedForSushi ? 2 : 0) + variant);
		}
		break;
	case 314:
		if (vm.isDemo()) {
			vm.askJoshuaHowHeFeels();
		} else {
			vm.say(15, vm.flag(kMetJoshua) != 0);
			vm.approach(560, 463, 1);
			vm.converse();
		}
		break;
	case 316:
		vm.say(17);
		vm.say(17, 1 + vm.randomVariant(2));
		break;
	case 317:
		if (!vm.flag(kLookedBucket)) {
			vm.say(18);
			vm.approach(126, 485, vm.isDemo() ? 7 : 0);
			if (!vm.isDemo())
				vm.moveHead(RunawayHeadMovement::kDown, 1);
			vm.say(18, 1);
			vm.setFlag(kLookedBucket);
		} else {
			vm.say(18, 2);
		}
		break;
	case 319: case 320:
		if (!vm.flag(kLookedBooks)) {
			vm.say(20);
			vm.approach(863, 504, 1);
			if (!vm.isDemo())
				vm.moveHead(RunawayHeadMovement::kDown, 1);
			vm.say(20, 1);
			vm.setFlag(kLookedBooks);
		} else if (action == 319) {
			vm.say(20, 2);
		}
		if (action == 320)
			vm.say(21);
		break;
	case 324:
		vm.say(25);
		vm.approach(vm.position().x, vm.position().y, 4);
		if (vm.isDemo())
			vm.say(76);
		else if (vm.restoredContentEnabled() && vm.flag(kAteSushi))
			vm.say(63);
		else if (vm.restoredContentEnabled() && vm.randomVariant(2))
			vm.say(vm.randomVariant(2) ? 63 : 76);
		else
			vm.say(25, 1);
		break;
	case 327:
		if (vm.position() != Common::Point(520, 450)) {
			vm.say(28);
			vm.approach(520, 450, 0);
		}
		vm.say(28, 1);
		break;
	case 329: case 330:
		if (vm.isDemo())
			return false;
		if (!vm.flag(kSawCupboardBottle)) {
			vm.say(30);
			vm.approach(485, 452, 0);
			vm.setFlag(kSawCupboardBottle);
			vm.say(30, 1);
		} else if (action == 329) {
			vm.say(30, 1);
		}
		if (action == 330)
			vm.say(31);
		break;
	case 334:
		if (vm.isDemo())
			return false;
		if (!vm.flag(kCheckedCupboard)) {
			vm.approach(242, 480, 0);
			vm.moveHead(RunawayHeadMovement::kUp, 1);
			vm.moveHead(RunawayHeadMovement::kDown, 1);
			vm.setFlag(kCheckedCupboard);
		}
		vm.say(35);
		break;
	case 337:
		if (vm.randomVariant(2)) {
			vm.say(36);
			vm.approach(vm.position().x, vm.position().y, 4);
			vm.say(36, 1);
		} else {
			vm.say(36, 2);
		}
		break;
	case 342: {
		const uint choice = vm.randomVariant(5);
		vm.say(41, choice == 0 ? 0 : choice < 3 ? 1 : 2);
		break;
	}
	case 343:
		vm.say(42);
		vm.approach(vm.position().x, vm.position().y, 4);
		vm.say(42, 1);
		break;
	case 345:
		vm.say(44, vm.flag(kJoshuaTalks) != 0);
		break;
	case 338: case 339: case 340:
		vm.say(action - 301, vm.randomVariant(2));
		break;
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

const Room kDemoShelter = {
	kShelter, 1024, 625, 26, {0, 25, 0, 25},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kDemoTopics, ARRAYSIZE(kDemoTopics), performAction
};

void RunawayEngine::askJoshuaHowHeFeels() {
	// Meeting Joshua in the regular conversation only sets kMetJoshua to 1.
	const bool repeat = flag(kMetJoshua) == 2;
	const uint variant = repeat ? 2 + randomVariant(4) : 2;
	if (!repeat)
		say(62);
	say(62, 1);
	reply(62, variant);
	converse(variant);
}

void RunawayEngine::advanceJoshua() {
	if (_entry == 2062) {
		if (_endingCloseup)
			return;
		// Brian keeps eating through Archibald's lines. Archibald starts
		// walking away the next time Brian reaches frame 24.
		const uint bank = _animation ? _animation : _heldAnimation;
		const uint frame = _animation ? _animationFrame : _heldFrame;
		if (!_animation && bank == 16 && _heldFrame <= 36) {
			if (++_heldFrame > 36)
				_heldFrame = 17;
		} else if (bank == 20) {
			if (++_overlayFrame > 72)
				_overlayFrame = 48;
		} else if (!_animation && bank == 16 && _heldFrame <= 72 && _npcSpeaking) {
			if (++_heldFrame > 72)
				_heldFrame = 48;
		}
		const bool leaving = bank == 18 || (bank == 16 && !_animation && _heldFrame == 193);
		if (leaving && ++_overlayFrame > 212)
			_overlayFrame = 194;
		// Joshua finishes eating the fish before he runs out of the shelter.
		if (bank == 18 || (leaving && !_npcFrame))
			return;
		if (_npcFrame == 0) {
			const uint choice = randomVariant(100);
			if (choice < 30 && !_demo && ((bank == 16 && frame <= 36) || (bank == 20 && frame < 64)))
				_npcFrame = 35;
			else if (choice < 80)
				_npcFrame = 1;
		} else if (_npcFrame == 17) {
			const uint choice = randomVariant(100);
			if (leaving)
				_npcFrame = 26;
			else if (choice < 40)
				_npcFrame = 76;
			else if (choice < 90)
				_npcFrame = 26;
		} else if (_npcFrame == 59 || _npcFrame == 93 || _npcFrame == 30) {
			_npcFrame = _npcFrame == 30 ? 0 : 17;
		} else {
			++_npcFrame;
		}
		switch (_npcFrame) {
		case 2: case 6: case 10: case 14: case 78: case 82: case 88: case 92:
			_audio.playAt(121 + randomVariant(4), 421, 558, 0, 128);
			break;
		case 4: case 8: case 12: case 16: case 80: case 84: case 86: case 90:
			_audio.playAt(121 + randomVariant(4), 419, 558, 0, 128);
			break;
		default:
			break;
		}
		return;
	}
	switch (_npcFrame) {
	case 0: {
		if (_npcTalking) {
			_npcFrame = 55;
			break;
		}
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
		_audio.playEffect(120);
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
		if (!_demo && bank == 16 && frame <= 36)
			drawGraphic(20);
		if (bank == 16) {
			if (!_animation && frame == 72 && !_npcSpeaking && _speechIndex >= 0)
				drawGraphic(16, 73 + _audio.mouth(_system->getMillis() - _speechStart));
			else if (!_animation && frame == 193)
				drawGraphic(16, _overlayFrame);
			else
				drawGraphic(16, frame);
		} else if (bank == 20) {
			drawGraphic(16, MAX<uint>(24, _overlayFrame));
			drawGraphic(20, frame);
		} else {
			drawGraphic(16, _overlayFrame);
		}
	} else {
		const byte mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
		drawGraphic(24, bank == 24 ? frame : _npcSpeaking ? 3 + mouth : 3);
		drawGraphic(22, bank == 24 ? frame - 8 : !_npcSpeaking ? mouth : 0);
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
