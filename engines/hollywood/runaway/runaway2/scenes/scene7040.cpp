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
	{"CONTROL PANEL", {690, 517}, {708, 506}, 301, 302, 0, 1, 1, 2, "LOWER PLATFORM"},
	{"MOUTH", {463, 517}, {463, 429}, 303, 304, 0, 1, 1, 2, "CLIMB UP TO THE MOUTH"},
	{"ROOM", {}, {512, 599}, 306, 307, 0, 0, 1, 4, "JUMP TO THE GROUND"},
	{"EYE", {}, {455, 429}, 308, 309, 0, 0, 1, 2, "CLIMB TO THE EYE"},
	{"EYE", {}, {570, 429}, 308, 309, 0, 0, 1, 2, "CLIMB TO THE EYE"},
	{"NOSE", {}, {507, 429}, 310, 311, 0, 0, 1, 2, "CLIMB TO THE NOSE"},
	{"UPPER HEAD", {}, {507, 429}, 312, 313, 0, 0, 1, 2, "CLIMB TO THE TOP OF THE HEAD"},
	{"EAR", {}, {230, 429}, 314, 315, 0, 0, 1, 2, "CLIMB TO THE EAR"},
	{"EAR", {}, {788, 429}, 314, 315, 0, 0, 1, 2, "CLIMB TO THE EAR"},
	{"EARRING", {}, {100, 429}, 316, 317, 0, 0, 1, 2, nullptr},
	{"EARRING", {}, {880, 429}, 321, 322, 0, 0, 1, 2, nullptr},
	{"MOTORIZED CATWALK", {}, {512, 535}, 318, 319, 0, 0, 4, 4, "GO DOWN TO THE CATWALK"},
};

const ItemAction kItems[] = {
	{kWhip, 10, 320, nullptr},
	{kWhip, 11, 323, nullptr},
};

bool performAction(RunawayEngine &vm, uint action) {
	const bool raised = vm.flag(kRaisedCatwalk);
	switch (action) {
	case 301:
		vm.say(1, raised);
		break;
	case 302:
		if (raised) {
			const uint choice = vm.randomVariant(3);
			if (choice)
				vm.say(2, choice);
			else
				vm.sayGlobal(5);
		} else {
			if (!vm.flag(kReturnedFromHead))
				vm.say(2);
			vm.setFlag(kReturnedFromHead);
			if (!vm.skippingExit())
				vm.movie(422);
			vm.goTo(7023);
		}
		break;
	case 303:
		vm.say(3, vm.flag(kEnteredMouth) ? 1 + vm.randomVariant(2) : 0);
		break;
	case 304: case 305:
		if (!raised) {
			if (!vm.flag(kEnteredMouth))
				vm.say(4);
			vm.animate(5, 0, 48);
		}
		vm.goTo(7070);
		break;
	case 306: case 307: {
		const Flag tried = action == 306 ? kSawHeadRoom : kTriedHeadRoom;
		if (raised && !vm.flag(tried)) {
			vm.say(action - 300, 2);
			vm.setFlag(tried);
		} else {
			vm.say(action - 300, vm.randomVariant(raised && action == 307 ? 3 : 2));
		}
		break;
	}
	case 308:
		vm.say(8, vm.randomVariant(2));
		break;
	case 309: {
		const uint choice = vm.flag(kTriedEye) ? vm.randomVariant(3) : 1;
		if (choice)
			vm.say(9, choice - 1);
		else
			vm.sayGlobal(25);
		vm.setFlag(kTriedEye);
		break;
	}
	case 310: case 311:
		if (!vm.flag(kSawNose)) {
			vm.say(10);
			vm.say(10, 1);
			vm.setFlag(kSawNose);
		} else if (action == 310) {
			vm.say(10, 2 * vm.randomVariant(2));
		} else {
			vm.say(11, vm.randomVariant(2));
		}
		break;
	case 312:
		vm.say(12, vm.flag(kSawCrown) ? 1 + vm.randomVariant(2) : 0);
		vm.setFlag(kSawCrown);
		break;
	case 313:
		vm.say(13, vm.flag(kTriedCrown) ? vm.randomVariant(2) : 0);
		vm.setFlag(kTriedCrown);
		break;
	case 314:
		vm.say(14, vm.flag(kSawEar) ? vm.randomVariant(3) : 0);
		vm.setFlag(kSawEar);
		break;
	case 315:
		switch (vm.randomVariant(4)) {
		case 0: vm.say(15); break;
		case 1: vm.sayGlobal(25); break;
		case 2: vm.sayGlobal(14, vm.randomVariant(3)); break;
		case 3: vm.say(13); break;
		}
		break;
	case 316: case 321:
		vm.say(16, (action == 316 ? 2 : 0) + vm.randomVariant(2));
		break;
	case 317:
		vm.say(17, 2 + vm.flag(kClimbEarring));
		break;
	case 322:
		vm.say(17, vm.randomVariant(2));
		break;
	case 318:
		vm.say(18);
		break;
	case 319:
		vm.say(17, 3);
		break;
	case 320:
		if (!raised) {
			vm.say(20);
		} else if (!vm.has(kWalkieTalkie)) {
			if (!vm.flag(kNeedRadio)) {
				vm.say(20, 1);
				vm.say(20, 2);
				vm.setFlag(kNeedRadio);
			} else {
				vm.say(20, 2 + vm.randomVariant(2));
			}
		} else {
			vm.say(20, vm.flag(kNeedRadio) ? 3 : 1);
			vm.say(20, 4);
			vm.goTo(7130);
		}
		break;
	case 323:
		vm.say(20);
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene7040 = {
	kStatueHead, 1024, 600, 11, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0, performAction
};

const Hotspot kLowerPlatform = {"CONTROL PANEL", {690, 517}, {708, 506}, 301, 302, 0, 1, 1, 4, "LOWER PLATFORM"};
const Hotspot kEnterStatueMouth = {"MOUTH", {463, 517}, {463, 429}, 303, 305, 0, 1, 4, 4, "GO INTO THE MOUTH"};

void RunawayEngine::enterStatueHead(uint entry) {
	if (entry == 7043) {
		setPosition(505, 402, 5);
		const byte visits = flag(kOverheardTarantula);
		switch (visits == 3 && randomVariant(2) ? 1 + randomVariant(2) : visits) {
		case 0:
			reply(0, 1, 28);
			reply(0, 2, 36);
			reply(0, 3, 36);
			say(0, 4);
			break;
		case 1:
			reply(0, 5, 36);
			reply(0, 6, 28);
			reply(0, 7, 36);
			break;
		case 2:
			reply(0, 8, 28);
			reply(0, 9, 28);
			reply(0, 10, 36);
			break;
		default:
			say(0, 11);
			return;
		}
		if (visits < 3)
			setFlag(kOverheardTarantula, visits + 1);
	} else if (entry == 7042) {
		setPosition(463, 517, 5);
		animate(7, 0, 39);
	} else {
		if (entry == 7040)
			movie(421);
		setPosition(690, 517, 1);
		if (!flag(kVisitedHead))
			say(0);
		setFlag(kVisitedHead);
	}
}

void RunawayEngine::faceStatueHotspot(byte id) {
	// Only Brian's head is visible when the catwalk is raised.
	const uint target = id == 8 || id == 10 ? 16 : id == 1 || id == 9 || id == 11 ? 35 : 0;
	if (target == _npcFrame)
		return;
	if (!_npcFrame || !target) {
		if (target == 16 || _npcFrame == 16)
			animate(9, target ? 11 : 15, target ? 15 : 11);
		else
			animate(9, target ? 51 : 46, target ? 46 : 51);
	} else {
		animate(9, target == 35 ? 27 : 34, target == 35 ? 34 : 27);
	}
	_npcFrame = target;
}

void RunawayEngine::drawStatueHead() {
	if (flag(kRaisedCatwalk)) {
		const uint mouth = _speechIndex >= 0 && !_npcSpeaking ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
		drawGraphic(9, _animation ? _animationFrame : _npcFrame + mouth);
	} else {
		drawActor();
		drawGraphic(4);
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
