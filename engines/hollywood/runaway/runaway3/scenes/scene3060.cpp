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

const Room kScene3060 = {kUnderCabinet, 1280, 720, 6, "RESOURCE.C06", 0, 1, 0};

void RunawayEngine::drawUnderCabinet() {
	if (_state.flags[kTakenEnvelope])
		drawAnimation(4, 0);
	drawAnimation(5, _animation == 5 ? _frame : 10);
}

void RunawayEngine::underCabinetAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool keys = flags[kTakenCabinKeys];
	if (spot == 1) {
		if (item) {
			refuseDiscard();
		} else if (verb == kLook) {
			say(2, _random.getRandomBit());
		} else {
			animate(5, 10, 0);
			enterChapter3(3155);
		}
		return;
	}

	if (spot == 2 && item == kHook && !keys) {
		speak(7000 + _random.getRandomBit() * 10);
		if (flags[kTakenEnvelope])
			playMovieRange("DATAVC02.000", 187, 273);
		else
			playMovieRange("DATAVC02.000", 100, 186);
		flags[kTakenCabinKeys] = 1;
		take(kCabinKeys, lineId(6, 1));
		enterChapter3(3155);
		return;
	}
	if (spot == 3 && item == kPaddle) {
		say(12, 0);
		playMovieRange("DATAVC02.000", 274, 363);
		flags[kTakenEnvelope] = 1;
		_state.items.push_back(kEnvelope);
		enterChapter3(3155);
		return;
	}
	if (item && (spot != 2 || item != kHook)) {
		if (spot == 2) {
			if (keys)
				say(7, 1);
			else
				say(item == kPaddle ? 7 : item == kNote ? 8 : 9, 0);
		} else if (item == kNote) {
			say(13, 0);
		} else if (item == kArrow || item == kBow) {
			say(14, 0);
		} else {
			if (flags[kTriedThinItem] && _random.getRandomBit())
				say(5, 2);
			else
				say(15, 0);
			flags[kTriedThinItem] = 1;
		}
		return;
	}

	animate(5, 11, 22);
	_animation = 5;
	_frame = 23;
	if (spot == 3) {
		if (item) {
			refuseDiscard();
		} else if (verb == kLook) {
			say(10, flags[kSeenEnvelope]);
			flags[kSeenEnvelope] = 1;
		} else {
			say(5, flags[kTriedEnvelope] && _random.getRandomBit());
			flags[kTriedEnvelope] = 1;
		}
	} else if (item == kHook) {
		say(6, 2);
	} else if (verb == kLook) {
		if (keys) {
			byte &seen = flags[kSeenEmptyHole];
			say(4, (seen < 2 ? seen++ == 0 : _random.getRandomBit()) ? 3 : 1);
		} else {
			byte &seen = flags[kSeenCabinetHole];
			if (!seen || (seen > 1 && _random.getRandomBit())) {
				say(4, 0);
				if (!seen || _random.getRandomBit())
					say(4, 1);
			} else {
				say(4, 2);
			}
			if (seen < 2)
				++seen;
		}
	} else if (!keys) {
		repeatLine(kTriedCabinetHole, 5, 2);
	} else {
		say(5, 2);
	}
	animate(5, 27);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
