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

#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

const Room kScene2070 = {kGabbo, 1280, 720, 9, "RESOURCE.B07", 2, 0, 0};

void RunawayEngine::advanceGabbo() {
	if (_npcFrame < 33)
		++_npcFrame;
	if (!_gabboDelay || --_gabboDelay)
		return;

	// Bias the cut towards the speaker, alternating with the wide shot.
	byte angle;
	do {
		const uint roll = _random.getRandomNumber(99);
		if (_speaking)
			angle = roll < 60 ? (_npc ? 2 : 1) : roll < 90 ? 0 : (_npc ? 1 : 2);
		else
			angle = roll < 50 ? 0 : roll < 75 ? 1 : 2;
	} while (angle == _gabboView);
	if (!loadBackground(kScene2070, angle)) {
		fail("Cannot load Gabbo's room");
		return;
	}
	_gabboView = angle;
	_gabboDelay = _random.getRandomNumberRng(15, 24);
}

void RunawayEngine::drawGabbo() {
	// Each camera angle has its own pair of actor tracks.
	if (_animation == 3 || _animation == 5) {
		drawAnimation(_animation, _frame);
		drawAnimation(_animation + 1, _animation == 3 ? 33 : 0);
	} else if (_gabboView == 0) {
		drawAnimation(3, _speaking && !_npc ? mouthFrame() : 0);
		drawAnimation(4, 33 + (_speaking && _npc ? mouthFrame() : 0));
	} else if (_gabboView == 1) {
		drawAnimation(5, _speaking && !_npc ? mouthFrame() : 0);
		drawAnimation(6, 0);
	} else {
		drawAnimation(7, _animation == 7 ? _frame : 0);
		drawAnimation(8, _npcFrame + (_npcFrame == 33 && _speaking && _npc ? mouthFrame() : 0));
	}
}

void RunawayEngine::gabboIntroduction() {
	playMovie("DATAVB28.000");
	_npcFrame = 33;
	say(0, 32);
	say(0, 33, true);
	say(0, 34);
	say(0, 42, true);
	say(0, 43, true);
	say(0, 44);
	say(0, 45, true);
	say(0, 46);
	playMovie("DATAVB31.000");
	say(0, 80);
	say(0, 81, true);
	_gabboDelay = 1;
	say(0, 82);
	say(0, 83, true);
	gabboDialogue();
}

void RunawayEngine::gabboDialogue() {
	const bool first = !_state.flags[kMetGabbo];
	Common::Array<Choice> options;
	options.push_back({10, _state.flags[kCasinoUnlocked] ? 1u : 0u});
	if (!_state.flags[kCasinoUnlocked])
		options.push_back({10, 10});
	if (_state.flags[kCasinoHatch])
		options.push_back({10, 20});
	options.push_back({10, 30 + 5 * _random.getRandomNumber(5)});
	options.push_back({10, _random.getRandomBit() ? 60u : 65u});
	while (running()) {
		int choice = choose(options);
		if (choice < 0)
			break;
		const uint topic = options.remove_at(choice).variant;
		say(11, topic, true);
		if (topic <= 1) {
			if (!topic)
				say(11, 1, true);
			say(11, _state.flags[kCasinoHatch] ? 3 : 2, true);
			say(11, 4, true);
			say(11, 5, true);
		} else if (topic == 10) {
			say(11, 11, true);
			say(11, 12, true);
		} else if (topic >= 60) {
			if (topic == 60)
				say(11, 61, true);
			break;
		}
	}
	if (first) {
		say(0, 91);
		say(0, 92, true);
		if (choose({{0, 93}, {0, 96}}) == 0) {
			say(0, 94);
			playMovie("DATAVB29.000");
			say(0, 95, true);
		}
	}
	_state.flags[kMetGabbo] = 1;
	_gabboDelay = 0;
	_gabboView = 2;
	if (running() && !loadBackground(kScene2070, 1)) {
		fail("Cannot load Gabbo's room");
		return;
	}
	animate(5, 91, 116);
	enter(kCorridor, Common::Point(127, 587), 3);
	animate(17, 0, 13, 18);
	if (first)
		say(0, 0);
}

void RunawayEngine::talkToGabbo() {
	walkTo(127, 587, 7);
	animate(15, 0, 29, 16);
	enter(kGabbo, Common::Point(), 0);
	animate(7, 117, 124);
	if (!_demo) {
		_npcFrame = 33;
		_gabboDelay = 1;
		say(0, 89 + _random.getRandomBit());
		gabboDialogue();
		return;
	}
	say(50, 0);
	while (running() && _npcFrame < 33 && !poll(false))
		tick();
	_npcFrame = 33;
	if (!_state.flags[kMetGabbo] || !_random.getRandomNumber(3)) {
		say(50, 1, true);
		say(50, 2);
		say(50, 3, true);
		say(50, 5, true);
		say(50, 6);
	} else {
		say(50, 7, true);
	}
	const uint angle = _random.getRandomNumber(1);
	if (running() && !loadBackground(kScene2070, angle)) {
		fail("Cannot load Gabbo's room");
		return;
	}
	animate(3 + 2 * angle, 91, 116);
	enter(kCorridor, Common::Point(127, 587), 3);
	animate(17, 0, 13, 18);
	if (!_state.flags[kMetGabbo])
		say(0, 0);
	_state.flags[kMetGabbo] = 1;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
