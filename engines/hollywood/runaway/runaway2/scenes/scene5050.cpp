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
	{"CORRIDOR", {712, 216}, {682, 157}, 301, 302, 0, 1, 4, 4, "EXIT THE TREASURE HOLD"},
	{"INCALCULABLE RICHES", {}, {606, 564}, 303, 304, 0, 0, 1, 2, "TAKE #"},
	{"THAT THING THERE", {}, {290, 585}, 305, 306, 0, 0, 1, 2, "TAKE #"},
	{"STAIRS", {623, 384}, {615, 377}, 307, 308, 0, 0, 4, 4, "GO DOWN THE STAIRS"},
	{"STAIRS", {669, 384}, {693, 371}, 309, 310, 0, 0, 4, 4, "GO DOWN THE STAIRS"},
	{"PORTRAIT", {507, 207}, {504, 186}, 311, 312, 1, 0, 1, 2, "TAKE #"},
	{"PORTRAIT", {559, 206}, {558, 186}, 313, 314, 1, 0, 1, 2, "OPEN #"},
	{"PORTRAIT", {610, 204}, {611, 186}, 315, 316, 1, 0, 1, 2, "USE #"},
	{"PORTRAIT", {746, 200}, {744, 175}, 317, 318, 1, 0, 1, 2, "USE #"},
	{"PORTRAIT", {815, 198}, {817, 175}, 319, 320, 1, 0, 1, 2, "USE #"},
	{"PORTRAIT", {884, 196}, {893, 164}, 321, 322, 1, 0, 1, 2, "USE #"}
};

const ItemAction kItems[] = {
	{kDemonDog, 2, 325, nullptr},
	{kNail, 6, 323, nullptr},
	{kPaperweight, 6, 324, nullptr},
	{kLetterOpener, 6, 323, nullptr},
	{kBoard, 6, 324, nullptr},
	{kNail, 7, 323, nullptr},
	{kPaperweight, 7, 324, nullptr},
	{kLetterOpener, 7, 323, nullptr},
	{kBoard, 7, 324, nullptr},
	{kNail, 8, 323, nullptr},
	{kPaperweight, 8, 324, nullptr},
	{kLetterOpener, 8, 323, nullptr},
	{kBoard, 8, 324, nullptr},
	{kNail, 9, 323, nullptr},
	{kPaperweight, 9, 324, nullptr},
	{kLetterOpener, 9, 323, nullptr},
	{kBoard, 9, 324, nullptr},
	{kNail, 10, 323, nullptr},
	{kPaperweight, 10, 324, nullptr},
	{kLetterOpener, 10, 323, nullptr},
	{kBoard, 10, 324, nullptr},
	{kNail, 11, 323, nullptr},
	{kPaperweight, 11, 324, nullptr},
	{kLetterOpener, 11, 323, nullptr},
	{kBoard, 11, 324, nullptr}
};

void stairs(RunawayEngine &vm, bool left) {
	if (vm.flag(kGallery)) {
		vm.approach(left ? 466 : 884, left ? 190 : 173, 3);
		vm.animate(left ? 5 : 10, 0, left ? 17 : 16);
		vm.animate(left ? 6 : 11, 0, 69);
		vm.changeFlag(kGallery, 0);
		vm.setPosition(left ? 623 : 669, 384, left ? 3 : 5);
		if (!vm.flag(kLootedHold))
			vm.approach(518, 458, 5);
	} else {
		vm.approach(left ? 623 : 669, 384, left ? 7 : 1);
		vm.animate(left ? 8 : 14, 0, left ? 73 : 69);
		vm.animate(left ? 9 : 15, 0, 16);
		vm.changeFlag(kGallery);
		vm.setPosition(left ? 466 : 884, left ? 190 : 173, left ? 3 : 5);
		vm.approach(left ? 499 : 884, left ? 196 : 181, left ? 3 : 5);
	}
}

void loot(RunawayEngine &vm) {
	const bool idol = !vm.flag(kTookIdol);
	if (!idol && !vm.flag(kSignedCertificate)) {
		vm.say(4, 3 + vm.randomVariant(2));
		return;
	}
	vm.say(4, idol ? 0 : 5);
	if (vm.flag(kGallery))
		stairs(vm, vm.position().x < 669);
	vm.approach(518, 458, 3);
	// The search takes place behind the pile of treasure. The sound
	// cues and Brian's remarks play before the hold changes background.
	if (idol) {
		vm.effect(40);
		vm.delay(950);
		vm.effect(42);
		vm.delay(1030);
		vm.effect(44);
		vm.delay(490);
		vm.effect(45);
		vm.delay(500);
		vm.say(4, 1);
		vm.receive(kIdol, 4, 2);
		vm.setFlag(kTookIdol);
	} else {
		static const struct {
			byte line, sound;
			uint16 duration;
		} cues[] = {
			{6, 40, 450}, {0, 41, 850}, {0, 42, 400}, {0, 43, 870}, {0, 44, 930}, {0, 46, 0},
			{7, 47, 2300}, {0, 45, 450}, {0, 41, 450}, {0, 48, 400}, {0, 42, 400}, {0, 43, 420},
			{0, 40, 450}, {0, 40, 480}, {0, 52, 450},
			{8, 49, 2300}, {0, 41, 450}, {0, 40, 480}, {0, 42, 400}, {0, 50, 700},
			{9, 51, 400}, {0, 44, 420}, {0, 40, 450}, {0, 45, 480}, {0, 42, 450},
			{10, 58, 220}, {0, 42, 250}, {0, 40, 220}, {0, 44, 250}, {0, 53, 2400},
			{0, 44, 420}, {0, 40, 450}, {0, 56, 480},
			{11, 57, 3300}, {0, 42, 450}, {0, 55, 480}, {0, 42, 450}, {0, 54, 700}
		};
		for (const auto &cue : cues) {
			if (cue.line)
				vm.say(4, cue.line);
			vm.effect(cue.sound);
			if (cue.duration)
				vm.delay(cue.duration);
		}
		vm.say(4, 12);
		vm.changeFlag(kLootedHold);
		vm.changeFlag(kGallery);
		vm.background(12);
		vm.animate(25, 10, 24, true);
		vm.say(4, 13);
		vm.animate(25, 25, 30);
		vm.setPosition(663, 186, 4);
		vm.say(4, 14);
		vm.receive(kVoucher, 4, 15);
	}
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301: vm.say(1); break;
	case 302: vm.goTo(5033); break;
	case 303: vm.say(3, vm.randomVariant(4)); break;
	case 304: loot(vm); break;
	case 305:
		vm.say(5);
		if (!vm.flag(kSawFunnel))
			vm.say(5, 1);
		vm.setFlag(kSawFunnel);
		break;
	case 306:
		if (!vm.flag(kSawFunnel)) {
			vm.say(5);
			vm.say(5, 1);
		}
		vm.setFlag(kSawFunnel);
		vm.say(6);
		vm.approach(319, 570, 5);
		vm.reach(4, 0);
		vm.receive(kFunnel, 6, 1);
		break;
	case 307: case 309: vm.say(7, vm.randomVariant(3)); break;
	case 308: case 310: stairs(vm, action == 308); break;
	case 311: case 313: case 315: case 317: case 319: case 321: {
		const uint portrait = (action - 311) / 2;
		const byte seen = vm.flag(kPortraits);
		vm.background(18 + portrait);
		vm.say(action - 300, (seen & (1 << portrait)) ? 1 + vm.randomVariant(portrait == 1 || portrait == 2 ? 2 : 3) : 0);
		vm.background(vm.flag(kLootedHold) ? 12 : 0);
		vm.setFlag(kPortraits, seen | (1 << portrait));
		break;
	}
	case 312: case 314: case 316: case 318: case 320: case 322:
		vm.say(12, vm.randomVariant(3));
		break;
	case 323: case 324: vm.say(23, vm.randomVariant(3)); break;
	case 325: vm.say(25); break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene5050 = {
	kTreasure, 1024, 600, 26, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0, performAction
};

void RunawayEngine::setTreasureLevel() {
	for (uint i = 0; i < ARRAYSIZE(_treasureZones); ++i) {
		const byte zone = _treasureZones[i];
		if (flag(kGallery))
			_maps[i] = zone == 1 ? zone : 0;
		else if (!flag(kLootedHold))
			_maps[i] = zone == 9 ? zone : 0;
		else
			_maps[i] = zone == 4 || zone == 6 || zone == 7 || zone == 9 ? zone : 0;
	}
}

void RunawayEngine::enterTreasure() {
	_position = Common::Point(712, 216);
	_facing = 4;
	if (!flag(kVisitedHold)) {
		approach(663, 186, 4);
		say(0);
		setFlag(kVisitedHold);
	} else {
		approach(689, 202, 4);
	}
}

void RunawayEngine::drawTreasure() {
	if (_backgroundChunk >= 18)
		return;
	const uint anim = _animation ? _animation : _heldAnimation;
	if (flag(kLootedHold) && !has(kFunnel))
		drawGraphic(16);
	if (anim == 25) {
		const uint frame = _animation ? _animationFrame : _heldFrame;
		drawGraphic(25, frame);
		drawGraphic(24, frame > 24 ? frame : 10);
	} else if (anim || flag(kLootedHold) || _position.y < 397) {
		drawActor();
	}
	if (flag(kGallery)) {
		drawGraphic(4);
		drawGraphic(7);
	}
	if (!flag(kLootedHold)) drawGraphic(13);
	if (_position.y < 375) drawGraphic(17);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
