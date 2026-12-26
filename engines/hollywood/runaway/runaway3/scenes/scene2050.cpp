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

void RunawayEngine::incineratorAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (spot == 4 && item == kBowl && flags[kBowlState] == 1) {
			say(9, 0);
			walkTo(907, 570, 7);
			say(9, 1);
			animate(18, 0, 24, 19);
			animate(18, 59, 164, 19);
			enter(kKurgan, Common::Point(573, 745), 0);
			animate(13, 45, 54);
			flags[kBowlState] = 2;
			showKurgan(3);
			animate(13, 55, 75);
			_state.facing = 4;
			say(0, 0);
			checkKurgan();
		} else if (spot == 4 && item == kForceps) {
			say(21, 0);
		} else if (spot == 4) {
			say(15, 0);
		} else if (spot == 6) {
			say(17, 0);
		} else {
			refuse();
		}
		return;
	}
	switch (spot) {
	case 1:
		if (look) {
			say(2, 0);
		} else {
			walkTo(1260, 760, 3);
			animate(13);
			enterDucts(2);
		}
		break;
	case 2:
		if (look) {
			say(3, flags[kSeenMorgueDoor]);
			flags[kSeenMorgueDoor] ^= 1;
		} else {
			walkTo(451, 629, 7);
			enterKurgan(false);
		}
		break;
	case 4:
		if (!look) {
			walkTo(907, 570, 7);
			animate(18, 0, 24, 19);
			animate(18, 25, 56, 19, lineId(6, 0));
		} else if (flags[kBowlState] == 2) {
			say(5, 2);
		} else {
			repeatLine(kSeenIncinerator, 5, 2);
		}
		break;
	case 5:
		say(look ? 10 : 11, _random.getRandomNumber(2));
		break;
	case 6:
		if (look) {
			const uint first = flags[kSeenFreightLift] ? 2 : 0;
			say(12, first);
			say(12, first + 1);
			flags[kSeenFreightLift] ^= 1;
		} else {
			say(13, _random.getRandomBit());
		}
		break;
	default:
		refuse();
		break;
	}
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
