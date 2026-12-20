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

#include "common/system.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

const Room kScene2160 = {kTelevision, 1280, 720, 10, "RESOURCE.B16", 0, 1, 0};

void RunawayEngine::drawTelevision() {
	uint frame = 11;
	if (_animation == 5) {
		frame = _frame;
	} else if (_speaking) {
		frame += mouthFrame();
	} else if (!_busy) {
		const uint idle = (_time / kChapter2FrameTime) % 310;
		if (idle < 20)
			frame = 30 + idle;
		else if (idle >= 155 && idle < 174)
			frame = 51 + idle - 155;
	}
	// The cushion compresses as Brian sits down, then springs back as he leaves.
	const uint cushion = frame < 5 ? 0 : frame < 8 ? frame - 4 : frame < 128 ? 3 : 4;
	drawAnimation(6, cushion);
	drawAnimation(5, frame);
	if (frame < 71 || frame > 121)
		drawAnimation(9, 0);
}

void RunawayEngine::televisionAction(byte spot, Verb verb, byte item) {
	if (item) {
		if (spot == 1) {
			static const byte replies[] = {2, 3, 5};
			speak(277000 + 10 * replies[_random.getRandomNumber(2)]);
		} else if (item == kWeight || item == kMachete) {
			say(8, _random.getRandomBit());
		} else if (item == kFunnel) {
			speak(279000 + 10 * _random.getRandomBit());
		} else {
			speak(214000);
		}
	} else if (verb == kLook) {
		say(spot + 1, _random.getRandomNumber(2));
	} else if (spot == 1) {
		animate(5, 123, 131);
		enter(kRecreation, Common::Point(645, 480), 5);
	} else {
		changeChannels();
	}
}

void RunawayEngine::changeChannels() {
	speak(1005000 + 10 * _random.getRandomNumber(2));
	animate(5, 71, 82);
	byte &channel = _state.flags[kTVChannel];
	// The remote alternates between stations with speech and instrumental clips.
	for (int left = _random.getRandomNumberRng(2, 9); running() && left > 0; --left) {
		animate(5, 102, 109);
		_ambientVoice.stop();
		_effect.stop();
		channel = channel ? 0 : _random.getRandomNumberRng(1, 8);
		if (left == 1)
			break;

		uint duration = _random.getRandomNumberRng(500, 2499);
		if (!channel) {
			playEffect(30 + _random.getRandomNumber(6));
		} else {
			uint variant;
			switch (channel) {
			case 1:
				variant = _state.flags[kTVDocumentary];
				_state.flags[kTVDocumentary] = (variant + 1) % 8;
				playEffect(37);
				duration = _random.getRandomNumberRng(3000, 5999);
				break;
			case 2:
				variant = 10 + _state.flags[kTVFilm];
				duration = _state.flags[kTVFilm] ? _random.getRandomNumberRng(100, 2099) : 12500;
				_state.flags[kTVFilm] = 1;
				break;
			case 3: variant = 30; break;
			case 4: variant = 31 + _random.getRandomBit(); break;
			case 5: variant = 33; break;
			case 6: variant = 34; break;
			case 7:
				variant = 35 + _random.getRandomBit();
				duration = _random.getRandomNumberRng(500, 1499);
				break;
			default:
				variant = 20;
				duration = _random.getRandomNumberRng(7000, 11999);
				break;
			}
			const int index = _audio.findLine(295000 + 10 * variant);
			if (index >= 0)
				_audio.play("DATAAA.000", index, Audio::Mixer::kSpeechSoundType, _ambientVoice, 190);
		}
		_animation = 5;
		_frame = 83;
		const uint32 start = _system->getMillis();
		while (running() && _system->getMillis() - start < duration && !poll(false))
			tick();
		_animation = -1;
	}
	animate(5, 111, 121);
	say(4, _random.getRandomNumber(3));
}

} // End of namespace Runaway3
} // End of namespace Hollywood
