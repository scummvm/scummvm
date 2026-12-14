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
	{"SHELTER", {}, {}, 301, 302, -1, -1, 4, 4, nullptr},
	{"JOSHUA", {}, {}, 303, 304, 0, 0, 1, 3, nullptr},
	{"LAKE", {}, {}, 305, 306, 0, 0, 1, 2, nullptr},
};

const ItemAction kItems[] = {
	{kStick, 2, 310, nullptr},
	{kAntlers, 2, 311, nullptr},
	{kPlasticTube, 3, 315, nullptr},
	{kNoItem, 2, 312, nullptr},
};

const Response kResponses[] = {
	{301, 1}, {303, 2}, {305, 4}, {306, 5}, {312, 8}, {315, 9},
};

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 302:
		vm.animate(6, 210, 292);
		vm.goTo(2072);
		break;
	case 304:
		if (!vm.flag(kTalkedAtLake)) {
			vm.say(3);
			vm.reply(3, 1);
			vm.say(3, 2);
			vm.setFlag(kTalkedAtLake);
		} else {
			const uint variant = 3 + vm.randomVariant(3) * 2;
			vm.say(3, variant);
			vm.reply(3, variant + 1);
		}
		break;
	case 310:
		vm.say(6, vm.flag(kTriedLakeStick));
		vm.setFlag(kTriedLakeStick);
		break;
	case 311:
		vm.say(7);
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene2090 = {
	kLake, 1044, 620, 14, {10, 10, 10, 10},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0, performAction
};

const Room kScene2200 = {
	kGhostTown, 1024, 600, 8, {0, 0, 0, 0},
	nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0, performAction
};

void RunawayEngine::enterLake(uint entry) {
	_position = Common::Point(605, 590);
	_facing = 1;
	switch (entry) {
	case 2090:
		animate(6, 6, 78);
		if (!flag(kSeenLake))
			say(0);
		setFlag(kSeenLake);
		break;
	case 2091:
		animate(10, 0, 56);
		animate(10, 57, 135, true);
		say(10);
		animate(10, 136, 146, true);
		say(10, 1);
		movie(25);
		goTo(2075);
		break;
	case 2092:
		movie(25);
		goTo(2014);
		break;
	case 2200:
		movie(64);
		reply(0, 5, 30);
		reply(0, 6, 48);
		reply(0, 7, 48);
		reply(0, 8, 30);
		reply(0, 9, 48);
		reply(0, 10, 48);
		goTo(4000);
		break;
	}
}

void RunawayEngine::drawLake() {
	const uint tick = _roomTime / 80;
	if (_room->id == kGhostTown) {
		drawGraphic(4, tick);
		drawGraphic(6, tick);
		return;
	}
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	drawGraphic(4, tick);
	if (_entry == 2091) {
		drawGraphic(12, tick);
		drawGraphic(10, frame);
	} else {
		drawGraphic(8, tick);
		drawGraphic(6, anim == 6 ? frame : _speechIndex >= 0 && !_npcSpeaking ?
			200 + _audio.mouth(_system->getMillis() - _speechStart) : 78);
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
