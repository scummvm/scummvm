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

const Room kScene2050 = {kIncinerator, 1280, 720, 20, "RESOURCE.B05", 0, 1, 3};

void RunawayEngine::drawIncinerator() {
	drawAnimation(8, (_time / kChapter2FrameTime) % 94);
	drawAnimation(9, (_time / kChapter2FrameTime) % 94);
	if (_animation == 14)
		drawAnimation(14, _frame + (_speaking && _frame == 67 ? mouthFrame() : 0));
	else if (_animation >= 0 || _state.position.y)
		drawActor();
	drawAnimation(4, 0, true);
}

void RunawayEngine::finishChapter2() {
	enter(kCasino, Common::Point(363, 544), 0);
	animate(13);
	enter(kIncinerator, Common::Point(), 0);
	playMovie("DATAVB10.000");
	animate(14, 0, 67);
	_animation = 14;
	_frame = 67;
	say(0, 10);
	animate(14, 86);
	_state.position = Common::Point(1260, 760);
	_state.facing = 7;
	walkInView(Common::Point(451, 629), 7, lineId(0, 11));
	findKurgan();
	enter(kIncinerator, Common::Point(), 0);
	animate(15);
	_animation = 15;
	_frame = 11;
	say(0, 20);
	_animation = -1;
	playMovieRange("DATAVB16.000", 1, 142);
	animate(16, 0, 22, 17);
	playMovieRange("DATAVB16.000", 143, 342);
	// Hold the last frame for Gina's question before Bennett answers
	// over the next chapter's title.
	if (_speaking) {
		const uint elapsed = _system->getMillis() - _speechStart;
		if (elapsed < _audio.lineDuration())
			waitMovie(_audio.lineDuration() - elapsed);
		_audio.stopSpeech();
		_speaking = false;
		_subtitle.clear();
	}
	if (running())
		startChapter3(3);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
