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

#ifndef CBLOOD_SOUND_STREAM_H
#define CBLOOD_SOUND_STREAM_H

#include "audio/audiostream.h"
#include "audio/mixer.h"
#include "common/array.h"
#include "common/mutex.h"

namespace Audio {
class EmulatedChip;
}

namespace YM2149 {
class YM2149;
}

namespace CBlood {

class Resources;
struct AudioCommand;

struct AlienWord {
	uint32 first, second;
	byte directions;

	bool decode(const Resources &resources, byte token);
};

class SoundStream : public Audio::AudioStream {
public:
	SoundStream(Resources &resources, YM2149::YM2149 &ym, Audio::Mixer &mixer);

	void startTitleMusic();
	void startSpeech(uint32 phrase);
	void startFlightCollision();
	void setFlightCrash();
	void resetFlightPsg();
	bool setFlightIdle();
	void writeFlightPsg(const byte *pairs);
	void startAlienWord(const AlienWord &word, byte timerData);
	bool isPlaying();
	void stop();

	int readBuffer(int16 *buffer, const int numSamples) override;

	Audio::Mixer::SoundType mixerType() const {
		return _flightPsg ? Audio::Mixer::kPlainSoundType : _type;
	}

	bool isStereo() const override {
		return false;
	}

	int getRate() const override {
		return _flightPsg ? _flightRate : kSampleRate;
	}

	bool endOfData() const override {
		Common::StackLock lock(_mutex);
		return !_enabled && !(_psgRunning && _ymStream);
	}

	bool endOfStream() const override {
		return false;
	}

private:
	static const int kSampleRate = 44100;
	static const int kPsgRegisters = 14;
	static const int kChipTickHz = 50;
	static const int kMfpClockHz = 2457600;

	void renderPsg(int16 *buffer, int count);
	void writePsg(uint8 reg, uint8 value);
	void writeSample(uint8 reg, uint8 value);
	void writeInitSequence(uint32 address);
	void startStream(uint32 phrase, Audio::Mixer::SoundType type);
	void timerStep();
	AudioCommand nextCommand();
	void startSegment(AudioCommand cmd);
	void endSequence();
	double timerFrequency() const;
	int16 currentSample() const;

	const Resources &_resources;
	YM2149::YM2149 &_ym;
	Audio::Mixer &_mixer;
	Audio::Mixer::SoundType _type = Audio::Mixer::kMusicSoundType;
	Audio::EmulatedChip *const _ymStream;
	const int _flightRate;
	bool _flightPsg = false;
	bool _psgRunning = false;

	uint32 _controlPtr;
	uint32 _controlStart, _segmentTable;
	mutable Common::Mutex _mutex;
	uint32 _activePtr;
	uint32 _endPtr;
	bool _byteModeForward;
	bool _loop;
	bool _enabled;
	bool _syllableMode;
	uint16 _syllableWords[4];
	uint32 _syllableStarts[2];

	struct DelayFrame {
		int count;
		uint32 returnPtr;
	};

	Common::Array<DelayFrame> _delayStack;
	int _oneShotDelay;

	uint8 _timerData;
	double _samplesUntilTimerStep;
	uint8 _regs[16];
};

} // namespace CBlood

#endif
