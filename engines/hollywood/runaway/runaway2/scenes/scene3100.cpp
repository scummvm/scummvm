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

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"BEACH", {0, 1175}, {-100, 1400}, 301, 302, 0, 3, 4, 4, "GO TOWARDS THE MIDDLE OF THE BEACH"},
	{"BEACH", {1023, 1160}, {1200, 1400}, 301, 303, 0, 3, 4, 4, "GO TOWARDS THE BEACH"},
	{"BUCKING BRONCO", {0, 0}, {435, 945}, 304, 305, 0, 0, 1, 2, "CLIMB ONTO THE BUCKING BRONCO"},
	{"TRAP DOOR", {169, 854}, {250, 855}, 306, 307, 0, 0, 1, 4, "ENTER THROUGH THE TRAP DOOR"},
	{"KNIFE", {0, 0}, {435, 945}, 309, 310, 0, 0, 1, 3, nullptr},
	{"BUTTER", {204, 1070}, {280, 1025}, 311, 312, 0, 1, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kLittleDemon, 3, 316, "PUT LITTLE DEMON ONTO THE BUCKING BRONCO"},
	{kSteelCable, 3, 317, "TIE THE BUCKING BRONCO USING A STEEL CABLE"},
	{kPhotoToken, 3, 318, nullptr},
	{kRope, 3, 317, "TIE THE BUCKING BRONCO USING A ROPE"},
	{kToolBox, 3, 320, nullptr},
	{kButter, 3, 321, "SPREAD BUTTER ON BUCKING BRONCO"},
	{kLittleDemon, 4, 315, "USE LITTLE DEMON WITH THE TRAP DOOR"},
	{kToolBox, 4, 314, nullptr},
	{kButter, 4, 313, "SPREAD BUTTER ONTO THE TRAP DOOR"},
	{kLittleDemon, 5, 323, "GIVE LITTLE DEMON TO KNIFE"},
	{kCoordinates, 5, 328, "GIVE PAPER WITH COORDINATES TO KNIFE"}
};

const Response kResponses[] = {
	{301, 1}, {316, 16}, {317, 17}, {318, 18}, {323, 23}, {328, 28}
};

void inspectTrapDoor(RunawayEngine &vm) {
	if (vm.flag(kBroncoFixed)) {
		vm.say(7, 10);
		return;
	}
	const bool broken = vm.flag(kAskedBronco);
	const byte inspected = vm.flag(kTrapInspection);
	if (!broken && inspected) {
		vm.say(7, 9);
		return;
	}
	vm.say(7, !broken ? 0 : inspected == 2 ? 7 : 5);
	vm.approach(169, 854, 3);
	if (!broken)
		vm.say(7, 1);
	vm.animate(12, 0, 61);
	vm.effect(61);
	vm.say(7, inspected == 2 ? 6 : 2);
	vm.animate(12, 62, 125);
	vm.say(7, !broken ? 3 : inspected == 2 ? 8 : 4);
	vm.setFlag(kTrapInspection, broken ? 2 : 1);
}

void talkToJoshua(RunawayEngine &vm) {
	const bool tools = vm.flag(kGaveTools);
	const bool butter = vm.flag(kGaveButter);
	if (tools && butter) {
		if (vm.flag(kWaitingForPower)) {
			vm.say(8, 11);
			vm.reply(8, 12, 29);
			vm.say(8, 13);
		} else {
			vm.say(8, 9);
		}
		return;
	}
	vm.say(8);
	vm.reply(8, 1, 29);
	vm.say(8, 2);
	vm.animate(18, 0, 17);
	vm.reply(8, 3, 29);
	vm.say(8, tools || butter ? 10 : 4);
	if (!butter)
		vm.reply(8, 5, 29);
	if (!tools)
		vm.reply(8, 6, 29);
	vm.reply(8, 7 + vm.randomVariant(2), 29);
	vm.animate(18, 50, 70);
}

void useTools(RunawayEngine &vm) {
	if (!vm.flag(kAskedBronco))
		vm.sayGlobal(20, 3);
	else if (vm.flag(kTrapInspection) < 2)
		inspectTrapDoor(vm);
	else
		vm.say(20);
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 302: case 303:
		if (action == 302)
			vm.approach(0, 1175, 5);
		else
			vm.approach(1023, 1160, 3);
		vm.goTo(action == 302 ? 3154 : 3155);
		break;
	case 304:
		vm.say(4, vm.flag(kSawBronco) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawBronco);
		break;
	case 305:
		vm.say(5, vm.flag(kBroncoFixed) ? 3 : vm.flag(kAskedBronco) ? 1 + vm.randomVariant(2) : 0);
		break;
	case 306: vm.say(6, (vm.flag(kJoshuaHelping) ? 2 : 0) + vm.randomVariant(2)); break;
	case 307: inspectTrapDoor(vm); break;
	case 308: talkToJoshua(vm); break;
	case 309: vm.say(9, vm.randomVariant(vm.restoredContentEnabled() ? 3 : 2)); break;
	case 310: vm.say(10, vm.randomVariant(2)); break;
	case 311:
		vm.say(11);
		vm.setFlag(kSawButter);
		break;
	case 312:
		if (!vm.flag(kSawButter))
			vm.say(11);
		if (vm.flag(kJoshuaHelping)) {
			vm.say(12);
			vm.reply(12, 1, 29);
		}
		vm.say(12, 2);
		vm.reach(4, 2);
		vm.changeFlag(kDroppedButter, 0);
		vm.receive(kButter, 12, 3);
		break;
	case 313:
		if (!vm.flag(kJoshuaHelping)) {
			vm.sayGlobal(32, 1);
		} else if (vm.flag(kGaveButter)) {
			vm.say(13, 5);
		} else {
			vm.approach(169, 854, 3);
			vm.say(13);
			vm.animate(14, 0, 23);
			vm.animate(14, 24, 43, true);
			vm.reply(13, 1, 29);
			vm.animate(20, 29, 55);
			vm.setPosition(169, 854, 3);
			vm.reply(13, 2, 29);
			vm.say(13, 3);
			vm.reply(13, 4, 29);
			vm.queueTake(kButter);
			vm.changeFlag(kGaveButter);
			vm.changeFlag(kDroppedButter);
		}
		break;
	case 314:
		if (!vm.flag(kJoshuaHelping)) {
			useTools(vm);
			break;
		}
		vm.approach(169, 854, 3);
		vm.say(14);
		vm.animate(16, 0, 17);
		vm.animate(16, 18, 44, true);
		vm.reply(14, 1, 29);
		vm.animate(22, 28, 55);
		vm.setPosition(169, 854, 3);
		vm.effect(192);
		vm.reply(14, 2, 29);
		vm.queueTake(kToolBox);
		vm.changeFlag(kGaveTools);
		break;
	case 315: vm.say(15); break;
	case 320: useTools(vm); break;
	case 321:
		vm.say(21);
		vm.say(21, 1);
		break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene3100 = {
	kBronco, 1024, 1364, 36, {0, 365, 0, 764},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0, performAction
};

const Hotspot kJoshuaAtBronco = {"JOSHUA", {169, 854}, {250, 855}, 306, 308, 0, 1, 1, 3, "SPEAK WITH JOSHUA"};

void RunawayEngine::enterBronco(uint entry) {
	if (entry == 3104) {
		_position = Common::Point(169, 854);
		_facing = 3;
		setFlag(kJoshuaHelping);
		_audio.playMusic(20);
		animate(26, 0, 0, true);
		reply(0, 1, 29);
		say(0, 2);
		reply(0, 3, 29);
		animate(26, 12, 82);
		setPosition(169, 854, 3);
		animate(18, 0, 17);
		for (uint i = 4; i <= 8; i += 2) {
			say(0, i);
			reply(0, i + 1, 29);
		}
		animate(18, 50, 70);
		approach(169, 854, 4);
		say(0, 10);
		return;
	}
	if (entry == 3105) {
		_position = Common::Point(460, 823);
		_facing = 4;
		say(0, 33);
		return;
	}
	if (entry == 3103) {
		_position = Common::Point(70, 958);
		_facing = 1;
		setFlag(kKnifeRiding);
		_npcFrame = 66;
		movie(31);
		say(0, 17);
		reply(0, 18, 31);
		say(0, 19);
		reply(0, 20, 31);
		setPosition(70, 958, 4);
		say(0, 21);
		return;
	}
	if (flag(kJoshuaHelping) && flag(kGaveButter) && flag(kGaveTools)) {
		setFlag(kWaitingForPower);
		if (breakers() & kBroncoPower) {
			_position = Common::Point(0, 1175);
			_facing = 0;
			setFlag(kJoshuaHelping, 0);
			setFlag(kBroncoFixed);
			effect(56, true);
			startWalk(88, 973, 1);
			animate(30, 0, 0, true);
			reply(0, 22, 29);
			waitForWalk();
			say(0, 23);
			reply(0, 24, 29);
			say(0, 25);
			reply(0, 26, 29);
			animate(30, 10, 19);
			startWalk(88, 973, 7);
			animate(30, 20, 27);
			animate(30, 28, 37, true);
			say(0, 35);
			waitForWalk();
			reply(0, 36, 29);
			say(0, 37);
			reply(0, 38, 29);
			approach(88, 973, 4);
			say(0, 27);
			approach(88, 973, 1);
			say(0, 34);
			animate(32, 0, 19);
			animate(32, 20, 53, true);
			say(0, 28);
			say(0, 29);
			reply(0, flag(kLostAolani) ? 31 : 30, 24);
			animate(32, 64, 79);
			animate(32, 80, 105, true);
			say(0, 32);
			movie(30);
			goTo(3032);
			return;
		}
	}
	if (entry == 3102) {
		_position = Common::Point(1023, 1160);
		_facing = 7;
		approach(815, 1060, 7);
	} else {
		_position = Common::Point(0, 1175);
		_facing = 1;
		approach(195, 1120, 1);
	}
	if (!flag(kVisitedBronco)) {
		say(0);
		setFlag(kVisitedBronco);
	}
}

void RunawayEngine::advanceBronco() {
	if (flag(kJoshuaHelping)) {
		const uint bank = _animation ? _animation : _heldAnimation;
		const bool busy = bank == 14 || bank == 16 || bank == 18 || bank == 20 || bank == 22 || bank == 26;
		_audio.updateRepairs(flag(kGaveTools), busy || (_npcSpeaking && _speechIndex >= 0 && _speechColor == 29));
	}
	if (!flag(kKnifeRiding)) {
		if (_npcFrame >= 79 && _npcFrame < 92)
			++_npcFrame;
		return;
	}

	_npcFrame = _npcFrame % 78 + 1;
	static const byte creaks[] = {2, 8, 24, 33, 46, 70};
	for (uint i = 0; i < ARRAYSIZE(creaks); ++i) {
		if (_npcFrame == creaks[i])
			_audio.playEffect(30 + 2 * i + randomVariant(2));
	}
	if ((_npcFrame == 10 || _npcFrame == 40 || _npcFrame == 65) && !randomVariant(5))
		_audio.playEffect(42);
	if (_npcFrame == 9 || _npcFrame == 28 || _npcFrame == 40 || _npcFrame == 66)
		_audio.playEffect(52 + randomVariant(2));
	if ((_npcFrame == 2 || _npcFrame == 20 || _npcFrame == 73) && !randomVariant(5))
		_audio.playEffect(47);
	if ((_npcFrame == 14 || _npcFrame == 45 || _npcFrame == 70) && randomVariant(2)) {
		uint sample;
		do {
			sample = 43 + randomVariant(4);
		} while (sample == _npcHold);
		_npcHold = sample;
		_audio.playAt(sample, 461, 1285, 0, 204);
	}
	if (randomVariant(100) < 3)
		_audio.playAt(49 + randomVariant(3), 200 + randomVariant(500), 1285, 0, 204);
	if (!randomVariant(2000))
		_audio.playEffect(48);
}

void RunawayEngine::drawBronco() {
	// The sound of the final repair plays over black before Brian walks in.
	if (flag(kBroncoFixed) && _commandDelay) {
		_screen.clear(0);
		return;
	}
	const uint bank = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	const bool behindBull = _position.y < 895;
	drawGraphic(flag(kBroncoFixed) ? 8 : 7);
	if (!flag(kDroppedButter))
		drawGraphic(11);
	if (bank == 30)
		drawGraphic(30, frame == 0 && _npcSpeaking ? mouth : frame);
	if (!bank || bank == 18 || bank == 30 || bank == kReachAnimation) {
		drawBrian();
		if (behindBull)
			drawGraphic(flag(kBroncoFixed) ? 35 : 4);
	}
	drawGraphic(9, bank == 26 && frame > 25 && frame < 52 ? frame - 25 : 0);
	uint prop = 0;
	if (bank == 12)
		drawGraphic(bank, frame);
	else if (bank == 32)
		drawGraphic(32, frame == 53 && !_npcSpeaking ? 53 + mouth : frame);
	else if (bank == 26) {
		drawGraphic(26, !frame && !_npcSpeaking ? mouth : frame);
		drawGraphic(28, !frame && _npcSpeaking ? mouth : MIN<uint>(55, frame));
		drawGraphic(34);
	} else if (bank == 14 || bank == 16 || bank == 20 || bank == 22) {
		// Hold Joshua's speaking pose until his reply ends, then finish the handoff.
		const bool butter = bank == 14 || bank == 20;
		const uint brian = bank < 20 ? frame : butter ? 43 : 44;
		const uint joshua = bank >= 20 ? frame : brian < 18 ? brian : 18 + (_npcSpeaking ? mouth : 0);
		drawGraphic(butter ? 14 : 16, brian);
		drawGraphic(butter ? 20 : 22, joshua);
		if (brian >= (butter ? 26 : 30) && joshua < (butter ? 37 : 36))
			prop = butter ? 2 : 1;
		drawGraphic(34);
	} else if (bank == 18) {
		drawGraphic(18, !_animation && frame == 17 ? 18 + (_npcSpeaking ? mouth : 0) : frame);
	}
	drawGraphic(5, _npcFrame);
	if (prop)
		drawGraphic(24, prop);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
