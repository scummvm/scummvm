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
	{"DOOR TO PILOT'S CABIN", {}, {}, 301, 302, -1, -1, 4, 4, "EXIT THE PILOT'S CABIN"},
	{"CENTRAL GLOVE COMPARTMENT", {}, {}, 303, 304, -1, -1, 1, 2, "OPEN #"},
	{"CO-PILOT'S CONTROLS", {}, {}, 307, 306, -1, -1, 1, 2, "USE CONTROLS"},
	{"PILOT'S CONTROLS", {}, {}, 305, 306, -1, -1, 1, 2, "USE CONTROLS"},
	{"RADIO", {}, {}, 308, 309, -1, -1, 1, 2, "USE #"},
	{"LEVER", {}, {}, 310, 311, -1, -1, 1, 2, "ACTIVATE #"},
	{"CEILING LEVERS", {}, {}, 312, 313, -1, -1, 1, 2, "ACTIVATE #"},
	{"BOTTLE OF WHISKEY", {}, {}, 314, 315, -1, -1, 1, 2, nullptr},
	{"BINOCULARS", {}, {}, 316, 317, -1, -1, 1, 2, nullptr},
	{"ELVIS TOY", {}, {}, 318, 319, -1, -1, 1, 2, nullptr},
	{"GLOVE COMPARTMENT", {}, {}, 320, 321, -1, -1, 1, 2, "SEARCH INSIDE OF THE #"},
	{"CO-PILOT'S GLOVE COMPARTMENT", {}, {}, 322, 323, -1, -1, 1, 2, "SEARCH INSIDE OF THE #"}
};

const ItemAction kItems[] = {
	{kHairClip, 6, 324, "BLOCK THE LEVER USING GINA'S #"}
};

void moveLever(RunawayEngine &vm) {
	if (vm.flag(kLeverFixed)) {
		vm.say(10, 3);
		return;
	}
	if (vm.flag(kLeverOpen)) {
		vm.animate(22, 1, 7);
		vm.effect(54);
		vm.animate(22, 8, 12);
		vm.changeFlag(kLeverOpen, 0);
		vm.effect(51);
		vm.animate(22, 16, 13);
		vm.animate(22, 6, 1);
		if (!vm.flag(kClosedLever) && !vm.flag(kLeverSlips))
			vm.say(10, 1);
		vm.setFlag(kClosedLever);
	} else {
		vm.animate(22, 1, 6);
		vm.animate(22, 13, 16);
		vm.effect(55);
		vm.animate(22, 12, 10);
		vm.changeFlag(kLeverOpen);
		vm.effect(50);
		vm.animate(22, 9, 1);
		// Each pull shortens the time the lever holds, down to five seconds.
		const byte pulls = vm.flag(kLeverPulls);
		vm.setRoomTimer((30 - 5 * pulls) * 1000);
		vm.changeFlag(kLeverPulls, MIN<int>(5, pulls + 1));
		if (!pulls || vm.flag(kLeverSlips))
			vm.say(10, vm.flag(kLeverSlips) ? 2 : 0);
	}
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301:
		vm.say(1, vm.randomVariant(2));
		break;
	case 302:
		vm.effect(63);
		vm.animate(4, 17, 0);
		vm.goTo(1102);
		break;
	case 303:
		if (!vm.flag(kGloveOpen))
			vm.say(2, vm.flag(kOpenedGloveBox));
		else
			vm.say(2, vm.flag(kTookWhiskey) && vm.flag(kTookBinoculars) ? 3 + vm.randomVariant(2) : 2);
		break;
	case 304:
		vm.animate(24, 1, 5);
		vm.effect(vm.flag(kGloveOpen) ? 53 : 52);
		vm.animate(24, 6, 13);
		vm.changeFlag(kGloveOpen, !vm.flag(kGloveOpen));
		vm.animate(24, 13, 1);
		if (!vm.flag(kOpenedGloveBox)) {
			vm.say(3);
			vm.setFlag(kOpenedGloveBox);
		}
		break;
	case 305:
		vm.say(6, vm.flag(kTriedControls));
		break;
	case 306:
		vm.say(5);
		vm.animate(12, 0, 5);
		vm.effect(62);
		vm.animate(12, 6, 45);
		vm.say(5, 1 + vm.randomVariant(2));
		vm.setFlag(kTriedControls);
		break;
	case 307:
		vm.say(4);
		break;
	case 308:
		vm.say(7, vm.flag(kTriedRadio));
		break;
	case 309:
		if (!vm.flag(kTriedRadio))
			vm.say(8);
		vm.animate(14, 0, 8);
		vm.effect(56);
		vm.animate(14, 9, 17);
		vm.effect(57);
		vm.animate(14, 18, 30);
		vm.effect(57);
		vm.animate(14, 31, 40);
		vm.say(8, vm.flag(kTriedRadio) ? 2 + vm.randomVariant(2) : 1);
		vm.setFlag(kTriedRadio);
		break;
	case 310:
		vm.say(9, vm.flag(kLeverFixed) ? 2 : vm.flag(kLeverPulls) != 0);
		break;
	case 311:
		moveLever(vm);
		break;
	case 312:
		vm.say(11, vm.flag(kTriedSwitches));
		break;
	case 313:
		vm.say(12, vm.flag(kTriedSwitches));
		vm.animate(18, 0, 17);
		for (uint i = 0; i < 4; ++i) {
			vm.effect(58);
			vm.animate(18, 16, 11);
			vm.effect(59);
			vm.animate(18, 12, 17);
		}
		vm.animate(18, 16, 0);
		vm.setFlag(kTriedSwitches);
		break;
	case 314:
		vm.sayGlobal(54, 2);
		break;
	case 315:
	case 317:
		vm.animate(24, 1, 4);
		vm.changeFlag(action == 315 ? kTookWhiskey : kTookBinoculars);
		vm.showItem(action == 315 ? kWhiskey : kBinoculars);
		vm.say(action == 315 ? 13 : 14);
		vm.hideItem();
		vm.animate(24, 4, 1);
		break;
	case 316:
		vm.sayGlobal(60);
		break;
	case 318:
	case 319:
		vm.say(action == 318 ? 15 : 16, vm.randomVariant(2));
		break;
	case 320:
	case 321:
		if (!vm.flag(kTookMagnifier)) {
			vm.say(17);
			vm.animate(30, 1, 3);
			vm.showItem(kMagnifier);
			vm.say(17, 1);
			vm.hideItem();
			vm.animate(30, 3, 0);
			vm.setFlag(kTookMagnifier);
		} else if (action == 320) {
			vm.say(17, 2);
		} else {
			vm.say(18, vm.randomVariant(2));
		}
		break;
	case 322:
	case 323:
		if (action == 322 || !vm.flag(kSawGloveBox))
			vm.say(19);
		else
			vm.say(20, vm.randomVariant(2));
		vm.setFlag(kSawGloveBox);
		break;
	case 324:
		if (!vm.flag(kLeverSlips)) {
			vm.say(21, 3);
		} else if (!vm.flag(kLeverOpen)) {
			vm.say(21);
		} else {
			vm.say(21, 1);
			vm.animate(28, 0, 16);
			vm.effect(60);
			vm.changeFlag(kLeverFixed);
			vm.animate(28, 17, 27);
			vm.say(21, 2);
			vm.take(kHairClip);
		}
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene1080 = {
	kCockpit, 1024, 600, 40, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0, performAction
};

void RunawayEngine::enterCockpit(uint entry) {
	_position = Common::Point(512, 450);
	_facing = 0;
	effect(61);
	if (entry == 1081) {
		animate(32, 0, 39);
		animate(32, 40, 52, true);
		say(0);
		animate(32, 53, 65);
		goTo(1102);
		return;
	}
	animate(4, 0, 17);
	if (!flag(kEnteredCockpit)) {
		say(0, 1);
		say(0, 2);
		setFlag(kEnteredCockpit);
	} else if (!randomVariant(4)) {
		say(0, 3 + randomVariant(2));
	}
}

void RunawayEngine::updateCockpit(uint elapsed) {
	if (!canSaveGameStateCurrently()) {
		_overlay = 0;
		return;
	}

	// Brian can also discover the loose lever by waiting in the cockpit.
	if (flag(kLeverOpen) && !flag(kLeverFixed)) {
		_roomTimer -= MIN<uint32>(_roomTimer, elapsed);
		if (!_roomTimer) {
			effect(54);
			animate(20, 3, 0);
			effect(51);
			changeFlag(kLeverOpen, 0);
			setFlag(kClosedLever);
			const byte slips = flag(kLeverSlips);
			say(22, slips ? slips : 3);
			setFlag(kLeverSlips, MIN<int>(2, slips + 1));
			_overlay = 0;
			return;
		}
	}

	if (_roomAnimTick + elapsed < 60)
		return;

	// The overhead view uses seated gestures instead of Brian's walking sprites.
	if (!_overlay) {
		if (!randomVariant(80)) {
			_overlay = 6;
			_overlayFrame = 10;
			_npcHold = randomVariant(5) + (randomVariant(2) ? 16 : 0);
		} else if (!randomVariant(240)) {
			_overlay = 8;
			_overlayFrame = 0;
			_npcHold = 1 + randomVariant(3);
		}
	} else if (_overlay == 6) {
		if (_overlayFrame != _npcHold)
			_overlayFrame += _overlayFrame < _npcHold ? 1 : -1;
		else if (_npcHold == 10)
			_overlay = 0;
		else if (!randomVariant(25))
			_npcHold = 10;
	} else if (!_npcHold) {
		if (!_overlayFrame)
			_overlay = 0;
		else
			--_overlayFrame;
	} else if (++_overlayFrame == 20) {
		_overlayFrame = 7;
		--_npcHold;
	}
}

void RunawayEngine::drawCockpit() {
	const uint animation = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	if (animation != 18 || frame < 12)
		drawGraphic(16);
	if (animation != 28 || frame < 15) {
		uint lever = flag(kLeverFixed) ? 4 : flag(kLeverOpen) ? 3 : 0;
		if (animation == 22 && frame >= 9 && frame <= 12)
			lever = 12 - frame;
		drawGraphic(20, animation == 20 ? frame : lever);
	}
	if (animation != 12)
		drawGraphic(10);
	const uint compartment = flag(kTookWhiskey) ? (flag(kTookBinoculars) ? 26 : 36) : (flag(kTookBinoculars) ? 38 : 34);
	uint lid = flag(kGloveOpen) ? 8 : 0;
	if (animation == 24 && frame >= 6 && !_reverseAnimation)
		lid = flag(kGloveOpen) ? 13 - frame : frame - 5;
	drawGraphic(compartment, lid);
	if (animation && animation != 20)
		drawGraphic(animation, frame);
	else if (_overlay)
		drawGraphic(_overlay, _overlayFrame);
	else
		drawGraphic(6, 10);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
