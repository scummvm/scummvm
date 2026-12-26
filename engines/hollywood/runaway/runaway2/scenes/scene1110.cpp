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
	{"ROCK", {317, 867}, {317, 867}, 304, 301, 0, -1, 1, 2, "CLIMB #"},
	{"QUICKSAND", {670, 945}, {720, 870}, 305, 303, 0, 0, 1, 2, "TOUCH THE #"},
	{"JUNGLE", {30, 925}, {0, 870}, 306, 307, 0, 3, 4, 4, "GO TO THE HYDROPLANE AREA"},
	{"END OF THE JUNGLE", {1635, 437}, {1640, 395}, 308, 309, 0, 3, 4, 4, "LEAVE THE JUNGLE"},
	{"ROCK", {796, 451}, {550, 550}, 310, 302, 0, 1, 4, 4, "GO DOWN TO THE QUICKSAND AREA"},
	{"GOGGLES", {887, 937}, {827, 893}, 311, 312, 0, 1, 1, 2, nullptr},
	{"AREA WHERE THE LEMUR WAS", {348, 895}, {348, 895}, 313, 323, 0, -1, 1, 2, "INSPECT #"},
	{"FALLEN TREE", {}, {568, 708}, 316, 317, 0, 0, 1, 2, "CLIMB ONTO THE #"},
	{"LEDGE", {}, {950, 700}, 318, 319, 0, 0, 1, 2, "CLIMB ONTO #"}
};

const ItemAction kItems[] = {
	{kSpray, 1, 322, "USE # ON @"},
	{kMonkey, 3, 69, nullptr},
	{kMonkey, 4, 69, nullptr},
	{kPuppy, 7, 329, "PUT # IN @"},
	{kGoggles, 2, 328, "THROW # INTO THE QUICKSAND"},
	{kGoggles, 5, 328, "THROW # INTO THE QUICKSAND"},
	{0, 2, 327, "THROW # INTO THE QUICKSAND"},
	{0, 5, 327, "THROW # INTO THE QUICKSAND"}
};

void climbRock(RunawayEngine &vm) {
	if (!vm.flag(kSprayed)) {
		if (!vm.flag(kSlipped))
			vm.say(1);
		vm.approach(317, 867, 0);
		vm.say(1, vm.flag(kSlipped) ? 2 : 1);
		vm.animate(8, 0, 8);
		vm.effect(96);
		vm.animate(8, 9, 70);
		vm.setPosition(317, 867, 3);
		vm.say(1, 3 + vm.randomVariant(2));
		vm.setFlag(kSlipped);
		return;
	}
	vm.approach(317, 867, 0);
	if (!vm.flag(kCaughtMonkey))
		vm.say(1, !vm.flag(kAttacked) ? 5 : vm.flag(kAttackedAgain) ? 12 : 11);
	else if (!vm.flag(kCrossed))
		vm.say(1, 13);
	vm.animate(8, 0, 8);
	vm.effect(97);
	vm.animate(8, 9, 36);
	if (!vm.flag(kCaughtMonkey)) {
		vm.movie(2);
		vm.setPosition(396, 892, 5);
		vm.say(1, vm.flag(kAttacked) ? 10 : 8);
		vm.changeFlag(vm.flag(kAttacked) ? kAttackedAgain : kAttacked);
	} else {
		vm.movie(1);
		vm.setPosition(805, 451, 3);
		vm.changeFlag(kUpperLevel);
		vm.animate(24, 0, 18);
		if (!vm.flag(kCrossed))
			vm.say(1, 15);
		vm.setFlag(kCrossed);
	}
}

void climbDown(RunawayEngine &vm) {
	const byte jumps = vm.flag(kJumped);
	vm.moveHead(RunawayHeadMovement::kDown, 1);
	if (!jumps)
		vm.moveHead(RunawayHeadMovement::kDown, 1);
	vm.say(8, jumps);
	vm.animate(10, 0, 48);
	vm.animate(10, 49, 61, true);
	vm.say(8, 3);
	vm.delay(120);
	// The camera stays on the ledge until Brian jumps out of view.
	vm.effect(jumps ? 99 : 98);
	vm.animate(jumps ? 12 : 30, 0, 0, true);
	vm.panTo(100, 400, 200);
	if (!jumps) {
		vm.say(8, 4);
		vm.animate(30, 10, 51);
	} else {
		vm.delay(340);
		vm.animate(12, 1, 15);
	}
	vm.changeFlag(kUpperLevel, 0);
	vm.changeFlag(kJumped, MIN<int>(jumps + 1, 2));
	vm.setPosition(348, 903, 5);
	if (jumps == 1)
		vm.say(8, 5);
}

void getGoggles(RunawayEngine &vm) {
	if (!vm.flag(kSawGoggles))
		vm.say(9, 1);
	vm.say(10);
	vm.lockCamera(true);
	vm.approach(160, 928, 5);
	vm.effect(93);
	vm.showItem(kBranch);
	vm.say(10, 1);
	vm.hideItem();
	vm.approach(887, 937, 7);
	vm.lockCamera(false);
	vm.animate(18, 0, 133);
	vm.changeFlag(kTookGoggles);
	vm.showItem(kGoggles);
	vm.say(10, 2);
	vm.hideItem();
	vm.setFlag(kSawGoggles);
}

void trapLemur(RunawayEngine &vm) {
	if (!vm.flag(kAttacked)) {
		vm.sayGlobal(1);
		return;
	}
	if (vm.flag(kCaughtMonkey)) {
		vm.say(20, 12);
		return;
	}
	const bool water = vm.flag(kPuppyWater), whiskey = vm.flag(kPuppyWhiskey);
	if (!vm.flag(kUsedPuppy))
		vm.say(20);
	else if (whiskey)
		vm.say(20, 8);
	else
		vm.say(20, water && !vm.flag(kTriedWater) ? 4 : 6);
	vm.approach(159, 893, 3);
	if (!vm.flag(kUsedPuppy))
		vm.say(20, 1);
	vm.animate(22, 0, 39);
	vm.movie(whiskey ? 5 : water ? 4 : 3);
	vm.setPosition(45, 915, 3);
	vm.queueTake(kPuppy);
	vm.changeFlag(kPuppyWater, 0);
	if (whiskey) {
		vm.say(20, 9);
		vm.approach(390, 925, 0xff, false);
		vm.approach(390, 910, 0);
		vm.say(20, 10);
		vm.reach(4, 0);
		vm.changeFlag(kCaughtMonkey);
		vm.showItem(kMonkey);
		vm.say(20, 11);
		vm.hideItem();
		vm.approach(390, 910, 7);
		vm.say(20, 13);
		vm.reach(4, 0);
		vm.changeFlag(kPuppyWhiskey, 0);
		vm.showItem(kPuppy, 2);
		vm.say(20, 14);
		vm.hideItem();
	} else {
		vm.approach(190, 915, 3);
		vm.say(20, !vm.flag(kUsedPuppy) ? 3 : water && !vm.flag(kTriedWater) ? 5 : 7);
		if (water)
			vm.setFlag(kTriedWater);
	}
	vm.setFlag(kUsedPuppy);
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301:
	case 302:
		if (vm.skippingExit()) {
			vm.changeFlag(kUpperLevel, action == 301);
			if (action == 301)
				vm.setPosition(805, 451, 3);
			else
				vm.setPosition(348, 903, 5);
		} else if (action == 301) {
			climbRock(vm);
		} else {
			climbDown(vm);
		}
		break;
	case 303:
		vm.say(4, vm.randomVariant(2));
		break;
	case 304:
		vm.say(2, !vm.flag(kSlipped) ? 0 : !vm.flag(kSprayed) ? 1 : vm.flag(kAttacked) ? 3 : 2);
		break;
	case 305:
	case 311:
		if (vm.flag(kTookGoggles)) {
			vm.say(3, 2 + vm.randomVariant(2));
		} else if (!vm.flag(kSawGoggles)) {
			vm.say(action == 305 ? 3 : 9);
			vm.approach(887, 937, 7);
			vm.say(9, 1);
			vm.setFlag(kSawGoggles);
		} else if (action == 305) {
			vm.say(3, 1);
		} else {
			vm.say(9, 2 + vm.randomVariant(2));
		}
		break;
	case 306:
		vm.say(5);
		break;
	case 307:
		vm.setFlag(kEnteredQuicksand);
		vm.goTo(1052);
		break;
	case 308:
		vm.say(6, vm.flag(kEnteredBridge));
		break;
	case 309:
		vm.setFlag(kEnteredQuicksand);
		vm.goTo(1091);
		break;
	case 310:
		vm.say(7, vm.flag(kJumped) != 0);
		break;
	case 312:
		getGoggles(vm);
		break;
	case 313:
		vm.say(11, vm.flag(kEnteredQuicksand));
		break;
	case 316:
		vm.say(13, vm.flag(kCrossed));
		break;
	case 317:
		vm.say(14);
		break;
	case 318:
		vm.say(15, vm.flag(kCrossed));
		break;
	case 319:
		if (vm.flag(kCrossed)) {
			vm.say(16, 2);
			break;
		}
		if (!vm.flag(kSawLedge)) {
			vm.approach(933, 935, 0);
			vm.moveHead(RunawayHeadMovement::kUp, 1);
			vm.approach(933, 935, 3);
			vm.moveHead(RunawayHeadMovement::kDown, 1);
		}
		vm.say(16, vm.flag(kSawLedge));
		vm.setFlag(kSawLedge);
		break;
	case 322:
		if (!vm.flag(kSlipped) || vm.flag(kSprayed)) {
			vm.say(17, vm.flag(kSprayed) ? 3 : 0);
		} else {
			vm.say(17, 1);
			vm.approach(317, 867, 0);
			vm.animate(28, 0, 14);
			vm.effect(91);
			vm.animate(28, 15, 26);
			vm.effect(100);
			vm.animate(28, 27, 36);
			vm.effect(92);
			vm.animate(28, 37, 78);
			vm.effect(101);
			vm.animate(28, 79, 100);
			vm.say(17, 2);
			vm.setFlag(kSprayed);
		}
		break;
	case 323:
		vm.approach(348, 895, 0xff);
		vm.moveHead(RunawayHeadMovement::kDown, 1);
		vm.say(12);
		if (vm.flag(kEnteredQuicksand)) {
			vm.delay(1000);
			vm.say(12, 1);
		}
		break;
	case 327:
	case 328:
		if (vm.randomVariant(100) < (action == 327 ? 50 : 30))
			vm.sayGlobal(4);
		else
			vm.say(action == 327 ? 18 : 19);
		break;
	case 329:
		trapLemur(vm);
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Hotspot kClimbedRock = {"ROCK", {317, 867}, {317, 867}, 304, 301, 0, -1, 4, 4, "CLIMB TO THE LEDGE"};

const Room kScene1110 = {
	kQuicksand, 1644, 1000, 34, {100, 0, 520, 400},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0, performAction
};

void RunawayEngine::setQuicksandLevel(bool upper) {
	// The two paths overlap on screen. Only the current level participates in pathfinding.
	setFlag(kUpperLevel, upper);
	for (uint i = 0; i < ARRAYSIZE(_quicksandZones); ++i) {
		const byte zone = _quicksandZones[i];
		_maps[i] = (zone >= 4) == upper ? zone : 0;
	}
	_camera = upper ? Common::Point(256, 0) : Common::Point(100, 400);
}

void RunawayEngine::enterQuicksand(uint entry) {
	if (entry == 1112) {
		_position = Common::Point(1635, 437);
		_facing = 5;
		approach(1480, 438, 5);
		return;
	}
	_position = Common::Point(30, 925);
	_facing = 1;
	if (!flag(kCaughtMonkey)) {
		startWalk(210, 925, 1);
		effect(90);
		animate(16, 0, 31);
		animate(16, 32, 90, true);
		say(0, !flag(kEnteredQuicksand) ? 0 : flag(kAttacked) ? 6 : 4);
		waitForWalk();
	} else {
		approach(210, 925, 1);
	}
	if (!flag(kEnteredQuicksand)) {
		say(0, 1);
		approach(400, 925, 1);
		moveHead(RunawayHeadMovement::kUp, 1);
		say(0, 2);
		approach(670, 945, 0);
		animate(20, 0, 38);
		effect(94);
		animate(20, 39, 69);
		effect(95);
		animate(20, 70, 93);
		approach(670, 945, 4);
		say(0, 3);
	} else if (flag(kAttacked) && !flag(kCaughtMonkey)) {
		say(0, 7);
	} else if (_restoredContent && !flag(kCaughtMonkey)) {
		say(0, 5);
	}
}

void RunawayEngine::drawQuicksand() {
	const uint animation = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	if (!flag(kTookGoggles) && animation != 18)
		drawGraphic(18);
	if (flag(kPuppyWhiskey) && !has(kPuppy))
		drawGraphic(flag(kCaughtMonkey) ? 33 : 32);
	if (animation == 16) {
		drawBrian();
		drawGraphic(16, frame);
	} else {
		drawActor();
	}
	if (animation == 28 && frame >= 40 && frame <= 90)
		drawGraphic(26, frame - 39);
	drawGraphic(4);
	drawGraphic(15);
	drawGraphic(5, 0, 55 - _camera.x / 8);
	drawGraphic(6, 0, 130 - _camera.x / 4, 200 - _camera.y / 2);
	drawGraphic(14, 0, -_camera.x / 3);
	drawGraphic(7, 0, 210 - _camera.x / 2);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
