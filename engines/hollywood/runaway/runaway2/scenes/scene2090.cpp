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
	{"SHELTER", {}, {}, 301, 302, -1, -1, 4, 4, "RETURN TO #"},
	{"JOSHUA", {}, {}, 303, 304, 0, 0, 1, 3, "TALK WITH JOSHUA"},
	{"LAKE", {}, {}, 305, 306, 0, 0, 1, 2, "GO INTO THE LAKE"},
};

const ItemAction kItems[] = {
	{kStick, 2, 310, "THROW # AT JOSHUA"},
	{kAntlers, 2, 311, "THROW # AT JOSHUA"},
	{kPlasticTube, 3, 315, "EMPTY LAKE WITH PLASTIC TUBE"},
	{kNoItem, 2, 312, "THROW # AT JOSHUA"},
};

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301:
		vm.say(1);
		break;
	case 302:
		vm.animate(6, 210, 292);
		vm.goTo(2072);
		break;
	case 303:
		vm.say(2, vm.randomVariant(3));
		break;
	case 304: {
		const uint variant = vm.flag(kTalkedAtLake) ? 3 + vm.randomVariant(3) * 2 : 0;
		vm.animate(6, 164, 178);
		vm.say(3, variant);
		vm.animate(6, 200, 209);
		vm.reply(3, variant + 1);
		if (!vm.flag(kTalkedAtLake)) {
			vm.say(3, 2);
			vm.setFlag(kTalkedAtLake);
		}
		break;
	}
	case 305: case 306:
		vm.say(action - 301, vm.randomVariant(2));
		break;
	case 310:
		vm.say(6, vm.flag(kTriedLakeStick));
		vm.setFlag(kTriedLakeStick);
		break;
	case 311:
		vm.say(7, vm.flag(kTriedLakeAntlers) ? vm.randomVariant(2) : 0);
		vm.setFlag(kTriedLakeAntlers);
		break;
	case 312:
		vm.say(8, vm.randomVariant(3));
		break;
	case 315:
		vm.say(9);
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene2090 = {
	kLake, 1044, 620, 14, {10, 10, 10, 10},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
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
		_npcFrame = 399;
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
		animate(4, 0, 7);
		reply(0, 5, 30);
		animate(6, 0, 11);
		reply(0, 6, 48);
		animate(6, 22, 27, true);
		reply(0, 7, 35);
		animate(4, 22, 18);
		animate(4, 7, 7);
		reply(0, 8, 30);
		reply(0, 9, 48);
		delay(300);
		animate(4, 18, 22, true);
		reply(0, 10, 35);
		goTo(4000);
		break;
	}
}

void RunawayEngine::drawGhostTown() {
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	if (anim == 6 && frame >= 22) {
		drawGraphic(4, MIN<uint>(22, frame - 4));
		drawGraphic(6, frame);
	} else {
		drawGraphic(4, (anim == 4 ? frame : 7) + (_speechColor == 30 ? mouth : 0));
		drawGraphic(6, (anim == 6 ? frame : 0) + (_speechColor == 48 ? mouth : 0));
	}
}

void RunawayEngine::advanceLakeIdle() {
	if (_entry == 2090 && !_animation && _speechIndex < 0 && _commands.empty()) {
		if (_overlayFrame == 122 || _overlayFrame == 163) {
			_overlayFrame = 0;
		} else if (_overlayFrame) {
			++_overlayFrame;
		} else {
			const uint choice = randomVariant(300);
			if (choice < 2)
				_overlayFrame = choice == 0 ? 79 : 123;
		}
	} else {
		_overlayFrame = 0;
	}
}

void RunawayEngine::advanceLake() {
	// Joshua finishes his current motion before turning to answer Brian.
	const bool called = _npcTalking || (_heldAnimation == 6 && _heldFrame == 178) ||
			(_animation == 6 && _animationFrame >= 200 && _animationFrame <= 209);
	switch (_npcFrame) {
	case 34:
		_npcFrame = called ? 75 : 35;
		break;
	case 75:
		_npcFrame = !called && randomVariant(2) ? 34 : 76;
		break;
	case 101: case 164: case 222: case 399: case 456: {
		static const uint starts[] = {0, 102, 165, 223};
		_npcFrame = called ? 400 : starts[randomVariant(ARRAYSIZE(starts))];
		break;
	}
	case 249:
		_npcFrame = called ? 329 : 250;
		break;
	case 329:
		_npcFrame = !called && randomVariant(2) ? 249 : 330;
		break;
	case 421:
		if (!called)
			_npcFrame = 433;
		break;
	default:
		++_npcFrame;
		break;
	}
	switch (_npcFrame) {
	case 238: case 246: case 254: case 262: case 270: case 278: case 286: case 294: case 302:
	case 312: case 318: case 327: case 334: case 342: case 350: case 359: case 366: case 374: case 380: case 389:
		_audio.playEffect(162 + randomVariant(2));
		break;
	default:
		break;
	}
}

void RunawayEngine::drawLake() {
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	drawGraphic(4, _roomTime / 80);
	drawGraphic(8, _npcFrame == 421 && _npcSpeaking && _speechIndex >= 0 ? 422 + mouth : _npcFrame);
	if (_entry == 2091)
		drawGraphic(10, frame);
	else if (anim == 6 && (_animation || frame == 178))
		drawGraphic(6, frame == 178 ? 178 + mouth : frame);
	else
		drawGraphic(6, _overlayFrame ? _overlayFrame : 78);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
