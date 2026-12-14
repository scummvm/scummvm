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
	{"LADDER", {360, 563}, {495, 546}, 301, 302, 0, -1, 4, 4, "CLIMB DOWN #"},
	{"DOOR", {648, 469}, {722, 307}, 303, 304, 0, -1, 4, 4, "GO OUTSIDE"},
	{"GUITAR", {594, 452}, {584, 372}, 305, 306, 0, 0, 1, 2, "PLAY #"},
	{"SIGN HANGING ON DOOR", {648, 469}, {734, 233}, 307, 308, 0, 0, 1, 2, nullptr},
	{"FIREWOOD", {465, 464}, {446, 384}, 309, 310, 0, 0, 1, 2, nullptr},
	{"HOCKEY STICK", {540, 457}, {553, 246}, 311, 312, 0, 1, 1, 2, nullptr},
	{"CHAINSAW", {385, 471}, {284, 445}, 313, 314, 0, 0, 1, 2, nullptr},
	{"BOTTLES", {675, 560}, {842, 408}, 315, 316, 0, 1, 1, 2, nullptr},
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"BOOTS", {}, {529, 183}, 319, 320, 0, 0, 1, 2, nullptr},
	{"BED", {}, {122, 434}, 321, 322, 0, 0, 1, 2, "USE #"},
	{"BOOK", {289, 565}, {209, 528}, 323, 324, 0, 0, 1, 2, nullptr},
	{"TRUNK", {646, 580}, {776, 534}, 325, 326, 0, 0, 1, 2, "OPEN #"},
	{"TEA KETTLE", {}, {346, 215}, 327, 328, 0, 0, 1, 2, nullptr},
	{"HEATER", {}, {350, 314}, 329, 330, 0, 0, 1, 2, "TURN ON #"},
	{"COOKING UTENSILS", {}, {336, 156}, 331, 332, 0, 0, 1, 2, nullptr},
	{"FIREWOOD SHOVEL", {}, {455, 406}, 333, 334, 0, 0, 1, 2, nullptr},
};

const ItemAction kItems[] = {
	{kSalmon, 15, 338, nullptr},
	{kStick, 15, 337, nullptr},
	{kMooseHead, 15, 337, nullptr},
	{kChopsticks, 15, 337, nullptr},
	{kBambooMat, 15, 337, nullptr},
	{kOilCan, 15, 337, nullptr},
	{kFirewood, 5, 200, nullptr},
	{kFirewood, 10, 335, nullptr},
	{kFirewood, 15, 337, nullptr},
	{kBottle, 3, 339, nullptr},
	{kBottle, 8, 340, nullptr},
	{kNoItem, 13, 336, nullptr},
};

const Response kResponses[] = {
	{309, 9}, {321, 21}, {322, 22}, {325, 25}, {327, 27}, {328, 28}, {329, 29},
	{330, 30}, {331, 31}, {333, 33}, {334, 34}, {336, 36}, {337, 37}, {338, 38}, {340, 40},
};

void playGuitar(RunawayEngine &vm, bool bottle) {
	const byte played = vm.flag(kPlayedGuitar);
	if (vm.flag(kAskedGuitar) && !vm.flag(kMetArchibald) && !bottle) {
		vm.say(6, 7);
		vm.approach(594, 452, 7);
		vm.say(6, played ? 8 : 12);
		vm.animate(22, 0, 21);
		vm.say(6, 13);
		vm.animate(22, 22, 43);
		vm.say(6, 14);
		vm.movie(23);
		vm.setFlag(kPlayedGuitar, 3);
		vm.goTo(2044);
		return;
	}
	vm.approach(594, 452, 7);
	if (bottle) {
		vm.say(39, vm.flag(kTriedSlide) ? 2 : 0);
		vm.effect(85);
		vm.animate(27, 0, 25);
		vm.animate(27, 86, 188);
		vm.animate(27, 25, 0);
		vm.say(39, vm.flag(kTriedSlide) ? 3 : 1);
		vm.setFlag(kTriedSlide);
	} else if (played == 1) {
		vm.say(6, 2);
		vm.effect(82);
		vm.animate(27, 0, 25);
		vm.animate(27, 189, 272);
		vm.animate(27, 25, 0);
		vm.say(6, 3);
		vm.setFlag(kPlayedGuitar, 2);
	} else {
		vm.say(6, played ? 5 : 0);
		vm.effect(played ? 83 + vm.randomVariant(2) : 81);
		vm.animate(27, 0, 70);
		vm.animate(27, 23, 23);
		vm.animate(27, 71, 84);
		vm.animate(27, 25, 24);
		vm.animate(27, 22, 0);
		vm.say(6, played ? 6 : 1);
		vm.setFlag(kPlayedGuitar, played ? 3 : 1);
	}
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301:
		vm.say(1, vm.randomVariant(3));
		break;
	case 302:
		vm.approach(360, 563, 3);
		vm.animate(10, 0, 31);
		vm.goTo(2042);
		break;
	case 303:
		vm.say(3, vm.randomVariant(2));
		break;
	case 304:
		vm.say(4);
		vm.approach(648, 469, 3);
		vm.animate(12, 0, 28);
		vm.goTo(2049);
		break;
	case 305:
		if (!vm.flag(kSawGuitar)) {
			vm.say(5);
			vm.approach(594, 452, 7);
			vm.setFlag(kSawGuitar);
		}
		vm.say(5, vm.flag(kPlayedGuitar) ? 2 + vm.randomVariant(2) : 1);
		break;
	case 306: case 339:
		playGuitar(vm, action == 339);
		break;
	case 307:
		vm.say(7, vm.flag(kReadTowerSign));
		vm.setFlag(kReadTowerSign);
		break;
	case 308:
		vm.say(8, vm.flag(kAskedSushiRecipe));
		vm.approach(648, 469, 3);
		vm.reach(5, 2);
		vm.receive(kBambooMat, 8, 2);
		break;
	case 310:
		if (vm.has(kFirewood)) {
			vm.say(10, 1);
		} else {
			vm.say(10, vm.has(kChopsticks) || vm.flag(kDeliveredSticks) ? 2 : 0);
			vm.approach(465, 464, 7);
			vm.reach(4, 0);
			vm.receive(kFirewood, 10, 3);
		}
		break;
	case 311:
		vm.say(11, vm.flag(kAskedStick) ? 2 : vm.flag(kSawStick));
		vm.setFlag(kSawStick);
		break;
	case 312:
		vm.say(12);
		vm.reach(5, 0);
		vm.changeFlag(kTookStick);
		vm.receive(kStick, 12, 1);
		break;
	case 313:
		vm.say(13, vm.flag(kLookedAtSaw));
		vm.setFlag(kLookedAtSaw);
		break;
	case 314:
		vm.say(14);
		vm.say(14, 1);
		vm.approach(385, 471, 7);
		vm.say(14, 2);
		vm.say(14, 3);
		vm.reach(4, 3);
		vm.changeFlag(kTookSaw);
		vm.showItem(kChainsaw);
		vm.effect(138);
		vm.say(14, 4);
		vm.hideItem();
		break;
	case 315: case 316:
		if (!vm.flag(kSawBottles)) {
			vm.say(15);
			vm.approach(675, 560, 3);
			vm.say(15, 1);
			vm.say(15, vm.flag(kSawClaw) ? 5 : 2);
			vm.setFlag(kSawBottles);
		} else if (action == 315) {
			vm.say(15, 3 + vm.randomVariant(2));
		}
		if (action == 316) {
			if (vm.flag(kTookBottle)) {
				vm.say(16, 3);
			} else {
				vm.say(16, !vm.flag(kKnowsBearScent));
				vm.reach(5, 0);
				vm.changeFlag(kTookBottle);
				vm.receive(kBottle, 16, 2, 3);
			}
		}
		break;
	case 319: case 320:
		vm.say(action - 300, vm.flag(kSawBoots));
		vm.setFlag(kSawBoots);
		break;
	case 323: case 324:
		if (!vm.flag(kReadBook)) {
			vm.say(23);
			vm.approach(289, 565, 7);
			vm.say(23, 1);
			vm.say(23, 2);
			vm.setFlag(kReadBook);
		} else if (action == 323) {
			vm.say(23, 3);
		}
		if (action == 324)
			vm.say(24);
		break;
	case 326:
		if (!vm.flag(kCheckedTrunk)) {
			vm.say(26);
			vm.approach(646, 580, 3);
			vm.say(26, 1);
			vm.setFlag(kCheckedTrunk);
		} else {
			vm.say(26, 2);
		}
		break;
	case 332:
		vm.say(32, !vm.flag(kAskedSushiRecipe) ? 1 : vm.flag(kAteSushi) ? 3 : 2);
		break;
	case 335:
		vm.say(35, vm.flag(kAskedSushiRecipe) ? 2 : 0);
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene2050 = {
	kTowerCabin, 1024, 600, 32, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0, performAction
};

void RunawayEngine::enterTowerCabin(uint entry) {
	_position = Common::Point(594, 452);
	_facing = 7;
	if (entry == 2051) {
		_position = Common::Point(360, 563);
		_facing = 3;
		animate(8, 0, 25);
		if (!flag(kEnteredTower)) {
			say(0);
			approach(594, 452, 7);
			say(0, 1);
			setFlag(kEnteredTower);
		}
	} else if (entry == 2052) {
		_position = Common::Point(648, 469);
		_facing = 5;
		effect(64);
	}
}

void RunawayEngine::drawTowerCabin() {
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const bool mat = has(kBambooMat) || flag(kDeliveredMat);
	if (flag(kTookSaw)) drawGraphic(17);
	if (flag(kTookStick)) drawGraphic(18);
	if (flag(kTookBottle)) drawGraphic(16);
	drawGraphic(mat ? 20 : 6, anim == 12 ? MIN<uint>(26, frame) : anim == 22 ? MIN<uint>(19, frame) : 0);
	if (anim == 27) {
		drawGraphic(27, frame);
		drawGraphic(29, frame + 2);
	} else {
		drawGraphic(29, 1);
		if (anim != 22)
			drawGraphic(24);
		drawActor();
	}
	if (anim != 8 && anim != 10) {
		drawGraphic(31);
		drawGraphic(flag(kTookBottle) ? 26 : 19);
		drawGraphic(15);
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
