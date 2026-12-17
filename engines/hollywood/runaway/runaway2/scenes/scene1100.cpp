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
	{"OUTSIDE OF THE HYDROPLANE", {948, 448}, {949, 447}, 301, 302, 0, 1, 4, 4, "GET OUT OF THE HYDROPLANE"},
	{"PILOT'S CABIN", {228, 281}, {228, 281}, 303, 304, 0, 1, 4, 4, "ENTER THE PILOT'S CABIN"},
	{"COMPARTMENT", {514, 482}, {600, 450}, 305, 306, 0, 1, 1, 2, "OPEN #"},
	{"BOXES", {1113, 523}, {1228, 482}, 307, 308, 0, 0, 1, 2, "GRAB SOMETHING FROM THE BOXES"},
	{"SHARD OF GLASS", {1046, 497}, {1105, 431}, 309, 310, 1, 1, 1, 2, nullptr},
	{"ITEMS THROWN ONTO THE FLOOR", {408, 409}, {}, 311, 312, -1, -1, 1, 2, nullptr},
	{"TAIL OF THE HYDROPLANE", {1687, 546}, {1687, 590}, 313, 314, 0, 0, 1, 4, nullptr}
};

const ItemAction kItems[] = {
	{kKey, 3, 315, "PUT # IN @"},
	{kTool, 3, 316, "FORCE OPEN COMPARTMENT"},
	{kBranch, 3, 318, nullptr},
	{kSnowshoes, 3, 319, nullptr},
	{kMonkey, 4, 70, nullptr}
};

const Response kResponses[] = {
	{318, 16}
};

void examineBoxes(RunawayEngine &vm) {
	if (vm.flag(kSawBoxes)) {
		vm.say(5, vm.restoredContentEnabled() && vm.flag(kSearchedBoxes) ? 2 + vm.randomVariant(2) : 2);
		return;
	}
	vm.approach(1113, 523, 1);
	vm.moveHead(RunawayHeadMovement::kDown, 1);
	vm.say(5);
	vm.approach(1113, 523, 3);
	vm.say(5, 1);
	vm.setFlag(kSawBoxes);
}

void useKey(RunawayEngine &vm) {
	if (!vm.flag(kWeldedKey)) {
		vm.say(13, vm.flag(kTriedKey));
		vm.setFlag(kTriedKey);
		return;
	}
	if (!vm.flag(kFiledKey)) {
		if (vm.flag(kTriedWeld)) {
			vm.say(13, 4);
			return;
		}
		vm.say(13, 2);
		vm.approach(514, 482, 3);
		vm.animate(26, 0, 27);
		vm.effect(83);
		vm.animate(26, 28, 35);
		vm.animate(26, 24, 48);
		vm.approach(514, 482, 3);
		vm.say(13, 3);
		vm.setFlag(kTriedWeld);
		return;
	}
	vm.say(13, 5);
	vm.approach(514, 482, 3);
	vm.animate(20, 0, 27);
	vm.effect(81);
	vm.animate(20, 28, 29);
	vm.effect(82);
	vm.moveDoor(18, true);
	vm.animate(20, 30, 35);
	vm.animate(20, 36, 70, true);
	vm.say(13, 6);
	vm.waitForDoor();
	vm.changeFlag(kUnlocked);
	vm.queueTake(kKey);
	vm.setPosition(514, 482, 3);
	vm.say(13, 7);
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301:
		if (!vm.flag(kSawDoor) && !vm.flag(kEnteredJungle))
			vm.approach(948, 448, 1);
		vm.say(1, vm.flag(kSawDoor) || vm.flag(kEnteredJungle));
		vm.setFlag(kSawDoor);
		break;
	case 302:
		vm.animate(12, 0, 18);
		vm.goTo(1051);
		break;
	case 303:
		vm.say(2, vm.flag(kSawCockpit));
		vm.setFlag(kSawCockpit);
		break;
	case 304:
		vm.animate(14, 0, 51);
		vm.goTo(1080);
		break;
	case 305:
		vm.say(3, !vm.flag(kUnlocked) ? 0 : vm.flag(kTookSnowshoes) ? 2 : 1);
		break;
	case 306:
		if (!vm.flag(kUnlocked)) {
			vm.say(4, vm.flag(kTriedKey));
		} else {
			vm.say(4, 2);
			if (!vm.flag(kTookSnowshoes)) {
				vm.say(4, vm.flag(kReadSign) ? 3 : 5);
				vm.setFlag(kReadBeforeShoes, vm.flag(kReadSign));
				vm.reach(6, 4);
				vm.changeFlag(kTookSnowshoes);
				vm.showItem(kSnowshoes);
				vm.say(4, 4);
				vm.hideItem();
			}
		}
		break;
	case 307:
		examineBoxes(vm);
		break;
	case 308: {
		if (vm.has(kPuppy)) {
			vm.say(6, 3);
			break;
		}
		if (!vm.flag(kSawBoxes))
			examineBoxes(vm);
		const bool replacement = vm.flag(kSearchedBoxes);
		if (replacement)
			vm.say(6, 4);
		vm.approach(1113, 523, 1);
		if (!replacement)
			vm.say(6);
		vm.reach(5, 5);
		vm.showItem(kPuppy);
		if (replacement) {
			vm.say(6, 5);
		} else {
			vm.say(6, 1);
			vm.say(6, 2);
			vm.setFlag(kSearchedBoxes);
		}
		vm.hideItem();
		break;
	}
	case 309:
		vm.moveHead(RunawayHeadMovement::kDown, 1);
		vm.say(7);
		break;
	case 310:
		vm.say(8);
		vm.reach(4, 0);
		vm.changeFlag(kTookGlass);
		vm.showItem(kGlass);
		vm.say(8, 1);
		vm.hideItem();
		break;
	case 311:
	case 312:
		if (vm.position().x > 490)
			vm.approach(490, 454, 7);
		else
			vm.approach(vm.position().x, vm.position().y, runawayFacingTo(vm.position(), Common::Point(481, 352)));
		if (action == 311) {
			vm.say(9);
			vm.say(9, vm.flag(kTookClip) ? 3 : vm.flag(kSawClip) ? 2 : 1);
			vm.setFlag(kSawClip);
			break;
		} else if (vm.flag(kTookClip)) {
			vm.say(10, 2);
			break;
		}
		vm.say(10);
		vm.approach(408, 409, 1);
		vm.reach(4, 0);
		vm.changeFlag(kTookClip);
		vm.showItem(kHairClip);
		vm.say(10, 1);
		vm.hideItem();
		break;
	case 313:
		vm.say(12, vm.randomVariant(2));
		break;
	case 314:
		vm.say(11, vm.flag(kSawTail));
		vm.approach(1687, 546, 1);
		vm.lookAround();
		vm.say(11, 2);
		vm.approach(1130, 550, 4);
		vm.setFlag(kSawTail);
		break;
	case 315:
		useKey(vm);
		break;
	case 316: vm.say(14); break;
	case 317: vm.say(15, vm.randomVariant(2)); break;
	case 319:
		vm.approach(vm.position().x, vm.position().y, 4);
		vm.say(17, vm.randomVariant(2));
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene1100 = {
	kPlane, 1688, 600, 30, {0, 0, 564, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0, performAction
};

void RunawayEngine::skipChapterOneIntro() {
	// The original skip destination is the cabin, after checking on Otto.
	_commands.clear();
	_animation = _heldAnimation = 0;
	_headMovement = RunawayHeadMovement();
	_walk.clear();
	_audio.stopSpeech();
	_speechIndex = -1;
	_subtitle.clear();
	goTo(1104);
}

void RunawayEngine::enterPlane(uint entry) {
	switch (entry) {
	case 1103:
		_position = Common::Point(1687, 546);
		_facing = 4;
		movie(10);
		animate(22, 0, 0);
		say(0);
		_commands.push({kRoomSound, 0});
		animate(22, 1, 114);
		animate(22, 115, 144, true);
		say(0, 1);
		setPosition(969, 513, 4);
		say(0, 2);
		approach(228, 281, 0);
		animate(14, 0, 27);
		goTo(1081);
		break;
	case 1101:
		_position = Common::Point(948, 448);
		_facing = 5;
		animate(10, 0, 19);
		break;
	case 1102:
		_position = Common::Point(228, 281);
		_facing = 4;
		animate(16, 0, 45);
		setPosition(228, 281, 4);
		if (!flag(kEnteredPlane)) {
			lookAround();
			say(0, 3);
			approach(348, 397, 3);
			lookAround();
			approach(729, 556, 3);
			lookAround();
			approach(1687, 546, 3);
			moveHead(RunawayHeadMovement::kLeft, 1);
			say(0, 4);
			approach(942, 546, 4);
			say(0, 5);
			changeFlag(kEnteredPlane);
		}
		break;
	case 1104:
		_position = Common::Point(942, 546);
		_facing = 4;
		say(0, 5);
		setFlag(kEnteredPlane);
		break;
	}
}

void RunawayEngine::drawPlane() {
	const uint animation = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	if (flag(kTookClip))
		drawGraphic(24);
	if (flag(kTookGlass))
		drawGraphic(25);
	if (_position.y >= 356) {
		drawGraphic(6, _roomTime / 80);
		drawGraphic(8, _roomTime / 80);
	}
	drawGraphic(18, flag(kUnlocked) ? (flag(kTookSnowshoes) ? 39 : 38) : _overlayFrame);
	if (animation == 20) {
		// Brian holds frame 44 for six ticks while the compartment opens independently.
		drawGraphic(20, frame <= 44 ? frame : MAX<uint>(44, frame - 5));
	} else {
		drawActor();
	}
	drawGraphic(4);
	drawGraphic(5, 0, 141 - _camera.x / 4);
	if (_position.y < 356) {
		drawGraphic(6, _roomTime / 80);
		drawGraphic(8, _roomTime / 80);
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
