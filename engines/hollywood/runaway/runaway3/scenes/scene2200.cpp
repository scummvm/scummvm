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

const Room kScene2200 = {kPhotos, 1280, 720, 6, "RESOURCE.B20", 0, 3, 0};

void RunawayEngine::drawPhotos() {
	if (_animation == 5)
		drawAnimation(5, _frame);
}

void RunawayEngine::photoAction(byte spot, Verb verb, byte item) {
	if (spot == 15) {
		enter(kCorridor, Common::Point(1081, 546), 1);
		return;
	}
	if (!spot || spot > 14)
		return;
	if (verb == kLook) {
		// The close-ups are stored in board order.
		static const byte portraits[] = {0, 0, 1, 6, 2, 7, 10, 9, 11, 12, 5, 4, 3, 8, 13};
		_animation = 5;
		_frame = portraits[spot];
		uint variant = 0;
		switch (spot) {
		case 1:
		case 2:
			variant = _random.getRandomNumber(1) * 2;
			break;
		case 6:
			if (_state.flags[kBrianPortrait] < 3)
				variant = _state.flags[kBrianPortrait]++;
			else
				variant = _random.getRandomNumber(5);
			break;
		case 7:
			variant = _random.getRandomNumber(2);
			if (variant)
				++variant;
			break;
		case 9:
		case 10:
			variant = _random.getRandomNumber(1);
			break;
		case 12:
			variant = 10 + _random.getRandomNumber(1);
			break;
		case 14:
			variant = _random.getRandomNumber(1) ? 2 : 10;
			break;
		default:
			variant = _random.getRandomNumber(2);
		}
		say(2 * spot, variant);
		_animation = -1;
	} else {
		static const byte rows[] = {0, 3, 5, 7, 9, 11, 13, 15, 17, 19, 19, 23, 25, 27, 29};
		say(rows[spot], 0);
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
