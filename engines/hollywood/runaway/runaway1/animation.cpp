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

void updateRunawayBlink(uint32 now, uint32 &until, Common::RandomSource &random, uint chance, uint duration) {
	if (until) {
		if ((int32)(until - now) <= 0)
			until = 0;
	} else if (!random.getRandomNumber(chance - 1)) {
		until = now + duration;
	}
}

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

void RunawayIdleHead::reset(uint32 now) {
	_turnTick = _blinkTick = now;
	_step = _target = 6;
	_frame = 0;
	_blink = _active = false;
}

void RunawayIdleHead::pause(uint32 elapsed) {
	_turnTick += elapsed;
	_blinkTick += elapsed;
}

static const byte *headTurnFrames(RunawayIdleHead::Layout layout, bool isVertical) {
	static const byte horizontal[] = {24, 23, 22, 21, 20, 19, 0, 12, 13, 14, 15, 16, 17};
	static const byte vertical[] = {38, 37, 36, 35, 34, 33, 0, 26, 27, 28, 29, 30, 31};
	static const byte turtleHorizontal[] = {22, 21, 20, 19, 18, 17, 0, 10, 11, 12, 13, 14, 15};
	static const byte turtleVertical[] = {36, 35, 34, 33, 32, 31, 0, 24, 25, 26, 27, 28, 29};
	if (layout == RunawayIdleHead::kTurtle)
		return isVertical ? turtleVertical : turtleHorizontal;
	return isVertical ? vertical : horizontal;
}

void RunawayIdleHead::update(uint32 now, bool enabled, Common::RandomSource &random, Layout layout) {
	if (!enabled || !_active) {
		reset(now);
		_active = enabled;
		return;
	}
	// Retail 0x434c50 turns every 60 ms; 0x412f60 restores the 150 ms
	// blink clock after speech. The museum demo uses rand() % 400.
	const byte *frames = headTurnFrames(layout, false);
	const uint blinkInterval = 150;
	while (now - _turnTick >= 60 || now - _blinkTick >= blinkInterval) {
		if (now - _turnTick >= 60 && (int32)((_turnTick + 60) - (_blinkTick + blinkInterval)) <= 0) {
			_turnTick += 60;
			if (_step != _target) {
				_step += _target > _step ? 1 : -1;
				_frame = frames[_step];
			} else if (!_blink) {
				const uint choice = random.getRandomNumber(layout == kMuseum ? 399 : 499);
				if (_step == 6) {
					if (choice < 4)
						_target = choice < 2 ? 0 : 12;
				} else if (choice < 20) {
					_target = choice < 2 ? 12 - _step : 6;
				}
			}
		} else {
			_blinkTick += blinkInterval;
			if (_blink) {
				_blink = false;
				_frame = frames[_step];
			} else if (_step == _target && random.getRandomNumber(14) == 0) {
				_blink = true;
				_frame = frames[_step] + (_step == 6 ? (layout == kTurtle ? 9 : 6) : 1);
			}
		}
	}
}

void RunawayHeadMovement::start(Direction direction, uint16 hold, uint32 now) {
	_direction = direction;
	_hold = hold;
	_tick = _blinkTick = now;
	_step = 6;
	_frame = 0;
	_blink = false;
	_phase = kTurning;
}

void RunawayHeadMovement::returnToCenter(uint32 now) {
	if (!active())
		return;
	_phase = kReturning;
	_tick = now;
	if (_blink)
		--_frame;
	_blink = false;
}

void RunawayHeadMovement::pause(uint32 elapsed) {
	_tick += elapsed;
	_blinkTick += elapsed;
}

void RunawayHeadMovement::update(uint32 now, Common::RandomSource &random, RunawayIdleHead::Layout layout) {
	// Retail 0x436d40/0x436e30 use the same 60 ms turn clock as idle heads,
	// but explicitly hold a direction before returning to the center.
	const byte *frames = headTurnFrames(layout, _direction >= kUp);
	while (active()) {
		if (_phase == kHolding) {
			// The native wait ends when the quarter-second counter exceeds hold.
			const uint32 duration = (_hold + 1) * 250;
			if (_hold != kHold && now - _tick >= duration) {
				returnToCenter(_tick + duration);
				continue;
			}
			while (now - _blinkTick >= 150) {
				_blinkTick += 150;
				_blink = !_blink && random.getRandomNumber(14) == 0;
			}
			_frame = frames[_step] + (_blink ? 1 : 0);
			return;
		}
		if (now - _tick < 60)
			return;
		_tick += 60;
		const byte target = _phase == kReturning ? 6 : (_direction == kLeft || _direction == kUp) ? 0 : 12;
		if (_step != target)
			_step += _step < target ? 1 : -1;
		_frame = frames[_step];
		if (_step == target) {
			_phase = _phase == kReturning ? kInactive : kHolding;
			_blinkTick = _tick;
		}
	}
}

void RunawayIdleBody::reset(uint32 now) {
	_kind = kNone;
	_frames.clear();
	_tick = _lastInteraction = now;
	_step = 0;
	_returning = false;
}

void RunawayIdleBody::pause(uint32 elapsed) {
	_tick += elapsed;
	_lastInteraction += elapsed;
}

void RunawayIdleBody::interact(uint32 now) {
	_lastInteraction = now;
	if (!active() || _returning)
		return;
	if (_kind == kTurn) {
		reset(now);
		return;
	}
	_returning = true;
	const byte frame = _frames[_step];
	// Native 0x436650 lowers the arm before walking. A shrug already past
	// its halfway point finishes forwards instead.
	if (_kind == kShrug && frame > 5)
		return;
	_frames.clear();
	for (int i = frame; i >= 0; --i)
		_frames.push_back(i);
	_step = 0;
	_tick = now;
}

bool RunawayIdleBody::start(Kind kind, uint32 now, byte facing, RunawayActor &actor, Common::RandomSource &random) {
	if (!actor.loadIdle(facing, kind))
		return false;
	_kind = kind;
	_tick = now;
	_step = 0;
	_returning = false;
	_frames.clear();
	// The sequel stores complete gestures, including the return to rest.
	if (actor.usesTurtleDemoBanks()) {
		const uint count = kind == kScratch ? 39 : kind == kShrug ? 19 : 36;
		for (uint i = 0; i < count; ++i) {
			_frames.push_back(i);
			if (kind == kThink && i == 21)
				_frames.push_back(i);
		}
		if (kind == kShrug)
			_lastInteraction = now;
		return true;
	}
	// Retail 0x435dd0: scratch twice, shrug, or hold the thinking pose.
	if (kind == kScratch) {
		for (uint i = 0; i < 16; ++i)
			_frames.push_back(i);
		for (uint repeat = 0; repeat < 2; ++repeat) {
			for (uint i = 16; i < 20; ++i)
				_frames.push_back(i);
			for (int i = 18; i >= 15; --i)
				_frames.push_back(i);
		}
		for (int i = 14; i >= 0; --i)
			_frames.push_back(i);
	} else if (kind == kShrug) {
		_lastInteraction = now;
		for (uint i = 0; i < 13; ++i)
			_frames.push_back(i);
	} else {
		for (uint i = 0; i < 12; ++i)
			_frames.push_back(i);
		const uint hold = (1 + random.getRandomNumber(9)) * 10;
		for (uint i = 0; i < hold; ++i)
			_frames.push_back(12);
		for (int i = 11; i >= 0; --i)
			_frames.push_back(i);
	}
	return true;
}

bool RunawayIdleBody::update(uint32 now, bool enabled, bool headCentered, byte &facing, RunawayActor &actor, Common::RandomSource &random) {
	if (!enabled) {
		reset(now);
		return false;
	}
	if (now - _tick >= 60) {
		_tick = now;
		if (_kind == kTurn) {
			facing += facing < 4 ? 1 : -1;
			actor.setFrame(facing, 0);
			if (facing == 4 && !start(kShrug, now, facing, actor, random))
				reset(now);
		} else if (active()) {
			if (++_step == _frames.size()) {
				_kind = kNone;
				_returning = false;
			}
		} else if (headCentered) {
			// Retail 0x436840 checks each random gesture twice out of 1000.
			if (now - _lastInteraction >= 30000) {
				if (facing != 4)
					_kind = kTurn;
				else if (!start(kShrug, now, facing, actor, random))
					_lastInteraction = now;
			} else {
				const uint choice = random.getRandomNumber(999);
				if (choice < 4)
					start(choice < 2 ? kScratch : kThink, now, facing, actor, random);
			}
		}
	}
	if (_kind == kTurn)
		return actor.setFrame(facing, 0);
	return active() && actor.setIdleFrame(_frames[_step]);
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
