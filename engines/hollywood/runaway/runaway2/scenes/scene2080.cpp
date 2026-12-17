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

const Hotspot kDemoBottle = {"BOTTLE", {350, 495}, {365, 455}, 303, 304, 0, 0, 1, 2, nullptr};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"DOWNHILL", {0, 540}, {130, 540}, 301, 302, 0, -1, 4, 4, "GO DOWNHILL"},
	{"PROFESSOR SIMON'S HOUSE", {288, 545}, {124, 58}, 303, 304, 0, -1, 4, 4, nullptr},
	{"SHELTER", {1465, 749}, {1580, 310}, 305, 306, 0, -1, 4, 4, nullptr},
	{"PLANT", {596, 538}, {552, 441}, 307, 308, 0, 0, 1, 2, nullptr},
	{"BACKPACK", {433, 493}, {390, 475}, 309, 310, 0, 0, 1, 2, nullptr},
	{"SURVEILLANCE KIT", {418, 531}, {230, 535}, 311, 312, 0, 0, 1, 2, nullptr},
	{"WAZOWSKI", {418, 531}, {295, 505}, 313, 314, 0, 1, 1, 3, nullptr},
	{"BEAR CLAWS", {433, 493}, {390, 475}, 315, 316, 0, 0, 1, 2, nullptr},
	{"BOTTLE", {451, 499}, {390, 475}, 317, 318, 0, 0, 1, 2, nullptr},
	{"MOOSE HEAD", {0, 0}, {390, 475}, 319, 320, 0, 0, 1, 2, nullptr},
	{"JOSHUA", {}, {1266, 336}, 321, 322, 0, 0, 1, 3, nullptr},
};

const ItemAction kItems[] = {
	{kStick, 7, 330, "GIVE # TO WAZOWSKI"},
	{kMooseHead, 5, 323, "PUT THE MOOSE HEAD IN THE BACKPACK"},
	{kMooseHead, 7, 326, "GIVE # TO WAZOWSKI"},
	{kBottle, 5, 329, "PUT # IN THE BACKPACK"},
	{kBottle, 7, 327, "GIVE # TO WAZOWSKI"},
	{kBottle, 9, 324, "TRADE BOTTLES"},
	{kNoItem, 5, 325, "PUT # IN THE BACKPACK"},
	{kNoItem, 7, 328, "GIVE # TO WAZOWSKI"},
};

const Response kResponses[] = {
	{320, 20}, {323, 23}, {330, 27},
};

const Topic kTopics[] = {
	{0, 0, 10, 0, 0, true, true},
	{0, 1, 15, 1, 1, false, true},
	{0, 2, 11, 2, 2, true, true},
	{0, 3, 11, 3, 3, false, true},
	{0, 4, 12, 4, 4, true, true},
	{0, 5, 22, 5, 5, false, true},
	{0, 6, 13, 6, 6, false, true},
	{0, 7, 14, 7, 7, false, true},
	{0, 8, 30, 8, 8, false, true},
	{0, 9, 255, 9, 9, true, false},
	{10, 0, 10, 10, 10, true, true},
	{10, 1, 10, 11, 11, true, true},
	{10, 2, 20, 13, 13, true, true},
	{10, 3, 21, 14, 14, true, true},
	{10, 4, 22, 15, 15, true, true},
	{10, 5, 0, 16, 16, true, false},
	{11, 0, 11, 17, 17, true, true},
	{11, 1, 11, 18, 18, true, true},
	{11, 2, 11, 19, 19, true, true},
	{11, 3, 11, 20, 20, true, true},
	{11, 4, 0, 21, 21, true, false},
	{12, 0, 12, 22, 22, true, true},
	{12, 1, 12, 23, 23, true, true},
	{12, 2, 0, 24, 24, true, false},
	{13, 0, 13, 25, 25, true, true},
	{13, 1, 13, 26, 26, true, true},
	{13, 2, 13, 27, 27, true, true},
	{13, 3, 13, 28, 28, true, true},
	{13, 4, 0, 29, 29, true, false},
	{14, 0, 14, 30, 30, true, true},
	{14, 1, 40, 31, 31, true, false},
	{15, 0, 255, 55, 55, true, true},
	{15, 1, 255, 58, 58, true, true},
	{15, 2, 255, 62, 62, true, true},
	{15, 3, 0, 65, 65, true, false},
	{20, 0, 20, 32, 32, true, true},
	{20, 1, 20, 33, 33, true, true},
	{20, 2, 20, 34, 34, true, true},
	{20, 3, 10, 35, 35, true, false},
	{21, 0, 21, 36, 36, true, true},
	{21, 1, 21, 37, 37, true, true},
	{21, 2, 21, 38, 38, true, true},
	{21, 3, 21, 39, 39, true, true},
	{21, 4, 21, 40, 40, true, true},
	{21, 5, 10, 41, 41, true, false},
	{22, 0, 22, 42, 42, true, true},
	{22, 1, 22, 43, 43, true, true},
	{22, 2, 10, 44, 44, true, false},
	{30, 0, 30, 49, 49, true, true},
	{30, 1, 30, 50, 50, true, true},
	{30, 2, 30, 51, 51, true, true},
	{30, 3, 30, 52, 52, true, true},
	{30, 4, 0, 53, 53, true, false},
	{40, 0, 40, 45, 45, true, true},
	{40, 1, 40, 46, 46, true, true},
	{40, 2, 40, 48, 48, true, true},
};

bool performAction(RunawayEngine &vm, uint action) {
	if (!vm.isDemo()) {
		if (action == 329)
			action = 325;
		else if (action == 330)
			action = 328;
	}
	switch (action) {
	case 301:
		// The full game registers these descriptions but leaves Look unassigned.
		if (vm.isDemo() || vm.restoredContentEnabled())
			vm.say(1, vm.flag(kVisitedRiver));
		break;
	case 302:
		if (!vm.isDemo() && vm.flag(kWazowskiAway) && !vm.flag(kBearGone)) {
			vm.say(2, 1 + vm.randomVariant(2));
			break;
		}
		if (!vm.flag(kVisitedRiver))
			vm.say(2);
		vm.approach(0, 540, 0xff);
		vm.goTo(vm.isDemo() ? 2031 : 2033);
		break;
	case 303:
		if (vm.isDemo())
			vm.say(52, vm.flag(kKnowsBearScent));
		else
			vm.say(3);
		break;
	case 304:
		if (!vm.isDemo()) {
			vm.approach(288, 545, 0xff);
			vm.goTo(2013);
			break;
		}
		if (!vm.flag(kWazowskiAway)) {
			vm.say(18);
			break;
		}
		vm.say(53);
		vm.approach(350, 495, 1);
		vm.reach(5, 4);
		vm.changeFlag(kTookBottle);
		vm.showItem(kBottle, 3);
		vm.say(53, 1);
		vm.say(53, 2);
		vm.hideItem();
		break;
	case 305: {
		const uint variants = vm.restoredContentEnabled() ? 3 : 2;
		vm.say(5, !vm.isDemo() && vm.flag(kLookedShelter) ? vm.randomVariant(variants) : 0);
		vm.setFlag(kLookedShelter);
		break;
	}
	case 306:
		if (vm.isDemo() || !vm.flag(kLeftLookout)) {
			vm.say(6);
			vm.setFlag(kLeftLookout);
		}
		vm.approach(1465, 749, 0xff);
		vm.goTo(2071);
		break;
	case 307:
		vm.say(7, vm.flag(kDeliveredLeaf) ? 2 : vm.flag(kAskedSushiRecipe));
		vm.setFlag(kSawLeaf);
		break;
	case 308:
		if (vm.flag(kTookLeaf)) {
			vm.say(8, 4);
		} else {
			if (!vm.flag(kSawLeaf))
				vm.say(7, vm.flag(kAskedSushiRecipe));
			vm.say(8, vm.flag(kAskedSushiRecipe) ? 2 : 0);
			vm.approach(596, 538, 7);
			vm.animate(20, 0, 66);
			vm.animate(20, 9, 9);
			vm.changeFlag(kTookLeaf);
			vm.receive(kLeaf, 8, vm.flag(kAskedSushiRecipe) ? 3 : 1, 3);
			vm.animate(20, 8, 0);
		}
		break;
	case 309: case 321: case 325:
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 322:
		vm.say(22);
		break;
	case 310:
		vm.say(10, (vm.flag(kWazowskiAway) ? 2 : 0) + vm.randomVariant(2));
		break;
	case 311:
		if (!vm.flag(kExaminedKit)) {
			vm.say(11);
			vm.approach(418, 531, 7);
			vm.say(11, 1);
			vm.setFlag(kExaminedKit);
		} else if (!vm.flag(kExaminedKitAgain)) {
			vm.say(11, 2);
			vm.setFlag(kExaminedKitAgain);
		} else {
			vm.say(11, 3);
		}
		break;
	case 312:
		vm.say(12, vm.flag(kWazowskiAway) && vm.flag(kBearGone));
		break;
	case 313: case 327:
		vm.say(action - 300, vm.randomVariant(3));
		break;
	case 314:
		if (!vm.flag(kMetWazowski)) {
			for (uint i = 0; i < 24; i += 2) {
				vm.say(14, i);
				vm.reply(14, i + 1);
			}
			vm.setFlag(kMetWazowski);
		}
		vm.say(14, 24);
		vm.reply(14, 25);
		vm.converse();
		break;
	case 315:
		vm.say(15, vm.flag(kExaminedClaws));
		vm.setFlag(kExaminedClaws);
		break;
	case 316:
		vm.say(16, vm.flag(kTriedClaws));
		vm.setFlag(kTriedClaws);
		break;
	case 317:
		vm.say(17, vm.flag(kSwitchedBottles) ? 2 + vm.flag(kWazowskiAway) : vm.flag(kKnowsBearScent));
		break;
	case 318:
		if (vm.flag(kSwitchedBottles))
			vm.say(18, 1 + vm.flag(kWazowskiAway));
		else if (vm.restoredContentEnabled() && vm.flag(kKnowsBearScent) && vm.randomVariant(2))
			vm.say(54);
		else
			vm.say(18);
		break;
	case 319:
		vm.say(19, vm.flag(kKnowsBearScent) ? vm.randomVariant(2) : 0);
		break;
	case 324:
		if (vm.flag(kSwitchedBottles)) {
			vm.say(24, 4);
		} else if (!vm.flag(kKnowsBearScent)) {
			vm.say(24);
		} else if (!vm.flag(kWazowskiAway)) {
			vm.say(24, 1);
		} else {
			vm.say(24, 2);
			vm.approach(451, 499, 7);
			vm.animate(28, 0, 61);
			vm.changeFlag(kSwitchedBottles);
			vm.say(24, 3);
		}
		break;
	case 326:
		if (!vm.flag(kHeadBleached)) {
			vm.say(26);
		} else if (!vm.flag(kHeadCut)) {
			vm.say(26, 1);
		} else {
			vm.say(26, 2);
			vm.approach(398, 493, 0);
			vm.animate(26, 0, 50);
			vm.queueTake(kMooseHead);
			vm.changeFlag(kGaveDisguise);
			vm.say(26, 3);
			vm.approach(418, 531, 7);
			vm.say(23, 1);
			vm.reply(23, 2);
			vm.say(23, 3);
			vm.animate(45, 206, 220);
			vm.reply(23, 4);
			vm.reply(23, 5);
			vm.say(23, 6);
			vm.reply(23, 7);
			vm.say(23, 8);
			if (vm.flag(kMadeHole)) {
				vm.say(23, 9);
				vm.reply(23, 10);
				vm.sendWazowskiFishing();
			} else {
				vm.reply(23, 17);
			}
		}
		break;
	case 328:
		switch (vm.randomVariant(3)) {
		case 0: vm.say(28, 1); break;
		case 1: vm.sayGlobal(10); break;
		default: vm.sayGlobal(32, 1); break;
		}
		break;
	case 329:
		vm.sayGlobal(11, 2);
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

void RunawayEngine::talkToWazowski(const Topic &topic) {
	say(80, topic.question);
	if (_page == 0 && topic.slot == 9 && !flag(kDinnerInvitation)) {
		if (_demo) {
			reply(90, 71);
			say(80, 71);
			reply(90, 72);
			say(80, 72);
		} else {
			reply(90, 54);
			say(80, 54);
		}
		setFlag(kDinnerInvitation);
	}
	if (_page == 0 && topic.slot == 1 && !flag(kKnowsBearScent)) {
		reply(90, 66);
		say(80, 66);
		reply(90, 67);
		sendWazowskiFishing();
		return;
	}
	if (_demo && (topic.question == 23 || topic.question == 40))
		reply(90, topic.question == 23 ? 73 : 74);
	else
		reply(90, topic.answer);
	if (!_demo) {
		switch (topic.question) {
		case 2: setFlag(kAskedBears); break;
		case 34: setFlag(kAskedStick); break;
		case 45: setFlag(kAskedArchibald); break;
		case 46:
			setFlag(kAskedLocation);
			if (_restoredContent)
				say(80, 47);
			break;
		case 48: setFlag(kAskedMusic); break;
		case 50: setFlag(kAskedGuitar); break;
		default: break;
		}
		if (_page == 40 && flag(kAskedArchibald) && flag(kAskedLocation) && flag(kAskedMusic))
			enableQuestion(8);
	}
	if (_page == 10 && topic.slot == 1) {
		say(80, 12);
		reply(90, 12);
		setFlag(kNeedDisguise);
	}
	if (_page == 10 && topic.slot == 4)
		setFlag(kSawClaw);
	if (_page == 15 && topic.slot < 3) {
		const byte last[] = {57, 61, 64};
		for (uint j = topic.question + 1; j <= last[topic.slot]; ++j) {
			say(80, j);
			reply(90, j);
		}
		sendWazowskiFishing();
	}
	if (topic.next != 255) {
		_page = topic.next;
		converse(255);
	}
}

void RunawayEngine::sendWazowskiFishing() {
	_roomTimer = (30 + randomVariant(15)) * 1000;
	animate(47, 0, 0);
	changeFlag(kWazowskiAway);
	animate(47, 1, 23, true);
	say(23, 11);
	animate(47, 24, 69, true);
	reply(23, 12);
	animate(47, 70, 197, true);
	reply(23, 13);
	changeFlag(kKnowsBearScent);
	if (flag(kSwitchedBottles)) {
		say(29, 1);
		movie(19);
		say(29);
		changeFlag(kBearGone);
	}
}

const Room kScene2080 = {
	kLookout, 1672, 750, 51, {110, 10, 638, 10},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics), performAction
};

void RunawayEngine::wazowskiCues(uint first, uint last) {
	if (_animation != 47) {
		static const AnimationCue cues[] = {
			{kLookout, 26, 12, 113, 1}, {kLookout, 28, 43, 111, 1},
			{kLookout, 28, 45, 119, 1}, {kLookout, 28, 47, 111, 1}
		};
		playAnimationCues(cues, ARRAYSIZE(cues), first, last);
		return;
	}
	static const uint16 footsteps[] = {3, 11, 148, 154, 160, 165, 173, 180, 187, 194,
		203, 210, 217, 224, 231, 238, 245, 250, 278, 284, 290, 295};
	for (uint frame : footsteps) {
		if (first <= frame && frame <= last)
			animationFootstep(3, 47, frame);
	}
	if (first <= 28 && last >= 28)
		_audio.playEffect(117);
	// The separate equipment animations continue after Wazowski leaves the screen.
	if ((first <= 1 && last >= 1) || (first <= 216 && last >= 216)) {
		_overlay = first <= 1 ? 49 : 50;
		_overlayFrame = 0;
	}
}

void RunawayEngine::advanceWazowski() {
	const uint frame = _npcFrame;
	if (!_overlay && (frame == 61 || frame == 127 || frame == 142 || frame == 157 || frame == 230)) {
		_overlay = frame == 61 ? 40 : frame == 127 ? 41 : frame == 142 ? 42 : frame == 157 ? 43 : 44;
		_overlayFrame = 0;
	}
	if (frame == 30 || frame == 38 || frame == 66 || frame == 125 || frame == 163 || frame == 168 || frame == 235 || frame == 240)
		animationFootstep(3, 45, frame);
	if (frame == 78)
		_audio.playEffect(108 + randomVariant(3));
	switch (frame) {
	case 0: {
		const uint choice = randomVariant(100);
		_npcFrame = choice < 50 ? 1 : choice < 70 ? 20 : choice < 80 ? 39 : choice < 90 ? 58 : choice < 95 ? 127 : 141;
		_npcDirection = 1;
		if (_npcFrame >= 127)
			_npcHold = 5 + randomVariant(_npcFrame == 127 ? 50 : 60);
		break;
	}
	case 19: case 38: case 57: case 126: case 247:
		_npcFrame = 0;
		break;
	case 127: case 141:
		_npcFrame = _npcDirection < 0 ? 0 : frame + 1;
		break;
	case 140: case 150:
		if (_npcHold) {
			--_npcHold;
		} else {
			_npcDirection = -1;
			--_npcFrame;
		}
		break;
	case 170:
		if (!_npcTalking) {
			_npcFrame = 229;
		} else if (_speechIndex < 0 || !_npcSpeaking) {
			if (_npcHold)
				--_npcHold;
			else if (!randomVariant(25))
				_npcHold = 1;
			else if (!randomVariant(160))
				_npcFrame = randomVariant(2) ? 190 : 206;
		}
		break;
	case 205: case 228:
		_npcFrame = 170;
		break;
	default:
		_npcFrame += _npcDirection;
		break;
	}
}

void RunawayEngine::drawLookout() {
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const uint tick = _roomTime / 80;
	const byte zone = walkZone(_position);
	// The trail to Professor Simon's house runs behind the entire lookout.
	const bool behindPack = zone == 13 || _position.y < 460;
	const bool behindCamera = zone == 13 || _position.y < 496;

	drawGraphic(6);
	drawGraphic(38, tick % 8);
	drawGraphic(36, tick);
	if (!_demo && flag(kAteSushi))
		drawGraphic(8, tick);
	if (behindPack) {
		drawActor();
		if (zone == 13)
			drawGraphic(7);
	}

	drawGraphic(12);
	if (anim == 26 && frame >= 10 && frame < 31)
		drawGraphic(34, frame - 9);
	else
		drawGraphic(30, (flag(kGaveDisguise) && !flag(kWazowskiAway)) || (anim == 26 && frame >= 31));
	drawGraphic(24, anim == 28 && frame >= 39 && frame <= 48 ? 0 : 1);
	drawGraphic(32, !flag(kWazowskiAway));
	if (_demo)
		drawGraphic(20, !flag(kTookBottle));
	if (!behindPack && behindCamera)
		drawActor();
	if (_position.y < 495 || zone == 13)
		drawGraphic(flag(kTookLeaf) ? 14 : 13);

	// The camera masks Wazowski even when Brian is in front of both of them.
	if (anim == 47 || _animation == 45)
		drawGraphic(anim, frame);
	else if (!flag(kWazowskiAway)) {
		const bool speaking = _npcFrame == 170 && _speechIndex >= 0 && _npcSpeaking;
		drawGraphic(45, speaking ? 248 + _audio.mouth(_system->getMillis() - _speechStart) : _npcFrame);
		if (_npcFrame == 170 && _npcHold == 1 && !speaking)
			drawGraphic(45, 257);
	}
	drawGraphic(22, _npcFrame >= 58 && _npcFrame <= 126 ? 0 : 1);
	if (_overlay)
		drawGraphic(_overlay, _overlayFrame);
	drawGraphic(11);
	if (!behindCamera)
		drawActor();
	if (zone == 15)
		drawGraphic(10);
	drawGraphic(4, 0, 5 - _camera.x / 4);
	drawGraphic(5, 0, 25 - _camera.x / 4);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
