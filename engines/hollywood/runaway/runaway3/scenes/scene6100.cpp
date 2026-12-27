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

const Room kScene6100 = {kAwning, 1280, 720, 5, "RESOURCE.D10", 0, 1, 0};

void RunawayEngine::enterAwning() {
	enter(kAwning, Common::Point(), 0);
	animate(3, 0, 14);
	if (!_state.flags[kVisitedAwning]) {
		say(0, 0);
		say(0, 1);
		_state.flags[kVisitedAwning] = 1;
	}
}

void RunawayEngine::advanceBull() {
	// Bull alternates between two stances, each with its own gestures.
	if (_animation == 3 && _frame >= 72)
		return;
	if (_npcReverse) {
		--_npcFrame;
		if (_npcFrame == 28 || _npcFrame == 37) {
			_npcFrame = _npcFrame == 28 ? 0 : 32;
			_npcReverse = false;
		}
		return;
	}
	switch (_npcFrame) {
	case 0: {
		const uint roll = _random.getRandomNumber(99);
		_npcFrame = roll < 35 ? 1 : roll < 60 ? 13 : roll < 80 ? 28 : 0;
		break;
	}
	case 12:
	case 27:
		_npcFrame = 0;
		break;
	case 32: {
		const uint roll = _random.getRandomNumber(99);
		if (roll < 20) {
			_npcFrame = 31;
			_npcReverse = true;
		} else if (roll < 65) {
			_npcFrame = roll < 35 ? 37 : roll < 50 ? 42 : 51;
		}
		break;
	}
	case 39:
		if (!_random.getRandomNumber(19))
			_npcReverse = true;
		break;
	case 46:
		if (!_random.getRandomNumber(19))
			++_npcFrame;
		break;
	case 50:
	case 70:
		_npcFrame = 32;
		break;
	case 55:
		if (!_random.getRandomNumber(9))
			_npcFrame = 67;
		else if (_random.getRandomBit())
			++_npcFrame;
		break;
	case 66:
		_npcFrame = 55;
		break;
	default:
		++_npcFrame;
		break;
	}
	if (_npcFrame == 3 || _npcFrame == 21)
		playEffect(97);
	else if (_npcFrame == 22 || _npcFrame == 62)
		playEffect(98);
	else if (_npcFrame == 19)
		playEffect(99 + _random.getRandomBit());
}

void RunawayEngine::drawAwning() {
	uint brian = _animation == 3 ? _frame : 15;
	if (_speaking && (brian == 15 || brian == 81))
		brian += mouthFrame();
	drawAnimation(3, brian);
	if (_animation == 3 && _frame >= 100)
		drawAnimation(4, MIN<uint>(98, 83 + _frame - 100));
	else if (_animation == 3 && _frame >= 72)
		drawAnimation(4, 73 + _frame - 72);
	else
		drawAnimation(4, _npcFrame);
}

void RunawayEngine::distractBull() {
	byte *flags = _state.flags;
	if (!flags[kTriedBull]) {
		say(5, 0);
		flags[kTriedBull] = 1;
	}
	say(5, 1);
	bool tried[4] = {};
	while (running()) {
		Common::Array<Choice> options;
		if (!tried[0] && (flags[kBullOffice] || flags[kBullLaundry] || flags[kBullTrench]))
			options.push_back({91, 0});
		for (uint i = 1; i < 4; ++i) {
			if (!tried[i])
				options.push_back({91, i * 10});
		}
		if (options.empty())
			return;
		const int answer = options.size() == 1 ? 0 : choose(options, false, false);
		if (answer < 0) {
			say(90, 40);
			return;
		}
		const uint choice = options[answer].variant / 10;
		tried[choice] = true;
		switch (choice) {
		case 0:
			say(90, flags[kBullRoof] == 2 ? 1 : 0);
			if (!flags[kBullRoof])
				flags[kBullRoof] = 1;
			break;
		case 1:
			say(90, flags[kAskedTomAboutBull] ? 11 : 10);
			flags[kBullOffice] = 1;
			break;
		case 2:
			say(90, flags[kBullLaundry] == 2 ? 21 : 20);
			if (!flags[kBullLaundry])
				flags[kBullLaundry] = 1;
			break;
		case 3:
			if (!flags[kPlateRaised]) {
				say(90, flags[kBullTrench] ? 31 : 30);
				flags[kBullTrench] = 1;
				break;
			}
			say(90, 32);
			_music.stop();
			playMusicCue(14);
			animate(3, 34, 80);
			_animation = 3;
			_frame = 81;
			say(90, 35);
			playEffect(101);
			animate(3, 100, 117);
			if (running())
				playEnding();
			return;
		}
	}
}

void RunawayEngine::awningAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (item == kPlan)
			inventoryLine(57, _random.getRandomBit());
		else if (item == kTray)
			inventoryLine(64, _random.getRandomNumber(2));
		else if (spot == 1)
			inventoryLine(60, _random.getRandomNumber(2));
		else if (spot == 4)
			say(17, 0);
		else if (spot == 3 || item == kSpray || item == kBlowtorch)
			say(6, 0);
		else if (item == kBills) {
			inventoryLine(58, 0);
			say(9, 0);
		} else if (item == kFlyers)
			say(10, 0);
		else if (item == kIronHook || item == kHammer || item == kRubble)
			say(8, 0);
		else
			speak(1022000);
		return;
	}
	switch (spot) {
	case 1:
		if (look) {
			say(2, 0);
		} else {
			animate(3, 14, 0);
			enter(kAlley, Common::Point(826, 379), 4);
			walkTo(822, 415, 4);
		}
		break;
	case 2:
		if (!look)
			distractBull();
		else if (_random.getRandomBit())
			say(4, 1);
		else
			say(0, 1);
		break;
	case 3:
		if (look) {
			say(12, flags[kSeenEntrance] ? _random.getRandomNumber(2) : 0);
			if (!flags[kSeenEntrance])
				say(12, 1);
			flags[kSeenEntrance] = 1;
		} else if (!flags[kTriedEntrance]) {
			say(13, 0);
			say(13, 1);
			flags[kTriedEntrance] = 1;
		} else {
			say(13, _random.getRandomBit() ? 2 : 0);
		}
		break;
	case 4:
		if (look) {
			say(15, 0);
			if (!flags[kSeenAwning])
				say(15, 1);
			flags[kSeenAwning] = 1;
		} else {
			say(16, flags[kTriedAwning]);
			flags[kTriedAwning] = 1;
		}
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
