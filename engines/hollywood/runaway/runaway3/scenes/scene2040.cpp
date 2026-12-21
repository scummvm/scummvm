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

const Room kScene2040 = {kKurgan, 1280, 960, 15, "RESOURCE.B04", 0, 0, 0};

void RunawayEngine::drawKurgan() {
	drawAnimation(4, (_time / kChapter2FrameTime) % 94);
	drawAnimation(7, 0);
	if (_animation >= 0)
		drawAnimation(_animation, _frame + (_speaking && _frame == 23 ? mouthFrame() : 0));
	drawAnimation(5, 0, true);
}

void RunawayEngine::findKurgan() {
	enter(kKurgan, Common::Point(1068, 872), 5);
	playMusicCue(25);
	animate(10, 0, 23);
	_animation = 10;
	_frame = 23;
	say(10, 0);
	say(10, 1);
	playMovie("DATAVB19.000");
	animate(10, 41);
	animate(11);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
