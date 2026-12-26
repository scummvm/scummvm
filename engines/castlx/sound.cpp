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

#include "audio/fmopl.h"
#include "common/func.h"
#include "common/textconsole.h"

#include "castlx/sound.h"

namespace Castlx {

// Register image loaded by the driver on reset (FF = register not used)
static const byte kAdlibDefaultRegisters[256] = {
	0x00, 0x20, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
	0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
	0x01, 0x01, 0x01, 0x0B, 0x0B, 0x0B, 0xFF, 0xFF, 0x01, 0x01, 0x01, 0x0B, 0x0B, 0x0B, 0xFF, 0xFF,
	0x00, 0x01, 0x04, 0x00, 0x0C, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
	0x4F, 0x4F, 0x4F, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0x4F, 0x4F, 0x4F, 0x00, 0x00, 0x00, 0xFF, 0xFF,
	0x0B, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
	0xF1, 0xF1, 0xF1, 0xF2, 0xF2, 0xF2, 0xFF, 0xFF, 0xF1, 0xF1, 0xF1, 0xF2, 0xF2, 0xF2, 0xFF, 0xFF,
	0xA8, 0xF7, 0xF7, 0xD6, 0xF8, 0xF5, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
	0x53, 0x53, 0x53, 0x74, 0x74, 0x74, 0xFF, 0xFF, 0x53, 0x53, 0x53, 0x74, 0x74, 0x74, 0xFF, 0xFF,
	0x4C, 0xB5, 0xB5, 0x4F, 0xB5, 0xB5, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x05, 0x59, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0A, 0x09, 0xFF, 0xFF, 0xFF, 0xFF, 0x20, 0xFF, 0xFF,
	0x06, 0x06, 0x06, 0x06, 0x06, 0x06, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
	0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};

static const uint16 kAdlibFreqTable[97] = {
	0x0159, 0x016D, 0x0183, 0x019A, 0x01B2, 0x01CC, 0x01E8, 0x0205, 0x0223, 0x0244, 0x0266, 0x028B,
	0x0559, 0x056D, 0x0583, 0x059A, 0x05B2, 0x05CC, 0x05E8, 0x0605, 0x0623, 0x0644, 0x0666, 0x068B,
	0x0959, 0x096D, 0x0983, 0x099A, 0x09B2, 0x09CC, 0x09E8, 0x0A05, 0x0A23, 0x0A44, 0x0A66, 0x0A8B,
	0x0D59, 0x0D6D, 0x0D83, 0x0D9A, 0x0DB2, 0x0DCC, 0x0DE8, 0x0E05, 0x0E23, 0x0E44, 0x0E66, 0x0E8B,
	0x1159, 0x116D, 0x1183, 0x119A, 0x11B2, 0x11CC, 0x11E8, 0x1205, 0x1223, 0x1244, 0x1266, 0x128B,
	0x1559, 0x156D, 0x1583, 0x159A, 0x15B2, 0x15CC, 0x15E8, 0x1605, 0x1623, 0x1644, 0x1666, 0x168B,
	0x1959, 0x196D, 0x1983, 0x199A, 0x19B2, 0x19CC, 0x19E8, 0x1A05, 0x1A23, 0x1A44, 0x1A66, 0x1A8B,
	0x1D59, 0x1D6D, 0x1D83, 0x1D9A, 0x1DB2, 0x1DCC, 0x1DE8, 0x1E05, 0x1E23, 0x1E44, 0x1E66, 0x1E8B,
	0xFFFF,
};

// Row counts selected by the duration commands 80-8F
static const uint16 kDurationTable[16] = {
	2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64, 96, 128, 192, 256, 384
};

// Register offset of each of the 18 operators
static const byte kOperatorOffsets[18] = {
	0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15
};

// Operators of each channel (modulator, carrier), as indexes into kOperatorOffsets
static const byte kMelodicOperators[18] = {
	0, 3, 1, 4, 2, 5, 6, 9, 7, 10, 8, 11, 12, 15, 13, 16, 14, 17
};

// Same in rhythm mode: channels 6 to 10 are bass drum, snare, tom-tom, cymbal and hi-hat
static const byte kRhythmOperators[22] = {
	0, 3, 1, 4, 2, 5, 6, 9, 7, 10, 8, 11, 12, 15, 16, 16, 14, 14, 17, 17, 13, 13
};

// The original timer interrupt runs at 1193182 / 0x2000 Hz
static const int kTimerFrequency = 146;

Sound::Sound() : _opl(nullptr), _active(false), _song(nullptr), _songSize(0), _songBase(0),
		_outVolume(0x3F), _outFreq(0), _envelopeTable(0), _patternTable(0), _enabled(0),
		_speedCounter(0), _speed(0), _masterVolume(0x3F), _fadeSpeed(8), _instrumentTable(0),
		_effectTable(0), _effectSpeedCounter(0), _effectSpeed(0), _channelCount(kMusicChannels), _muted(false), _musicAttenuation(0), _sfxAttenuation(0), _retrigger(false) {
	memset(_shadow, 0, sizeof(_shadow));
	memset(_written, 0xFF, sizeof(_written));

	for (int i = 0; i < kMusicChannels + kEffectChannels; ++i) {
		Channel &ch = _channels[i];
		memset(&ch, 0, sizeof(ch));
		ch.parent = (i < kMusicChannels) ? &ch : &_channels[i - kMusicChannels];
		ch.effect = (i < kEffectChannels) ? &_channels[kMusicChannels + i] : nullptr;
		ch.flags = kStopped;
		ch.instrument = 0xFF;
		ch.effectOrder[1] = 0xFF;
		ch.targetVolume = 0x3F;
	}
}

Sound::~Sound() {
	if (_opl) {
		_opl->stop();
		delete _opl;
	}
}

byte Sound::init() {
	_opl = OPL::Config::create();
	if (!_opl || !_opl->init()) {
		warning("Castlx: no AdLib emulator available, sound disabled");
		delete _opl;
		_opl = nullptr;
		return 0;
	}

	Common::StackLock lock(_mutex);
	_opl->writeReg(0x01, 0x20);
	_opl->writeReg(0xBD, 0x00);
	resetRegisters();
	_opl->start(new Common::Functor0Mem<void, Sound>(this, &Sound::onTimer), kTimerFrequency);
	return 1;
}

void Sound::setActive(bool active) {
	Common::StackLock lock(_mutex);
	_active = active;
}

void Sound::setVolumes(int musicVolume, int sfxVolume) {
	Common::StackLock lock(_mutex);
	_musicAttenuation = volumeToAttenuation(musicVolume);
	_sfxAttenuation = volumeToAttenuation(sfxVolume);
}

/**
 * @brief Convert a ScummVM volume (0-255, linear in amplitude like the mixer) into extra AdLib
 * attenuation steps of 0.75 dB. 255 adds nothing, 192 (the default) about 3 steps, 0 is silent
 */
byte Sound::volumeToAttenuation(int volume) {
	if (volume <= 0)
		return 0x3F;
	if (volume >= 255)
		return 0;
	// Each step divides the amplitude by 10^(0.75 / 20): stop at the step closest to the volume
	const double stepRatio = 0.917276;
	double level = 255.0;
	byte steps = 0;
	while (steps < 0x3F && (level + level * stepRatio) / 2 > volume) {
		level *= stepRatio;
		++steps;
	}
	return steps;
}

/**
 * @brief Apply ScummVM's Music or SFX volume to an attenuation (0 = loud, 3F = silent).
 * Not in the original: music and effects share the chip, so the mixer can't set them apart
 */
byte Sound::scaleVolume(byte volume, bool effect) const {
	int attenuation = MIN<int>(volume, 0x3F) + (effect ? _sfxAttenuation : _musicAttenuation);
	return (byte)MIN(attenuation, 0x3F);
}

void Sound::onTimer() {
	Common::StackLock lock(_mutex);
	if (_active)
		tick();
}

byte Sound::readSong(int32 pos) const {
	if (!_song || pos < 0 || (uint32)pos >= _songSize)
		return 0xFF;
	return _song[pos];
}

uint16 Sound::readSongWord(int32 pos) const {
	return readSong(pos) | (readSong(pos + 1) << 8);
}

byte Sound::orderByte(const Channel *ch, int32 pos) const {
	if (ch->orderInDriver)
		return (pos >= 0 && pos < 2) ? ch->effectOrder[pos] : 0xFF;
	return readSong(pos);
}

const byte *Sound::channelOperators() const {
	return (_channelCount == 9) ? kMelodicOperators : kRhythmOperators;
}

void Sound::writeRegister(int reg, byte value) {
	if (_opl)
		_opl->writeReg(reg, value);
}

/**
 * @brief Send the registers that changed since the last flush
 */
void Sound::flushRegisters() {
	_written[1] = 0xFF;
	for (int reg = 0; reg < 256; ++reg) {
		if (_shadow[reg] != _written[reg])
			writeRegister(reg, _shadow[reg]);
	}
	memcpy(_written, _shadow, sizeof(_written));
}

void Sound::resetRegisters() {
	memset(_written, 0xFF, sizeof(_written));
	memcpy(_shadow, kAdlibDefaultRegisters, sizeof(_shadow));
	flushRegisters();
}

void Sound::silenceAll() {
	Common::StackLock lock(_mutex);
	memcpy(_shadow, kAdlibDefaultRegisters, sizeof(_shadow));
	memset(_shadow + 0x40, 0x3F, 0x15);
	_shadow[0xBD] = 0;
	flushRegisters();
}

/**
 * @brief Set both operators of a channel to the lowest level
 */
void Sound::silenceChannel(int hwChannel) {
	const byte *ops = channelOperators();
	_shadow[0x40 + kOperatorOffsets[ops[2 * hwChannel]]] |= 0x3F;
	_shadow[0x40 + kOperatorOffsets[ops[2 * hwChannel + 1]]] |= 0x3F;
	flushRegisters();
}

/**
 * @brief Key a channel off on the chip right away, so the next flush keys it on again and restarts the note
 */
void Sound::keyOff(int hwChannel) {
	if (_channelCount != 9 && hwChannel > 5) {
		_written[0xBD] &= ~(1 << (10 - hwChannel));
		writeRegister(0xBD, _written[0xBD]);
	} else {
		_written[0xB0 + hwChannel] &= ~0x20;
		writeRegister(0xB0 + hwChannel, _written[0xB0 + hwChannel]);
	}
}

void Sound::loadSong(const byte *data, uint32 size, int index) {
	Common::StackLock lock(_mutex);
	_song = data;
	_songSize = data ? size : 0;
	if (!_song)
		return;

	_songBase = readSongWord(2 * index);
	_enabled = 0;
	_speedCounter = _speed = _effectSpeedCounter = _effectSpeed = readSong(_songBase);
	_channelCount = readSong(_songBase + 2);
	_effectTable = _songBase + readSongWord(_songBase + 6);
	_envelopeTable = _songBase + readSongWord(_songBase + 8);
	_instrumentTable = _songBase + readSongWord(_songBase + 10);
	_patternTable = _songBase + 0x22;
	_masterVolume = 0;

	for (int i = 0; i < _channelCount && i < kMusicChannels; ++i) {
		Channel &ch = _channels[i];
		ch.orderStart = _songBase + readSongWord(_songBase + 0x0C + 2 * i);
		ch.orderInDriver = false;
		ch.flags = kStopped;
		ch.instrument = 0xFF;
		ch.volume = 0;
		ch.targetVolume = 0;
	}
}

uint16 Sound::control(int16 value, uint16 flags, uint16 mask) {
	Common::StackLock lock(_mutex);

	if (_channelCount == 11)
		_shadow[0xBD] |= 0x20;
	else
		_shadow[0xBD] &= ~0x20;

	// Global settings
	switch (flags) {
	case 0x800:
		_masterVolume = value;
		return 0xFFFF;
	case 0x400:
		_speed = _speedCounter = value;
		return 0xFFFF;
	case 0x1000:
		_fadeSpeed = value;
		return 0xFFFF;
	default:
		break;
	}

	uint16 result = 0xFFFF;
	bool allFaded = true;
	mask &= 0x7FF;
	if (!mask)
		mask = 0x7FF;

	for (int i = 0; i < _channelCount && i < kMusicChannels; ++i) {
		if (!(mask & (1 << i)))
			continue;

		Channel &ch = _channels[i];
		ch.instrument = 0xFF;
		if (flags & 0x8000)
			ch.targetVolume = value & 0x3F;
		if (flags & 0x2000)
			ch.volume = ch.targetVolume = value;
		if (flags & 0x100) {
			// Fade in
			ch.volume = 0x3F;
			ch.targetVolume = _masterVolume;
		}
		if (flags & 0x200)
			ch.targetVolume = 0x3F; // Fade out
		if (flags & 0x40) {
			ch.flags |= kStopped;
			silenceChannel(i);
		}
		if (flags & 0x80) {
			ch.flags = 0x80 | kRestart;
			_enabled = 1;
		}
		if (flags & 0x20)
			ch.flags |= kLoop;
		if ((flags & 0x10) && !(ch.flags & kStopped)) {
			// Position query
			if (ch.position < result)
				result = ch.position;
			if ((int8)_channels[i].volume < 0x3E)
				allFaded = false;
		}
	}

	if (result != 0xFFFF && allFaded)
		result = 0xFFFE;
	return result;
}

void Sound::playEffect(int id, uint16 flags, uint16 mask) {
	Common::StackLock lock(_mutex);
	if (!_song)
		return;

	int32 pos = _effectTable + 5 * id;
	for (byte pattern = readSong(pos); pattern != 0xFF; pattern = readSong(++pos)) {
		// One pattern per effect channel
		uint16 effectMask = mask & 0x0F;
		if (!effectMask)
			effectMask = 0x0F;

		Channel *cur = &_channels[0];
		for (int i = 0; i < kEffectChannels; ++i) {
			// The original resets the instrument of the last channel it looked at
			cur->instrument = 0xFF;
			if (!(effectMask & (1 << i)))
				continue;

			Channel *music = &_channels[i];
			cur = music->effect;
			if (flags & 0x8000)
				cur->targetVolume = pattern;
			if (flags & 0x2000)
				cur->volume = cur->targetVolume = pattern;
			if (flags & 0x100) {
				cur->volume = 0;
				cur->targetVolume = cur->freq >> 8;
			}
			if (flags & 0x200)
				cur->flags |= 0x200;
			if (flags & 0x40) {
				cur->flags = kStopped;
				music->instrument = 0xFF;
				music->flags &= ~kEffectActive;
				if (music->flags & kStopped)
					silenceChannel(_channelCount - (kEffectChannels - i));
			}
			if ((flags & 0x80) && !((flags & 0x4000) && (music->flags & kEffectActive))) {
				cur->effectOrder[0] = pattern;
				cur->effectOrder[1] = 0xFF;
				cur->orderStart = 0;
				cur->orderInDriver = true;
				cur->flags = (cur->flags & 0xFF9F) | 0x80 | kEffectActive | kRestart;
				music->flags |= kEffectActive;
				cur->volume = 0;
				cur->targetVolume = 0;
				_enabled = 1;
			}
			if (flags & 0x20)
				cur->flags |= kLoop;
		}
		mask <<= 1;
	}
}

void Sound::toggleMute() {
	Common::StackLock lock(_mutex);
	_muted = !_muted;
}

/**
 * @brief Timer tick: advance every channel, then send the changed registers
 */
void Sound::tick() {
	if (!_enabled) {
		_enabled = 1;
		return;
	}
	_enabled = 0;

	--_speedCounter;
	--_effectSpeedCounter;

	const byte *ops = channelOperators();
	for (int cl = 0; cl < _channelCount && cl < kMusicChannels; ++cl) {
		Channel *music = &_channels[cl];
		_outVolume = 0x3F;
		_outFreq = 0;
		tickChannel(music, cl, false);
		Channel *played = music;
		if ((music->flags & kEffectActive) && music->effect) {
			// A sound effect takes over the channel
			played = music->effect;
			_outVolume = 0x3F;
			_outFreq = 0;
			tickChannel(played, cl, true);
		}

		if (_retrigger)
			keyOff(cl);

		uint16 freq = _outFreq;
		if (_channelCount == 9 || cl <= 5) {
			if (freq)
				freq |= 0x2000; // Key on
			_shadow[0xA0 + cl] = freq & 0xFF;
			_shadow[0xB0 + cl] = freq >> 8;
		} else {
			if (cl <= 6) {
				freq &= 0x1FFF;
				_shadow[0xA0 + cl] = freq & 0xFF;
				_shadow[0xB0 + cl] = freq >> 8;
			}
			// Drums are only ever switched on
			if (freq)
				_shadow[0xBD] |= 1 << (10 - cl);
		}

		byte volume = scaleVolume(_outVolume & 0xFF, played != music);
		if (played->carrierOnly != 1) {
			byte &reg = _shadow[0x40 + kOperatorOffsets[ops[2 * cl]]];
			reg = (reg & 0xC0) | volume;
		}
		byte &reg = _shadow[0x40 + kOperatorOffsets[ops[2 * cl + 1]]];
		reg = (reg & 0xC0) | (_muted ? 0x3F : volume);
	}

	if (!_speedCounter)
		_speedCounter = _speed;
	if (!_effectSpeedCounter)
		_effectSpeedCounter = _effectSpeed;

	flushRegisters();
	_enabled = 1;
}

/**
 * @brief Advance a channel by one tick: volume fade, pattern reading and output
 */
void Sound::tickChannel(Channel *ch, int hwChannel, bool effect) {
	_retrigger = false;
	if (ch->flags & kStopped)
		return;

	// Volume fade
	if (ch->targetVolume != ch->volume) {
		++ch->fadeCounter;
		if ((int8)ch->fadeCounter > (int8)_fadeSpeed) {
			ch->fadeCounter = 0;
			if ((int8)ch->targetVolume <= (int8)ch->volume)
				--ch->volume;
			else
				++ch->volume;
		}
	}

	bool readOrder = false;
	if (ch->flags & kRestart) {
		ch->flags &= ~kRestart;
		ch->orderPos = ch->orderStart;
		ch->position = 0;
		readOrder = true;
	} else {
		if (!(effect ? _effectSpeedCounter : _speedCounter))
			--ch->duration;
		if (ch->duration)
			goto output;
		ch->duration = ch->durationReload;
	}

	for (;;) {
		byte b;
		if (!readOrder) {
			b = readSong(ch->patternPos);
			if (b != 0xFF) {
				++ch->patternPos;
				if (!(b & 0x80)) {
					// Note
					if (b)
						b += ch->transpose;
					ch->freq = ch->freqBase = kAdlibFreqTable[MIN<int>(b, ARRAYSIZE(kAdlibFreqTable) - 1)];
					Envelope &env = ch->env;
					env.step = 0;
					env.offset = 0;
					env.base = 0;
					env.repeat = 0;
					env.counter = 0;
					env.flags = (env.flags | 1) & ~4;
					break;
				}

				if (b == 0xE3 || (b & 0xE0) == 0xA0) {
					// Instrument, loaded on the hardware channel when it changes
					byte instrument = (b == 0xE3) ? readSong(ch->patternPos++) & 0x7F : b & 0x1F;
					Channel *owner = ch->parent;
					if (instrument != owner->instrument) {
						owner->instrument = instrument;
						loadInstrument(ch, hwChannel, instrument);
					}
					if (!effect)
						_retrigger = true;
					continue;
				}

				if (!(b & 0x40)) {
					ch->duration = ch->durationReload = kDurationTable[b & 0x0F];
					continue;
				}

				if (!(b & 0x20)) {
					ch->volumeOffset = (b & 0x1F) * 2 + 1;
					continue;
				}

				switch (b & 3) {
				case 0:
					ch->transpose = readSong(ch->patternPos++);
					break;
				case 1: {
					// Pitch envelope
					int32 data = _envelopeTable + 13 * readSong(ch->patternPos++);
					Envelope &env = ch->env;
					env.flags = readSong(data) & 0x80;
					env.loopDelta = 0;
					env.step = 0;
					env.offset = 0;
					env.base = 0;
					env.repeat = 0;
					env.counter = 0;
					env.flags |= 1;
					env.dataPos = data + 1;
					break;
				}
				case 2:
					_effectSpeed = _effectSpeedCounter = readSong(ch->patternPos++);
					break;
				default:
					break;
				}
				continue;
			}
		}

		// End of the pattern: next entry of the order list
		readOrder = false;
		byte order = orderByte(ch, ch->orderPos);
		if (order == 0xFF) {
			if (ch->flags & kLoop) {
				ch->flags &= ~kRestart;
				ch->orderPos = ch->orderStart;
				ch->position = 0;
				readOrder = true;
				continue;
			}

			Channel *owner = ch->parent;
			if (owner->flags & kEffectActive) {
				owner->instrument = 0xFF;
				if (ch->flags & 0x200) {
					owner->flags |= 0x100;
					owner->volume = 0x3F;
				}
			}
			owner->flags &= ~kEffectActive;
			ch->flags |= kStopped;
			_outVolume = 0x3F;
			return;
		}

		++ch->orderPos;
		++ch->position;
		ch->patternPos = _songBase + readSongWord(_patternTable + 2 * order);
	}

output:
	byte volume = ch->volume;
	if ((int8)volume < (int8)_masterVolume)
		volume = _masterVolume;
	volume += ch->volumeOffset;
	if ((int8)volume > 0x3F)
		volume = 0x3F;
	_outVolume = volume;

	if (ch->freq == 0x159)
		return; // Rest

	uint16 freq = envelopeStep(&ch->env, ch->freq & 0x3FF);
	_outFreq = freq | (ch->freq & 0x1C00);
}

/**
 * @brief Apply the pitch envelope to an F-number and advance it
 */
uint16 Sound::envelopeStep(Envelope *env, uint16 freq) {
	int32 step = env->dataPos + env->step;
	if (env->flags & 1)
		env->offset += (int8)readSong(step + 1);
	env->flags &= ~1;

	int16 shifted = (int16)(freq + env->offset);
	int32 result = shifted - env->base;
	freq = (result < -32768 || result > 32767) ? 0 : (uint16)result;

	if (env->flags & 4)
		return freq;

	if (++env->counter != readSong(step + 2))
		return freq;

	env->counter = 0;
	if (++env->repeat == readSong(step)) {
		env->repeat = 0;
		byte next = env->step + 3;
		if (next == 12) {
			if (!env->flags) {
				env->flags |= 4; // Finished
				return freq;
			}
			env->repeat = 0;
			env->base += env->loopDelta;
			next = 3;
		}
		env->step = next;
	}
	env->flags |= 1;
	return freq;
}

/**
 * @brief Load an instrument (12 bytes) into the registers of a hardware channel
 */
void Sound::loadInstrument(Channel *ch, int hwChannel, byte instrument) {
	int32 data = _instrumentTable + 12 * instrument;
	const byte *ops = channelOperators();

	if (hwChannel <= 8) {
		ch->carrierOnly = 1;
		byte connection = readSong(data + 1);
		if (connection & 1)
			ch->carrierOnly = 0;
		_shadow[0xC0 + hwChannel] = connection;
	}

	byte op = kOperatorOffsets[ops[2 * hwChannel]];
	_shadow[0x20 + op] = readSong(data + 2);
	_shadow[0x40 + op] = readSong(data + 3);
	_shadow[0x60 + op] = readSong(data + 4);
	_shadow[0x80 + op] = readSong(data + 5);
	_shadow[0xE0 + op] = readSong(data + 6);

	if (_channelCount != 9 && hwChannel > 6)
		return; // Single operator drums

	op = kOperatorOffsets[ops[2 * hwChannel + 1]];
	_shadow[0x20 + op] = readSong(data + 7);
	_shadow[0x40 + op] = (_shadow[0x40 + op] & 0x3F) | (readSong(data + 8) & 0xC0);
	_shadow[0x60 + op] = readSong(data + 9);
	_shadow[0x80 + op] = readSong(data + 10);
	_shadow[0xE0 + op] = readSong(data + 11);
}

} // End of namespace Castlx
