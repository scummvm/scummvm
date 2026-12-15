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
	{"COLISEUM", {}, {}, 301, 302, -1, -1, 1, 4, "GO TO THE #"},
	{"TARANTULA", {}, {}, 303, 304, -1, -1, 1, 3, "TALK TO #"},
	{"SOLDIER", {}, {}, 305, 306, -1, -1, 1, 3, "TALK TO #"},
	{"SOLDIER", {}, {}, 305, 306, -1, -1, 1, 3, "TALK TO #"},
	{"WALKIE-TALKIE", {}, {}, 307, 308, -1, -1, 1, 2, nullptr},
	{"TERRARIUM", {}, {}, 309, 310, -1, -1, 1, 2, nullptr},
	{"CRATE", {}, {}, 311, 312, -1, -1, 1, 2, nullptr},
	{"FAT-HEADED STATUE", {}, {}, 313, 314, -1, -1, 1, 2, nullptr},
	{"STATUE", {}, {}, 315, 316, -1, -1, 1, 2, nullptr},
	{"OPENING", {}, {}, 318, 320, -1, -1, 1, 2, nullptr},
	{"OPENING", {}, {}, 319, 320, -1, -1, 1, 2, nullptr},
	{"GALLERY", {}, {}, 322, 321, -1, -1, 4, 4, "GO BACK"},
	{"GALLERY", {}, {}, 322, 321, -1, -1, 4, 4, "GO BACK"},
};

const ItemAction kItems[] = {
	{kAdelina, 2, 326, nullptr},
	{kNoItem, 2, 325, nullptr},
	{kAdelina, 1, 329, nullptr},
	{kAdelina, 6, 329, nullptr},
	{kAdelina, 7, 329, nullptr},
	{kAdelina, 10, 329, nullptr},
	{kAdelina, 11, 329, nullptr},
};

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301: case 303: case 313: case 325:
		vm.say(action - 300, vm.randomVariant(3));
		break;
	case 302:
		vm.say(2, vm.flag(kTriedColiseum));
		vm.setFlag(kTriedColiseum);
		break;
	case 304:
		vm.say(4, vm.randomVariant(4));
		break;
	case 305:
		vm.say(5, vm.randomVariant(5));
		break;
	case 306:
		vm.say(6, vm.flag(kCalledSoldier) ? 1 + vm.randomVariant(3) : 0);
		vm.setFlag(kCalledSoldier);
		break;
	case 307: case 315: case 322:
		vm.say(action - 300);
		break;
	case 308:
		vm.say(8);
		vm.goTo(7085);
		break;
	case 309:
		vm.say(9, vm.randomVariant(2));
		break;
	case 310:
		vm.say(10, vm.flag(kSwappedSpider) ? 2 : vm.flag(kCaughtSpider));
		break;
	case 311:
		if (!vm.flag(kSawCrate)) {
			vm.say(11);
			vm.say(11, 2);
		} else {
			vm.say(11, vm.flag(kSwappedSpider) ? 3 : 1);
		}
		vm.setFlag(kSawCrate);
		break;
	case 312:
		if (!vm.flag(kSawCrate))
			vm.say(11);
		vm.say(12, vm.flag(kSwappedSpider) ? 2 : vm.flag(kTriedCrate));
		vm.setFlag(kSawCrate);
		vm.setFlag(kTriedCrate);
		break;
	case 314: case 316:
		vm.say(14, vm.randomVariant(4));
		break;
	case 318: case 319:
		vm.say(18, vm.flag(kSwappedSpider) ? 2 : action - 318);
		break;
	case 320:
		vm.say(20, vm.randomVariant(2));
		break;
	case 321:
		vm.goTo(7081);
		break;
	case 326:
		vm.say(26, vm.randomVariant(2));
		break;
	case 329:
		if (!vm.flag(kSawCrate)) {
			vm.sayGlobal(230);
		} else if (vm.flag(kDroveOffSoldiers) == 2) {
			vm.goTo(7083);
		} else {
			vm.sayGlobal(230, vm.flag(kNeedDistraction) ? 2 : 1);
			vm.setFlag(kNeedDistraction);
		}
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene7010 = {
	kColiseum, 1024, 872, 39, {0, 0, 0, 272},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0, performAction
};

void RunawayEngine::enterColiseum(uint entry) {
	setPosition(512, 650, 1);
	if (entry == 7011) {
		movie(53);
		static const byte lines[][2] = {
			{9, 36}, {10, 28}, {11, 36}, {31, 36}, {12, 28}, {13, 36}, {14, 28},
			{41, 36}, {42, 28}, {43, 36}, {44, 28}, {15, 44}, {16, 44}, {17, 36},
			{19, 36}, {20, 12}, {21, 36}, {22, 28}, {23, 36}, {24, 28}
		};
		for (const auto &line : lines) {
			if (line[0] == 15 || line[0] == 19)
				effect(143);
			reply(4, line[0], line[1]);
		}
		goTo(7082);
	} else if (entry == 7012) {
		for (uint i = 0; i <= 6; ++i)
			replyGlobal(232, i, i & 1 ? 28 : 36);
		sayGlobal(235);
		movie(54);
		goTo(7084);
	} else if (!flag(kVisitedColiseum)) {
		reply(0, 15, 28);
		static const byte colors[] = {34, 28, 43, 34, 17, 43, 28, 34};
		for (uint i = 0; i < ARRAYSIZE(colors); ++i) {
			if (i == 7)
				effect(90);
			reply(0, i, colors[i]);
		}
		effect(144);
		reply(0, 9, 28);
		effect(143);
		reply(0, 10, 28);
		reply(0, 11, 34);
		reply(0, 12, 17);
		reply(0, 13, 28);
		say(0, 14);
		setFlag(kVisitedColiseum);
	} else if (!flag(kSwappedSpider) && flag(kVisitedColiseum) == 1) {
		effect(92);
		reply(0, 20, 28);
		reply(0, 21, 44);
		reply(0, 22, 28);
		reply(0, 23, 44);
		reply(0, 24, 28);
		if (flag(kDroveOffSoldiers) == 2)
			reply(0, 25, 28);
		setFlag(kVisitedColiseum, 2);
	}
}

void RunawayEngine::drawColiseum() {
	const uint frame = _roomTime / 60;
	drawGraphic(5, frame);
	drawGraphic(7, frame);
	drawGraphic(17);
	for (uint bank = 9; bank <= 15; bank += 2)
		drawGraphic(bank, frame);
	if (frame % 634 > 405 && frame % 634 < 441)
		drawGraphic(18);
	drawGraphic(21, 1);
	for (uint bank = 23; bank <= 29; bank += 2)
		drawGraphic(bank, frame);
	if (_entry == 7012)
		drawGraphic(35, MIN<uint>(141, frame));
	else if (!flag(kSwappedSpider))
		drawGraphic(19, _entry == 7011 ? MIN<uint>(190, frame) : 191);
	if (flag(kSwappedSpider)) {
		drawGraphic(33);
		if (!flag(kTookRadio))
			drawGraphic(34);
	}
	drawGraphic(3, coliseumFrame());
}

} // End of namespace Runaway2
} // End of namespace Hollywood
