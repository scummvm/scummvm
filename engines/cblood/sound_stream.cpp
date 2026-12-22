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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "audio/ym2149.h"
#include "cblood/atari_layout.h"
#include "cblood/resources.h"
#include "cblood/sound_stream.h"
#include "common/util.h"

namespace CBlood {

static const double kYmVolume[16] = {
	0.0000, 0.0046, 0.0068, 0.0102,
	0.0154, 0.0230, 0.0347, 0.0518,
	0.0782, 0.1166, 0.1758, 0.2625,
	0.3955, 0.5909, 0.8913, 1.0000
};

static const uint kSyllableLength = 1024;
static const uint kSyllableStride = 1437;

static const byte kMusicTimer = 0x6e;
static const byte kMinVoiceTimer = 32;
static const byte kDefaultVoiceTimer = 50;
static const uint kSegmentBytes = 2 * sizeof(uint32);

struct AudioCommand {
	enum Kind {
		kTimer,
		kSegment,
		kEnd,
		kWait,
		kRepeat
	};

	uint16 word;

	Kind kind() const {
		if (word >= 0xff00)
			return kSegment;
		if (word & 0x8000)
			return kTimer;
		if (!count())
			return kEnd;
		return (word & 1) ? kWait : kRepeat;
	}

	uint16 count() const { return word >> 1; }
	byte timer() const { return (byte)word; }
	bool reversed() const { return (word & 1) != 0; }
	int16 offset() const { return (int16)(word & ~1); }

	static uint16 voiceTimer(byte rate) {
		return 0x8000 | (rate < kMinVoiceTimer ? kDefaultVoiceTimer : rate);
	}

	static uint16 syllable(uint index, byte directions) {
		const uint32 entry = Atari::kSyllableSegments + index * kSegmentBytes;
		return (uint16)(Atari::kSpeechSegments - entry) | ((directions >> index) & 1);
	}
};

SoundStream::SoundStream(Resources &resources, YM2149::YM2149 &ym, Audio::Mixer &mixer)
	: _resources(resources),
	  _ym(ym),
	  _mixer(mixer),
	  _ymStream(dynamic_cast<Audio::EmulatedChip *>(&ym)),
	  _flightRate(_ymStream ? _ymStream->getRate() : kSampleRate),
	  _controlPtr(Atari::kMusicStart),
	  _controlStart(Atari::kMusicStart),
	  _segmentTable(Atari::kMusicSegments),
	  _activePtr(0),
	  _endPtr(0),
	  _byteModeForward(true),
	  _loop(true),
	  _enabled(false),
	  _syllableMode(false),
	  _oneShotDelay(-1),
	  _timerData(kMusicTimer),
	  _samplesUntilTimerStep(0.0) {
	memset(_regs, 0, sizeof(_regs));
	if (_ymStream)
		_ymStream->setCallbackFrequency(kChipTickHz);
}

void SoundStream::startTitleMusic() {
	Common::StackLock lock(_mutex);
	if (_flightPsg) {
		_ym.reset();
		_flightPsg = false;
		_psgRunning = false;
	}

	_syllableMode = false;
	_type = Audio::Mixer::kMusicSoundType;
	_controlStart = Atari::kMusicStart;
	_segmentTable = Atari::kMusicSegments;
	_controlPtr = Atari::kMusicStart;
	_activePtr = 0;
	_endPtr = 0;
	_byteModeForward = true;
	_loop = true;
	_enabled = true;

	_delayStack.clear();
	_oneShotDelay = -1;
	_timerData = kMusicTimer;

	memset(_regs, 0, sizeof(_regs));
	writeInitSequence(Atari::kInitSequence);
	_samplesUntilTimerStep = (double)getRate() / timerFrequency();
}

void SoundStream::stop() {
	Common::StackLock lock(_mutex);
	_enabled = false;
}

void SoundStream::startSpeech(uint32 phrase) {
	Common::StackLock lock(_mutex);
	const bool isEffect = phrase == Atari::kHyperspaceArrival;
	startStream(phrase, isEffect ? Audio::Mixer::kSFXSoundType : Audio::Mixer::kSpeechSoundType);
	writeInitSequence(Atari::kInitSequence);
}

void SoundStream::startFlightCollision() {
	Common::StackLock lock(_mutex);
	writeInitSequence(Atari::kCrashPsg);
	startStream(Atari::kCollision, Audio::Mixer::kSFXSoundType);
}

void SoundStream::setFlightCrash() {
	Common::StackLock lock(_mutex);
	writeInitSequence(Atari::kCrashPsg);
}

void SoundStream::resetFlightPsg() {
	Common::StackLock lock(_mutex);
	_psgRunning = false;
	writeInitSequence(Atari::kInitSequence);
}

bool SoundStream::setFlightIdle() {
	Common::StackLock lock(_mutex);
	_type = Audio::Mixer::kSFXSoundType;
	_psgRunning = true;
	const bool started = !_flightPsg;
	if (started) {
		_samplesUntilTimerStep *= (double)_flightRate / kSampleRate;
		_flightPsg = true;
		for (int reg = 0; reg < kPsgRegisters; ++reg)
			_ym.writeReg(reg, _regs[reg]);
	}

	writeInitSequence(Atari::kIdlePsg);
	return started;
}

void SoundStream::writeFlightPsg(const byte *pairs) {
	Common::StackLock lock(_mutex);

	for (int i = 0; i < 10; i += 2)
		writePsg(pairs[i], pairs[i + 1]);
}

void SoundStream::startStream(uint32 phrase, Audio::Mixer::SoundType type) {
	_type = type;
	_syllableMode = false;
	_controlStart = _controlPtr = phrase;
	_segmentTable = Atari::kSpeechSegments;
	_activePtr = _endPtr = 0;
	_byteModeForward = true;
	_loop = false;
	_enabled = _resources.hasSpeech();
	_delayStack.clear();
	_oneShotDelay = -1;
	_timerData = _resources.readU8(Atari::kSpeechTimer);
	_samplesUntilTimerStep = (double)getRate() / timerFrequency();
}

bool AlienWord::decode(const Resources &resources, byte token) {
	if (token < 2)
		return false;

	directions = (token - 2) & 3;
	const uint index = (token - 2) >> 2;
	first = Resources::kSpeechBase + index * kSyllableStride;
	second = Resources::kSpeechBase + ((~index) & 31) * kSyllableStride;

	return resources.hasSpeechRange(first, kSyllableLength) && resources.hasSpeechRange(second, kSyllableLength);
}

void SoundStream::startAlienWord(const AlienWord &word, byte timerData) {
	Common::StackLock lock(_mutex);
	startStream(Atari::kSyllableStream, Audio::Mixer::kSpeechSoundType);
	_syllableMode = true;
	_syllableWords[0] = AudioCommand::voiceTimer(timerData);
	_syllableWords[1] = AudioCommand::syllable(0, word.directions);
	_syllableWords[2] = AudioCommand::syllable(1, word.directions);
	_syllableWords[3] = 0;
	_syllableStarts[0] = word.first;
	_syllableStarts[1] = word.second;
	writeInitSequence(Atari::kInitSequence);
}

void SoundStream::renderPsg(int16 *buffer, int count) {
	const int maxBatch = MAX(1, _flightRate / kChipTickHz);

	while (count > 1) {
		const int batch = MIN(count - 1, maxBatch);
		_ymStream->readBuffer(buffer, batch);
		buffer += batch;
		count -= batch;
	}

	_ymStream->readBuffer(buffer, 1);
}

int SoundStream::readBuffer(int16 *buffer, const int numSamples) {
	Common::StackLock lock(_mutex);
	int i = 0;

	while (i < numSamples) {
		const int start = i;
		if (_enabled) {
			do {
				++i;
				_samplesUntilTimerStep -= 1.0;
			} while (i < numSamples && _samplesUntilTimerStep > 0.0);
		} else {
			i = numSamples;
		}

		if (_flightPsg && _ymStream) {
			renderPsg(buffer + start, i - start);
		} else {
			const int16 sample = _enabled ? currentSample() : 0;

			for (int j = start; j < i; ++j)
				buffer[j] = sample;
		}

		while (_samplesUntilTimerStep <= 0.0 && _enabled) {
			timerStep();
			_samplesUntilTimerStep += (double)getRate() / timerFrequency();
		}
	}

	// The same PSG channel switches between speech and flight without flushing buffered samples.
	if (_flightPsg) {
		const int volume = _mixer.isSoundTypeMuted(_type) ? 0 : _mixer.getVolumeForSoundType(_type);
		if (volume != Audio::Mixer::kMaxMixerVolume) {
			for (int j = 0; j < numSamples; ++j)
				buffer[j] = buffer[j] * volume / Audio::Mixer::kMaxMixerVolume;
		}
	}

	return numSamples;
}

bool SoundStream::isPlaying() {
	Common::StackLock lock(_mutex);
	return _enabled;
}

void SoundStream::writePsg(uint8 reg, uint8 value) {
	reg &= 0x0f;
	_regs[reg] = value;
	if (_flightPsg && reg < kPsgRegisters)
		_ym.writeReg(reg, value);
}

void SoundStream::writeSample(uint8 reg, uint8 value) {
	if (_ymStream)
		writePsg(reg, value);
	else
		_regs[reg & 0x0f] = value;
}

void SoundStream::writeInitSequence(uint32 address) {
	while (true) {
		const uint16 word = _resources.readU16(address);
		if (word & 0x8000)
			break;

		writePsg(word >> 8, word & 0xff);
		address += 2;
	}
}

void SoundStream::timerStep() {
	if (_oneShotDelay >= 0) {
		--_oneShotDelay;
		return;
	}

	if (_activePtr != _endPtr) {
		uint8 streamByte;
		if (_byteModeForward)
			streamByte = _resources.readU8(_activePtr++);
		else
			streamByte = _resources.readU8(--_activePtr);

		const uint32 pair = _resources.readU32(Atari::kPsgLevels + (streamByte & 0xfc));
		writeSample((byte)(pair >> 24), (byte)(pair >> 16));
		writeSample((byte)(pair >> 8), (byte)pair);
		return;
	}

	const AudioCommand cmd = nextCommand();
	switch (cmd.kind()) {
	case AudioCommand::kTimer:
		_timerData = cmd.timer();
		break;
	case AudioCommand::kSegment:
		startSegment(cmd);
		break;
	case AudioCommand::kEnd:
		endSequence();
		break;
	case AudioCommand::kWait:
		_oneShotDelay = cmd.count();
		break;
	case AudioCommand::kRepeat:
		_delayStack.push_back(DelayFrame{cmd.count() - 1, _controlPtr});
		break;
	}
}

AudioCommand SoundStream::nextCommand() {
	const uint32 address = _controlPtr;
	_controlPtr += sizeof(uint16);

	if (_syllableMode && address >= Atari::kSyllableStream &&
			address < Atari::kSyllableStream + sizeof(_syllableWords))
		return {_syllableWords[(address - Atari::kSyllableStream) / sizeof(uint16)]};

	return {_resources.readU16(address)};
}

void SoundStream::startSegment(AudioCommand cmd) {
	const uint32 entry = _segmentTable - cmd.offset();
	uint32 start, end;

	if (_syllableMode && (entry == Atari::kSyllableSegments || entry == Atari::kSyllableSegments + kSegmentBytes)) {
		start = _syllableStarts[(entry - Atari::kSyllableSegments) / kSegmentBytes];
		end = start + kSyllableLength;
	} else {
		start = _resources.readU32(entry);
		end = _resources.readU32(entry + sizeof(uint32));
	}

	_byteModeForward = !cmd.reversed();
	_activePtr = _byteModeForward ? start : end;
	_endPtr = _byteModeForward ? end : start;
}

void SoundStream::endSequence() {
	if (!_delayStack.empty()) {
		DelayFrame &frame = _delayStack.back();
		if (--frame.count >= 0)
			_controlPtr = frame.returnPtr;
		else
			_delayStack.pop_back();
		return;
	}

	if (_loop)
		_controlPtr = _controlStart;
	else
		_enabled = false;
}

double SoundStream::timerFrequency() const {
	const int kTimerDivisor = 4;
	const int data = _timerData ? _timerData : 256;

	return (double)kMfpClockHz / (kTimerDivisor * data);
}

int16 SoundStream::currentSample() const {
	enum {
		kVolumeA = 8,
		kVolumeB,
		kVolumeC
	};

	const double a = kYmVolume[_regs[kVolumeA] & 0x0f];
	const double b = kYmVolume[_regs[kVolumeB] & 0x0f];
	const double c = kYmVolume[_regs[kVolumeC] & 0x0f];
	const double sample = ((a + b + c) / 3.0 - 0.12) * 22000.0;

	return (int16)CLIP<int>((int)sample, -32768, 32767);
}

} // namespace CBlood
