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
	{"DOOR", {497, 805}, {508, 602}, 301, 302, 0, 1, 4, 4, "ENTER THE CABIN"},
	{"WINDOW", {676, 791}, {706, 682}, 303, 304, 0, 0, 1, 2, "OPEN THE WINDOW"},
	{"WINDOW", {}, {284, 698}, 305, 306, 0, 0, 1, 2, "OPEN THE WINDOW"},
	{"PIRATES", {}, {512, 0}, 307, 308, 0, 0, 1, 3, "SPEAK WITH THE PIRATES"},
	{"BOTTLE", {}, {722, 0}, 309, 310, 0, 0, 1, 2, "TAKE THE HANGING BOTTLE"},
	{"SEA", {479, 787}, {479, 883}, 311, 312, -1, 0, 1, 4, "GO DOWN TO THE DINGHY"},
	{"SUNFLOWER SEED REMAINS", {263, 802}, {263, 550}, 313, 314, 0, 1, 1, 2, "SEARCH THROUGH SUNFLOWER SEED REMAINS"},
	{"RIGHT-HAND WINDOW SILL", {676, 791}, {676, 791}, 315, 316, 0, 0, 1, 2, "REMOVE NAIL FROM WINDOW SILL"},
	{"PORT", {122, 813}, {0, 900}, 317, 318, -1, -1, 1, 4, "THROW SELF INTO THE SEA AT PORT"},
	{"STARBOARD", {906, 756}, {1024, 900}, 319, 320, -1, -1, 1, 4, "THROW SELF INTO THE SEA AT STARBOARD"}
};

const ItemAction kItems[] = {
	{kGrog, 2, 330, nullptr},
	{kNail, 2, 331, nullptr},
	{kPaperweight, 2, 330, nullptr},
	{kLetterOpener, 2, 330, nullptr},
	{kBoard, 2, 325, nullptr},
	{kSoap, 2, 330, nullptr},
	{kGrog, 3, 330, nullptr},
	{kNail, 3, 331, nullptr},
	{kPaperweight, 3, 330, nullptr},
	{kLetterOpener, 3, 330, nullptr},
	{kSoap, 3, 330, nullptr},
	{kDemonDog, 4, 328, nullptr},
	{0, 4, 327, nullptr},
	{kGrog, 5, 321, nullptr},
	{0, 6, 326, nullptr},
	{kDemonDog, 7, 329, nullptr},
	{kNail, 8, 323, nullptr},
	{kPaperweight, 8, 322, nullptr},
	{kLetterOpener, 8, 324, nullptr},
	{0, 9, 326, nullptr},
	{0, 10, 326, nullptr}
};

void pourGrog(RunawayEngine &vm) {
	if (vm.flag(kFedParrot) != 3 || !vm.flag(kFullGrog)) {
		vm.say(21, vm.flag(kFullGrog) ? 10 : 0);
		return;
	}
	if (vm.flag(kSill) == 1 || !vm.has(kFunnel)) {
		vm.say(21, vm.flag(kSill) == 1 ? 5 : 8);
		if (!vm.has(kFunnel)) {
			vm.say(21, 6);
			vm.say(21, 7);
		}
		return;
	}
	vm.say(21, 20);
	vm.approach(676, 791, 1);
	vm.animate(8, 81, 109);
	vm.animate(40, 0, 89);
	vm.effect(93);
	vm.animate(40, 90, 142);
	vm.effect(93);
	vm.animate(40, 143, 149);
	vm.animate(40, 150, 162, true);
	vm.reply(21, 21, 34);
	vm.effect(95);
	vm.animate(40, 163, 240);
	vm.animate(40, 241, 311, true);
	vm.reply(21, 22, 17);
	vm.animate(8, 109, 136);
	vm.approach(623, 776, 4);
	vm.say(21, 24);
	vm.reply(21, 25, 17);
	vm.say(21, 26);
	for (uint i = 27; i <= 34; ++i)
		vm.reply(21, i, i % 2 ? 34 : 17);
	vm.changeFlag(kPiratesGone);
	vm.changeFlag(kFullGrog, 0);
	vm.changeFlag(kSeedPile, 2);
}

bool performAction(RunawayEngine &vm, uint action) {
	const byte sill = vm.flag(kSill);
	switch (action) {
	case 301: case 308: case 312: case 322: case 330:
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 302:
		vm.goTo(5011);
		break;
	case 303: case 305:
		if (action == 305)
			vm.say(5);
		else if (!vm.flag(kSawWindow))
			vm.say(3);
		vm.say(3, sill == 1 ? 2 : 1);
		if (sill == 2 || action == 305)
			vm.say(3, 3);
		if (action == 303)
			vm.setFlag(kSawWindow);
		break;
	case 304: case 306:
		vm.say(4, vm.randomVariant(2));
		break;
	case 307:
		vm.say(7, vm.flag(kSawPirates) ? 1 + vm.randomVariant(2) : 0);
		vm.setFlag(kSawPirates);
		break;
	case 309:
		vm.say(9, vm.flag(kPiratesGone) ? 2 : vm.randomVariant(2));
		break;
	case 310:
		vm.say(10, (sill == 2 ? 2 : 0) + vm.randomVariant(2));
		break;
	case 311:
		vm.approach(479, 787, 5);
		vm.animate(38, 0, 31);
		vm.say(11, vm.flag(kSawDinghy) ? 1 + vm.randomVariant(2) : 0);
		vm.setFlag(kSawDinghy);
		break;
	case 313:
		vm.say(13, vm.flag(kSeedPile) == 3 ? 2 : vm.flag(kSeedPile) == 1);
		break;
	case 314:
		if (vm.flag(kSeedPile) == 0 || vm.flag(kSeedPile) == 2) {
			const bool five = vm.flag(kPiratesGone);
			vm.say(14, five ? 4 : 0);
			vm.animate(28, 0, 48);
			vm.changeFlag(kFiveSeeds, five);
			vm.changeFlag(kSeedPile, five ? 3 : 1);
			vm.receive(kSeeds, 14, five ? 5 : 1);
		} else {
			vm.say(14, 2 + vm.randomVariant(2));
		}
		break;
	case 315:
		vm.say(15, sill == 2);
		break;
	case 316:
		vm.say(16, vm.flag(kTriedSill));
		vm.setFlag(kTriedSill);
		break;
	case 317: case 319: {
		const bool port = action == 317;
		vm.approach(port ? 122 : 906, port ? 813 : 756, port ? 7 : 3);
		if (!vm.flag(kSawSea)) {
			vm.animate(port ? 20 : 24, 0, 53);
			if (port) {
				vm.say(17);
				vm.say(17, 1);
				vm.say(17, 2);
				vm.say(17, 3);
			} else {
				vm.say(19);
			}
			vm.setFlag(kSawSea);
		}
		vm.animate(port ? 22 : 26, 0, 31);
		break;
	}
	case 318: case 320:
		vm.say(18, vm.flag(kTriedJump) ? vm.randomVariant(3) : 3);
		vm.setFlag(kTriedJump);
		break;
	case 321:
		pourGrog(vm);
		break;
	case 323: case 325:
		if (!vm.has(kPaperweight)) {
			vm.say(action == 323 ? 23 : 25, action == 323);
		} else if (sill == 2 || (action == 325 && sill != 1)) {
			vm.say(23);
		} else {
			vm.approach(676, 791, 1);
			vm.say(action == 323 ? 23 : 24, 2);
			vm.effect(141 + vm.randomVariant(3));
			vm.animate(action == 323 ? 34 : 30, 0, action == 323 ? 100 : 95);
			if (action == 325) {
				vm.queueTake(kBoard);
				vm.say(25, 1);
			}
			vm.queueTake(kNail);
			vm.changeFlag(kTwoNails, 0);
			vm.changeFlag(kSill, 2);
			vm.approach(623, 776, 5);
		}
		break;
	case 324:
		vm.say(24, sill ? 2 : 0);
		vm.approach(676, 791, 1);
		vm.effect(147);
		vm.animate(sill ? 32 : 36, 0, sill ? 93 : 74);
		vm.changeFlag(kSill, 1);
		vm.changeFlag(kTwoNails);
		vm.give(kNail);
		vm.receive(kBoard, 24, sill ? 3 : 1);
		vm.approach(623, 776, 5);
		break;
	case 326: vm.sayGlobal(17, vm.randomVariant(2)); break;
	case 327: case 328: vm.say(27, vm.randomVariant(2)); break;
	case 329: vm.say(29); break;
	case 331: vm.say(31); break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene5020 = {
	kBalcony, 1024, 900, 42, {0, 0, 0, 260},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0, performAction
};

void RunawayEngine::enterBalcony(uint entry) {
	_position = Common::Point(497, 805);
	_facing = 4;
	approach(479, 787, 5);
	if (entry == 5021) {
		animate(38, 0, 31);
		say(0, 51);
		say(0, 52);
		approach(497, 805, 1);
		goTo(5015);
	} else if (!flag(kVisitedBalcony)) {
		for (uint i = 0; i <= 14; ++i) {
			if (i == 6)
				reach(2, 0);
			reply(0, i, i == 1 || i == 4 || i == 5 || i == 6 ? 17 : 34);
		}
		setFlag(kVisitedBalcony);
	}
}

void RunawayEngine::drawBalcony() {
	const uint tick = _roomTime / 80;
	const uint anim = _animation ? _animation : _heldAnimation;
	if (anim == 40) {
		drawGraphic(6, 2);
		drawGraphic(8, 24);
		drawActor();
		return;
	}
	for (uint i = 10; i <= 18; i += 2)
		drawGraphic(i, tick + i * 7);
	drawGraphic(6, flag(kSill));
	if (flag(kPiratesGone))
		drawGraphic(5);
	else
		drawGraphic(8, anim == 8 ? _animationFrame : 0);
	if (anim == 8)
		drawBrian();
	else
		drawActor();
	drawGraphic(4);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
