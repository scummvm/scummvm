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

#include "common/file.h"
#include "common/util.h"
#include "hollywood/runaway/runaway1/animation.h"
#include "hollywood/runaway/runaway1/audio.h"
#include "hollywood/runaway/runaway1/graphics.h"

namespace Hollywood {
namespace {

// The original 0x40fef0 generates one mouth shape per text character. Work
// on decoded letters so accented French, German and Spanish vowels also
// select the appropriate shape, independently of the source code page.
uint32 speechLetter(uint32 c) {
	if ((c >= 'A' && c <= 'Z') || (c >= 0xc0 && c <= 0xde && c != 0xd7))
		c += 0x20;
	switch (c) {
	case 0xe0: case 0xe1: case 0xe2: case 0xe3: case 0xe4: case 0xe5: return 'a';
	case 0xe8: case 0xe9: case 0xea: case 0xeb: return 'e';
	case 0xec: case 0xed: case 0xee: case 0xef: return 'i';
	case 0xf2: case 0xf3: case 0xf4: case 0xf5: case 0xf6: return 'o';
	case 0xf9: case 0xfa: case 0xfb: case 0xfc: return 'u';
	case 0xe7: return 'c';
	case 0xf1: return 'n';
	default: return c;
	}
}

byte speechVowel(uint32 c) {
	switch (c) {
	case 'a': return 1;
	case 'e': return 2;
	case 'i': return 3;
	case 'o': return 4;
	case 'u': return 5;
	default: return 0;
	}
}

byte speechMouth(uint32 c, uint32 next, byte previous) {
	const byte vowel = speechVowel(c), nextVowel = speechVowel(next);
	if (vowel)
		return vowel;
	// Native 0x40fd30 anticipates the next vowel for most consonants, closes
	// for B/P/V, and retains the previous shape at spaces and some endings.
	switch (c) {
	case 'b': case 'p': case 'v': return 0;
	case 'f': return 5;
	case 'l': return next == 'l' ? 3 : nextVowel ? nextVowel : previous;
	case 'm': return nextVowel ? 0 : previous;
	case 's': return nextVowel ? nextVowel : previous;
	case ' ': return previous;
	default:
		if ((c >= 'a' && c <= 'z') || c == 0xdf)
			return next == ' ' ? previous : nextVowel;
		return 0;
	}
}

} // End of anonymous namespace

bool RunawayLipSync::loadRecording(uint16 sample) {
	const uint headerSize = 6000 * 6;
	Common::File file;
	if (sample >= 6000 || !file.open("RESOURCE.004") || file.size() < headerSize || !file.seek(sample * 6))
		return false;
	const uint32 offset = file.readUint32LE();
	const uint16 size = file.readUint16LE();
	if (file.err() || !size || size > 400 || offset < headerSize || offset > file.size() ||
			size > file.size() - offset || !file.seek(offset))
		return false;
	_frames.resize(size);
	if (file.read(_frames.data(), size) != size)
		return false;
	for (uint i = 0; i < size; ++i) {
		if (_frames[i] > 5)
			return false;
	}
	return true;
}

void RunawayLipSync::start(const Common::U32String &text, uint32 now, uint32 duration, Common::RandomSource &random, uint16 sample, bool randomMouth) {
	_started = now;
	_duration = duration ? duration : text.size() * 80;
	if (sample && duration && loadRecording(sample)) {
		// Retail 0x413650 advances recorded mouth shapes every five 10 ms ticks.
		_frameDuration = 50;
	} else {
		_frames.resize(text.size());
		if (_frames.empty())
			return;
		// The native timer advances in 10 ms ticks, rounding up at a fractional
		// tick of 0.3. Without a voice sample it uses 80 ms per character.
		_frameDuration = duration ? MAX<uint>(1, (duration / _frames.size() + 7) / 10) * 10 : 80;
		if (randomMouth) {
			// Museum demo 0x42a950 picks a different mouth each tick and blinks for one tick.
			byte previous = 0;
			for (uint i = 0; i < _frames.size(); ++i) {
				const bool blink = previous < 6 && !random.getRandomNumber(14);
				byte mouth;
				do {
					mouth = random.getRandomNumber(5);
				} while (mouth == previous % 6);
				_frames[i] = previous = mouth + (blink ? 6 : 0);
			}
			return;
		}
		for (uint i = 0; i < _frames.size(); ++i) {
			const uint32 c = speechLetter(text[i]);
			const uint32 next = i + 1 < text.size() ? speechLetter(text[i + 1]) : 0;
			_frames[i] = speechMouth(c, next, i ? _frames[i - 1] : 0);
		}
	}
	// Retail 0x416d00/0x416d90 overlay four-frame blinks on both recorded
	// and text-derived mouth shapes.
	bool blink = false;
	for (uint i = 0; i < _frames.size(); i += 4) {
		blink = !blink && random.getRandomNumber(4) == 0;
		if (blink) {
			for (uint j = i; j < MIN<uint>(i + 4, _frames.size()); ++j)
				_frames[j] += 6;
		}
	}
}

byte RunawayLipSync::frame(uint32 now) const {
	const uint32 elapsed = now - _started;
	const uint index = elapsed / _frameDuration;
	return elapsed < _duration && index < _frames.size() ? _frames[index] : 0;
}

void RunawayCarlaAnimation::update(uint32 now, bool talking, Common::RandomSource &random) {
	if (talking && (_state == kBreathing || _state == kWaiting)) {
		_state = kTurning;
		_step = 50;
		_tick = now;
	} else if (!talking && _state == kTalking) {
		_state = kReturning;
		_step = 81;
		_tick = now;
	}
	if (now - _tick < 80) {
		return;
	}
	_tick = now;
	switch (_state) {
	case kBreathing:
		if (++_step == 24) {
			_state = kWaiting;
			_step = 0;
			_wait = 12 * (1 + random.getRandomNumber(2));
		}
		break;
	case kWaiting:
		if (!--_wait) {
			_state = random.getRandomNumber(9) ? kBreathing : kDrinking;
		}
		break;
	case kDrinking:
		if (++_step == 60) {
			_hasDrunk = true;
			_state = kBreathing;
			_step = 0;
		}
		break;
	case kTurning:
		if (++_step == 81) {
			_state = kTalking;
		}
		break;
	case kTalking:
		break;
	case kReturning:
		if (--_step == 49) {
			_state = kBreathing;
			_step = 0;
		}
		break;
	}
}

uint RunawayCarlaAnimation::frame(byte mouth) const {
	if (_state == kTalking) {
		return 81 + mouth;
	}
	if (_state == kDrinking) {
		// Both bus views share the drink sequence: raise, hold, then lower.
		return _step < 25 ? 24 + _step : _step < 35 ? 49 : 83 - _step;
	}
	return _step;
}

void RunawayAntennaAnimation::update(uint32 now, Common::RandomSource &random, RunawayAudio &audio) {
	// Both hotel views pause at frames 0, 47 and 96, reversing between them.
	while (now - _tick >= 80) {
		_tick += 80;
		if (_moving) {
			if (_frame == _target) {
				_moving = false;
				audio.stopEffect(1);
			} else {
				_frame += _frame < _target ? 1 : -1;
			}
		} else if (!random.getRandomNumber(99)) {
			_target = _frame == 47 ? (random.getRandomBit() ? 0 : 96) : 47;
			_frame += _frame < _target ? 1 : -1;
			_moving = true;
			resumeAudio(audio);
		}
	}
}

void RunawayAntennaAnimation::resumeAudio(RunawayAudio &audio) const {
	if (_moving && !audio.effectPlaying(1)) {
		audio.playEffectAt(55, Common::Point(30, 200), 3, 1, true);
	}
}

} // End of namespace Hollywood
