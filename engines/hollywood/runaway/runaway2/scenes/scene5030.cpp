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

#include "common/system.h"
#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"STAIRS", {492, 330}, {555, 369}, 301, 302, -1, 0, 4, 4, "GO UP THE STAIRS"},
	{"PASSAGEWAY CORNER", {620, 320}, {678, 244}, 303, 304, 0, -1, 4, 4, "GO TO #"},
	{"CABIN", {191, 445}, {0, 397}, 305, 306, 0, -1, 4, 4, "ENTER THE CABIN"},
	{"DOOR", {601, 413}, {911, 333}, 307, 308, 0, -1, 1, 4, "GO TO THE TREASURE HOLD"},
	{"SWORD", {601, 413}, {911, 333}, 309, 310, 0, 0, 1, 2, "TAKE #"},
	{"RUSSIAN MONGREL", {}, {310, 597}, 311, 312, 0, 0, 1, 3, "SPEAK WITH RUSSIAN MONGREL"},
	{"CASK", {866, 541}, {930, 423}, 313, 314, 0, 1, 1, 2, "SEARCH THROUGH #"},
	{"FLAG", {438, 327}, {424, 143}, 315, 316, 0, 0, 1, 2, "USE #"},
	{"DRESS", {284, 362}, {211, 212}, 317, 318, 0, 0, 1, 2, "TAKE THE DRESS"},
	{"ORNAMENTAL PIRATE", {682, 480}, {930, 423}, 319, 320, 0, 0, 1, 3, "SPEAK WITH ORNAMENTAL PIRATE"},
	{"PAPERWEIGHT", {484, 406}, {474, 366}, 321, 322, 0, 1, 1, 2, "TAKE #"}
};

const ItemAction kItems[] = {
	{kBoard, 4, 326, nullptr},
	{kLetterOpener, 5, 330, nullptr},
	{kBoard, 5, 324, nullptr},
	{kPaperweight, 6, 328, nullptr},
	{kLetterOpener, 6, 328, nullptr},
	{kBoard, 6, 328, nullptr},
	{0, 6, 329, nullptr},
	{kDemonDog, 7, 323, nullptr},
	{kSoap, 7, 325, nullptr},
	{0, 7, 327, nullptr},
	{kNail, 8, 331, nullptr},
	{kLetterOpener, 8, 331, nullptr},
	{kNail, 9, 331, nullptr},
	{kLetterOpener, 9, 331, nullptr},
	{kPaperweight, 10, 332, nullptr},
	{kLetterOpener, 10, 332, nullptr},
	{kBoard, 10, 332, nullptr},
	{0, 10, 329, nullptr}
};

const Topic kTopics[] = {
	{0, 0, 255, 0, 0, false, true},
	{0, 1, 255, 1, 0, false, true},
	{0, 2, 255, 2, 0, false, true},
	{0, 3, 255, 3, 0, false, true},
	{0, 4, 255, 4, 0, false, true},
	{0, 5, 255, 5, 0, false, true},
	{0, 6, 255, 6, 0, false, true},
	{0, 7, 255, 7, 0, false, true},
	{0, 8, 255, 8, 0, false, true},
	{0, 9, 255, 9, 255, true, false}
};

void openHold(RunawayEngine &vm) {
	if (!vm.flag(kVisitedHold) && !vm.flag(kWedgedTrap)) {
		vm.approach(601, 413, 1);
		if (!vm.flag(kTrap)) {
			vm.say(8);
			vm.say(7);
		}
		uint first = 0;
		const uint strikes[] = {6, 13, 18, 22};
		for (uint frame : strikes) {
			vm.animate(19, first, frame);
			vm.effect(71 + vm.randomVariant(4));
			first = frame + 1;
		}
		vm.animate(19, first, 28);
		vm.changeFlag(kTrap);
		vm.say(8, vm.flag(kTrap) ? 2 + vm.randomVariant(2) : 1);
		return;
	}
	const bool firstVisit = !vm.flag(kVisitedHold);
	vm.approach(669, 402, 1);
	if (firstVisit)
		vm.say(8, 4);
	vm.animate(34, 0, 8);
	vm.effect(77);
	vm.animate(34, 9, 34);
	if (firstVisit)
		vm.say(8, 5);
	vm.animate(34, 35, 51);
	vm.effect(78);
	vm.animate(34, 52, 53);
	if (firstVisit) {
		vm.say(8, 6);
		vm.receive(kDemonDog, 8, 7);
	}
	vm.goTo(5050);
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301:
		if (!vm.flag(kSawStairs))
			vm.approach(492, 330, 1);
		vm.say(1, vm.flag(kSawStairs));
		vm.setFlag(kSawStairs);
		break;
	case 302:
		vm.say(2, vm.flag(kTriedStairs) ? vm.randomVariant(3) : 0);
		vm.setFlag(kTriedStairs);
		break;
	case 303:
		vm.say(3, vm.flag(kMetHound) ? 1 + vm.randomVariant(2) : 0);
		break;
	case 304:
		if (!vm.flag(kMetHound)) vm.say(4);
		vm.approach(620, 320, 1);
		if (!vm.flag(kMetHound)) vm.say(4, 1);
		vm.goTo(5040);
		break;
	case 305: case 309: case 310: case 317:
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 306:
		vm.approach(191, 445, 7);
		vm.goTo(5012);
		break;
	case 307: vm.say(7, vm.flag(kTrap)); break;
	case 308: openHold(vm); break;
	case 311: case 312: case 315: case 318: case 319:
		vm.say(action - 300, vm.randomVariant(3));
		break;
	case 313:
		if (!vm.flag(kSawCask)) vm.approach(866, 541, 1);
		vm.say(13, vm.flag(kCleanDog) ? 4 : vm.flag(kSawCask) ? 1 + vm.randomVariant(3) : 0);
		vm.setFlag(kSawCask);
		break;
	case 314:
		if (!vm.flag(kSawCask)) vm.say(13);
		vm.setFlag(kSawCask);
		vm.say(14, vm.flag(kCleanDog) ? 2 : vm.flag(kSoapyWater));
		break;
	case 316: vm.say(16, vm.flag(kMetHound)); break;
	case 320:
		vm.approach(682, 480, 3);
		vm.say(20, vm.randomVariant(4));
		break;
	case 321: vm.say(21); break;
	case 322:
		vm.reach(4, 0);
		vm.changeFlag(kWeightInPassage, 0);
		vm.receive(kPaperweight, 22, 1);
		break;
	case 323:
		if (!vm.flag(kSawCask)) {
			vm.approach(866, 541, 1);
			vm.say(13);
			vm.setFlag(kSawCask);
		}
		if (vm.flag(kCleanDog)) {
			vm.say(23, 4);
		} else if (!vm.flag(kSoapyWater)) {
			vm.say(23, vm.flag(kNeedSoap) ? 5 : 0);
			vm.setFlag(kNeedSoap);
		} else {
			vm.say(23, 1);
			vm.approach(866, 541, 1);
			vm.animate(12, 0, 12);
			vm.effect(70);
			vm.animate(12, 13, 112);
			vm.changeFlag(kCleanDog);
			vm.showItem(kDemonDog, 3);
			vm.say(23, 2);
			vm.say(23, 3);
			vm.hideItem();
		}
		break;
	case 324: {
		vm.say(24, vm.flag(kTriedBoard) ? 2 : 0);
		vm.approach(601, 413, 1);
		static const struct {
			byte frame, sample;
		} cues[] = {
			{18, 0}, {20, 75}, {22, 0}, {29, 0}, {32, 0}, {38, 0}, {41, 0}, {44, 0},
			{49, 0}, {51, 64}, {78, 0}, {79, 76}, {80, 64}, {96, 0}, {98, 126}
		};
		uint first = 0;
		for (const auto &cue : cues) {
			vm.animate(27, first, cue.frame - 1);
			vm.effect(cue.sample ? cue.sample : 71 + vm.randomVariant(4));
			first = cue.frame;
		}
		vm.animate(27, first, 98);
		vm.setFlag(kWedgedTrap);
		vm.changeFlag(kTrap, 2);
		vm.say(24, 1);
		openHold(vm);
		break;
	}
	case 325:
		vm.setFlag(kSawCask);
		vm.say(25);
		vm.approach(866, 541, 1);
		vm.animate(39, 0, 26);
		vm.say(25, 1);
		vm.say(25, 2);
		vm.queueTake(kSoap);
		vm.changeFlag(kSoapyWater);
		break;
	case 326:
		if (!vm.flag(kTrap))
			vm.sayGlobal(32, vm.randomVariant(2));
		else {
			vm.say(26, vm.flag(kTriedBoard));
			vm.setFlag(kTriedBoard);
		}
		break;
	case 327: vm.sayGlobal(1, vm.randomVariant(3)); break;
	case 328: vm.say(27); break;
	case 329: vm.say(28, vm.randomVariant(2)); break;
	case 330: vm.say(29); break;
	case 331: vm.say(vm.flag(kMetHound) ? 16 : 30, vm.flag(kMetHound)); break;
	case 332: vm.say(31); break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene5030 = {
	kPassage, 1024, 600, 41, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	kTopics, ARRAYSIZE(kTopics), performAction
};

void RunawayEngine::enterPassage(uint entry) {
	_facing = 3;
	_position = Common::Point(191, 444);
	switch (entry) {
	case 5031:
		reply(0, 20);
		animate(5, 8, 0, true);
		say(0, 21);
		effect(62);
		delay(1200);
		reply(0, 22, 29);
		animate(5, 0, 8);
		reply(0, 23);
		animate(5, 8, 0, true);
		reply(0, 24, 29);
		effect(63);
		delay(1400);
		animate(5, 27, 66);
		reply(0, 25);
		animate(5, 77, 80, true);
		say(0, 26);
		reply(0, 27, 29);
		animate(5, 0, 8);
		reply(0, 28);
		effect(64);
		animate(5, 27, 66);
		reply(0, 29);
		animate(5, 77, 80, true);
		say(0, 30);
		reply(0, 31, 29);
		say(0, 32);
		animate(5, 27, 66);
		reply(0, 33);
		animate(5, 77, 80, true);
		say(0, 34);
		receive(kNail, 0, 35);
		goTo(5013);
		break;
	case 5032:
		if (!flag(kGuardGone)) {
			animate(9, 0, 10);
			if (!flag(kMetGuard)) {
				for (uint i = 0; i <= 8; ++i) {
					if (i == 1 || i == 3 || i == 5 || i == 8) say(0, i);
					else reply(0, i);
				}
				setFlag(kMetGuard);
				setFlag(kGuardReply);
				animate(9, 40, 55);
				goTo(5012);
			} else {
				reply(0, 9);
				converse();
			}
		} else {
			approach(208, 456, 3);
		}
		break;
	case 5033:
		_position = Common::Point(669, 402);
		_facing = 5;
		// The door keeps swinging while Brian holds frame 25.
		animate(30, 0, 14);
		effect(77);
		animate(30, 15, 60);
		effect(78);
		animate(30, 61, 67);
		break;
	case 5034:
		movie(61);
		effect(65 + randomVariant(2));
		reply(0, 40);
		effect(65 + randomVariant(2));
		reply(0, 42);
		for (uint i = 43; i <= 55; ++i) {
			if (i == 43 || i == 46 || i == 48 || i == 50 || i == 52) {
				effect(i == 50 ? 69 : i == 43 ? 65 + randomVariant(2) : 67);
				animate(5, 8, 0, true);
				if (i == 43 || i == 52)
					reply(0, i, 29);
				else
					say(0, i);
				animate(5, 0, 8);
			} else {
				if (i == 45 || i >= 54)
					effect(65 + randomVariant(2));
				reply(0, i);
			}
		}
		effect(68);
		goTo(5014);
		break;
	case 5035:
		_position = Common::Point(620, 320);
		_facing = 5;
		approach(398, 360, 5);
		break;
	default:
		_position = Common::Point(168, 487);
		_facing = 4;
		break;
	}
}

void RunawayEngine::advanceSword() {
	if (flag(kTrap) != 1 || _animation == 27)
		return;
	// The third table in the passage mask marks the tiles that trigger the trap.
	if (!_npcHold) {
		if (_position.x < 0 || _position.x >= (int)_room->width || _position.y < 0 || _position.y >= (int)_room->height ||
				_maps[512 + _mask[_position.y * _room->width + _position.x]] != 1)
			return;
		_npcHold = 2 + randomVariant(10);
	}
	static const byte first[] = {0, 22, 43, 66};
	static const byte last[] = {21, 42, 65, 85};
	if (!_npcFrame) {
		_npcFrame = first[randomVariant(4)];
		_npcDirection = 1;
	}
	switch (_npcFrame) {
	case 2: case 6: case 13:
	case 24: case 27: case 30: case 34: case 37:
	case 46: case 50: case 53: case 57:
	case 68: case 72: case 75: case 81: case 84:
		_audio.playEffect(71 + randomVariant(4));
		break;
	}
	for (uint i = 0; i < ARRAYSIZE(first); ++i) {
		if (_npcFrame == last[i]) {
			_npcDirection = -1;
			_npcFrame = first[i] + 2;
		} else if (_npcDirection < 0 && _npcFrame == first[i] + 1) {
			--_npcHold;
			_npcFrame = 0;
			return;
		}
	}
	_npcFrame += _npcDirection;
}

void RunawayEngine::drawPassage() {
	const uint anim = _animation ? _animation : _heldAnimation;
	if (_entry == 5031 || _entry == 5034 || (_entry == 5032 && !flag(kGuardGone))) {
		const uint frame = _animation ? _animationFrame : _heldFrame;
		const byte mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
		drawGraphic(11);
		if (_entry == 5032) {
			drawGraphic(7, _animation == 9 && frame < 5 ? frame : 30 + (_npcSpeaking ? mouth : 0));
			drawGraphic(9, _animation == 9 ? frame : 10 + (_npcSpeaking ? 0 : mouth));
		} else {
			const uint pose = anim == 5 ? frame : 8;
			drawGraphic(5, pose + (_speechColor == 34 && (pose == 8 || pose == 66) ? mouth : 0));
		}
		drawGraphic(30, 0);
		drawGraphic(32, 1);
		drawGraphic(4);
		drawGraphic(38);
		return;
	}
	const uint frame = _animation ? _animationFrame : _heldFrame;
	if (flag(kWeightInPassage))
		drawGraphic(23, 1);
	if (anim == 34 || anim == 30) {
		drawGraphic(25, _roomTime / 100);
		if (anim == 34) {
			drawGraphic(30, frame + 1);
			drawGraphic(34, frame);
		} else {
			drawGraphic(30, frame ? MAX<uint>(57, frame + 48) : 0);
			drawGraphic(36, frame <= 25 ? MAX(0, (int)frame - 1) : frame <= 34 ? 25 : frame - 9);
		}
		drawGraphic(29);
	} else {
		drawGraphic(30);
		drawGraphic(32, 1);
		if (anim == 19)
			drawGraphic(21, frame);
		else if (flag(kTrap) == 1 && _npcFrame && anim != 27)
			drawGraphic(17, _npcFrame);
		drawActor();
		if (flag(kGuardGone))
			drawGraphic(25, _roomTime / 100);
		drawGraphic(4);
		if (_position.y < 395)
			drawGraphic(14);
	}
	drawGraphic(38);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
