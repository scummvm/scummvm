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

#include "audio/audiostream.h"
#include "audio/decoders/mp3.h"
#include "audio/decoders/wave.h"
#include "common/debug.h"
#include "common/ptr.h"
#include "common/substream.h"
#include "hollywood/debug.h"
#include "hollywood/tnbt/audio.h"

namespace Hollywood {
namespace NextBigThing {

static const uint kEntrySize = 49;

// How loud a sound is on one of the speakers, that gets this part of its volume.
static float speakerLevel(float part) {
	return part > 0.5f ? 0.6f + 0.4f * part : 1.6f * part;
}

// The channel finds the two levels again from the position of the sound. Return the loudest one.
static byte placeSound(float volume, float side, Common::Point &position) {
	const float left = speakerLevel(volume * (1 - side)), right = speakerLevel(volume * side), loudest = MAX(left, right);
	const float angle = loudest > 0 ? (right * right / (left * left + right * right) - 0.5f) * M_PI : 0;
	position = Common::Point(1000 * sinf(angle), 1000 * cosf(angle));
	return loudest * Audio::Mixer::kMaxChannelVolume;
}

// Some tones are louder than the others.
struct ToneFilter {
	float input[3], output[2];
	// The last two samples of each channel.
	float last[2][2] = {};

	int16 apply(float sample, bool right);
};

int16 ToneFilter::apply(float sample, bool right) {
	float (&before)[2] = last[right];
	const float now = sample - before[0] * output[0] - before[1] * output[1];
	const float result = now * input[0] + before[0] * input[1] + before[1] * input[2];
	before[1] = before[0];
	before[0] = now;
	return CLIP<float>(result, -32768, 32767);
}

// The robots have a voice of metal: a ring modulator, and a filter that makes the tones around 1000 Hz louder.
class RobotVoice : public Audio::AudioStream {
public:
	explicit RobotVoice(Audio::AudioStream *voice);

	int readBuffer(int16 *buffer, const int numSamples) override;
	bool isStereo() const override { return _voice->isStereo(); }
	int getRate() const override { return _voice->getRate(); }
	bool endOfData() const override { return _voice->endOfData(); }
	bool endOfStream() const override { return _voice->endOfStream(); }

private:
	Common::ScopedPtr<Audio::AudioStream> _voice;
	ToneFilter _filter;
	float _phase = 0;
	bool _right = false;
};

RobotVoice::RobotVoice(Audio::AudioStream *voice) : _voice(voice) {
	const float kCenter = 1000, kBoost = 0.606f;
	const float scale = getRate() / (M_PI * kCenter), square = scale * scale;
	const float louder = (3 + kBoost) * scale, softer = (3 - kBoost) * scale, total = 1 + softer + square;
	_filter.input[0] = (1 + louder + square) / total;
	_filter.input[1] = _filter.output[0] = 2 * (1 - square) / total;
	_filter.input[2] = (1 - louder + square) / total;
	_filter.output[1] = (1 - softer + square) / total;
}

int RobotVoice::readBuffer(int16 *buffer, const int numSamples) {
	const float kFrequency = 1500, kMix = 0.3f;
	const int count = _voice->readBuffer(buffer, numSamples);
	for (int i = 0; i < count; ++i) {
		buffer[i] = _filter.apply(buffer[i] * (1 - kMix + kMix * sinf(2 * M_PI * _phase)), _right);
		_right = isStereo() && !_right;
		if (!_right)
			_phase = fmodf(_phase + kFrequency / getRate(), 1);
	}
	return count;
}

// The voice of a record: it has only the tones from 750 to 3250 Hz.
class RecordedVoice : public Audio::AudioStream {
public:
	explicit RecordedVoice(Audio::AudioStream *voice);

	int readBuffer(int16 *buffer, const int numSamples) override;
	bool isStereo() const override { return _voice->isStereo(); }
	int getRate() const override { return _voice->getRate(); }
	bool endOfData() const override { return _voice->endOfData(); }
	bool endOfStream() const override { return _voice->endOfStream(); }

private:
	Common::ScopedPtr<Audio::AudioStream> _voice;
	ToneFilter _filter;
	bool _right = false;
};

RecordedVoice::RecordedVoice(Audio::AudioStream *voice) : _voice(voice) {
	const float kCenter = 2000, kWidth = 2500;
	const float scale = 1 / tanf(M_PI * kWidth / getRate()), total = 1 + scale;
	_filter.input[0] = 1 / total;
	_filter.input[1] = 0;
	_filter.input[2] = -1 / total;
	_filter.output[0] = -2 * scale * cosf(2 * M_PI * kCenter / getRate()) / total;
	_filter.output[1] = (scale - 1) / total;
}

int RecordedVoice::readBuffer(int16 *buffer, const int numSamples) {
	const int count = _voice->readBuffer(buffer, numSamples);
	for (int i = 0; i < count; ++i) {
		buffer[i] = _filter.apply(buffer[i], _right);
		_right = isStereo() && !_right;
	}
	return count;
}

// What is behind a wall: only the lower tones get out.
class MuffledSound : public Audio::AudioStream {
public:
	explicit MuffledSound(Audio::AudioStream *sound) : _sound(sound) {}

	int readBuffer(int16 *buffer, const int numSamples) override;
	bool isStereo() const override { return _sound->isStereo(); }
	int getRate() const override { return _sound->getRate(); }
	bool endOfData() const override { return _sound->endOfData(); }
	bool endOfStream() const override { return _sound->endOfStream(); }

private:
	Common::ScopedPtr<Audio::AudioStream> _sound;
	float _last[2] = {};
	bool _right = false;
};

int MuffledSound::readBuffer(int16 *buffer, const int numSamples) {
	const float kHighest = 2200, weight = 1 - expf(-2 * M_PI * kHighest / getRate());
	const int count = _sound->readBuffer(buffer, numSamples);
	for (int i = 0; i < count; ++i) {
		float &last = _last[_right];
		last += (buffer[i] - last) * weight;
		buffer[i] = last;
		_right = isStereo() && !_right;
	}
	return count;
}

void FadingSound::update() {
	Common::Point position;
	const byte volume = placeSound(_level * _loudness, _side, position);
	setPosition(position, volume);
}

void FadingSound::set(float level, float side) {
	_level = _target = level;
	_side = side;
	_ends = false;
	update();
}

void FadingSound::setSide(float side) {
	_side = side;
	update();
}

void FadingSound::fade(float from, float to, uint duration) {
	_level = from;
	_target = to;
	_speed = (to - from) / duration;
	_ends = false;
	update();
}

void FadingSound::fadeOut(uint duration) {
	fadeTo(0, duration);
	_ends = true;
}

void FadingSound::advance(uint elapsed) {
	if (_level != _target) {
		const float level = _level + _speed * elapsed;
		_level = _speed > 0 ? MIN(level, _target) : MAX(level, _target);
		update();
	} else if (_ends) {
		stop();
		_ends = false;
	}
}

void Music::setPiece(uint sample, uint32 start, uint32 position) {
	_sample = sample;
	_start = start;
	_position = position;
	_silence = 0;
	_heard = false;
}

void Music::leave() {
	if (isPlaying()) {
		_position = position();
		fadeOut(kMusicFade);
	}
}

bool Music::isOver(uint elapsed, Common::RandomSource &random) {
	if (isPlaying()) {
		_heard = true;
		return false;
	}
	if (_heard) {
		_heard = false;
		_position = 0;
		// From one to two and a half minutes.
		_silence = (2 + random.getRandomNumber(3)) * 30000;
	}
	_silence -= MIN<uint32>(elapsed, _silence);
	return !_silence;
}

bool GameAudio::readEntry(Common::File &file, Entry &entry) {
	entry.offset = file.readUint32LE();
	entry.size = file.readUint32LE();
	entry.type = file.readByte();
	entry.name.clear();
	for (uint i = 0, end = false; i < 20; ++i) {
		const uint16 chr = file.readUint16LE();
		end |= !chr;
		if (!end)
			entry.name += (char)chr;
	}
	return !file.err() && !file.eos();
}

// The echo of a large room, as the original makes it: the lower tones go round in four delays, and two more mix them.
class EchoedSound : public Audio::AudioStream {
public:
	EchoedSound(Audio::AudioStream *sound, const GameAudio::Echo &echo, float level);

	int readBuffer(int16 *buffer, const int numSamples) override;
	bool isStereo() const override { return true; }
	int getRate() const override { return _sound->getRate(); }
	bool endOfData() const override { return _sound->endOfData() && _left <= 0; }
	bool endOfStream() const override { return _sound->endOfStream() && _left <= 0; }

private:
	enum { kRounds = 4, kDelays = 6 };

	struct Delay {
		Common::Array<float> samples;
		uint position = 0;
		float strength = 0;

		float &now() { return samples[position]; }
		void push(float sample);
	};

	void add(float sample, float (&echo)[2]);

	Common::ScopedPtr<Audio::AudioStream> _sound;
	Common::Array<int16> _input;
	Delay _start, _delays[kDelays];
	float _filter[3], _last[2] = {}, _lastLow[2] = {};
	const float _level;
	// How many samples the echo goes on when the sound is over.
	int _left;
};

EchoedSound::EchoedSound(Audio::AudioStream *sound, const GameAudio::Echo &echo, float level) :
		_sound(sound), _level(level), _left((echo.delay + echo.decay) * sound->getRate()) {
	static const float delays[kDelays] = {0.0297f, 0.0371f, 0.0411f, 0.0437f, 0.005f, 0.0017f};
	for (uint i = 0; i < kDelays; ++i) {
		_delays[i].samples.resize(delays[i] * getRate());
		// In the end it is a thousand times weaker.
		_delays[i].strength = i < kRounds ? powf(0.001f, delays[i] / echo.decay) : 0.7f;
	}
	_start.samples.resize(MAX<uint>(1, echo.delay * getRate()));
	const float width = 1 / tanf(echo.damping * M_PI / 8);
	_filter[0] = 1 / (1 + width * (width + M_SQRT2));
	_filter[1] = 2 * _filter[0] * (1 - width * width);
	_filter[2] = _filter[0] * (1 + width * (width - M_SQRT2));
}

void EchoedSound::Delay::push(float sample) {
	now() = sample;
	position = (position + 1) % samples.size();
}

void EchoedSound::add(float sample, float (&echo)[2]) {
	const float late = _start.now() * _filter[0];
	_start.push(sample);
	const float low = late + 2 * _last[0] + _last[1] - _lastLow[0] * _filter[1] - _lastLow[1] * _filter[2];
	_last[1] = _last[0];
	_last[0] = late;
	_lastLow[1] = _lastLow[0];
	_lastLow[0] = low;
	float sum = 0;
	for (uint i = 0; i < kRounds; ++i) {
		const float now = _delays[i].now();
		sum += now;
		_delays[i].push(now * _delays[i].strength + low);
	}
	Delay &first = _delays[kRounds], &second = _delays[kRounds + 1];
	const float before = first.now(), mixed = sum + before * first.strength, once = before - mixed * first.strength;
	first.push(mixed);
	// The two sides are a little different.
	const float now = second.now(), left = now * second.strength + 0.25f * once, right = now * second.strength + 0.15f * once;
	echo[0] = now - left * second.strength;
	echo[1] = now - right * second.strength;
	second.push(left);
}

int EchoedSound::readBuffer(int16 *buffer, const int numSamples) {
	const int channels = _sound->isStereo() ? 2 : 1, wanted = numSamples / 2;
	_input.resize(wanted * channels);
	const int count = _sound->endOfData() ? 0 : MAX(0, _sound->readBuffer(_input.data(), wanted * channels)) / channels;
	const bool over = _sound->endOfData();
	int i = 0;
	for (; i < wanted && (i < count || (over && _left > 0)); ++i) {
		float sound[2] = {}, echo[2];
		if (i < count) {
			sound[0] = _input[i * channels];
			sound[1] = _input[(i + 1) * channels - 1];
		} else {
			--_left;
		}
		add((sound[0] + sound[1]) / 2, echo);
		for (uint side = 0; side < 2; ++side)
			*buffer++ = CLIP<float>(sound[side] + echo[side] * _level, -32768, 32767);
	}
	return i * 2;
}

static Common::Path voiceArchive(uint chapter) {
	return Common::Path(Common::String::format("DATAA%u.000", chapter));
}

bool GameAudio::loadVoices(uint chapter) {
	_voices.clear();
	const uint chapters[] = {0, chapter};
	for (uint number : chapters) {
		Common::File file;
		if (!file.open(voiceArchive(number)))
			return false;
		const uint32 count = file.readUint32LE();
		for (uint i = 0; i < count; ++i) {
			Entry entry;
			if (!readEntry(file, entry))
				return false;
			const Voice voice = {number, i};
			_voices[atoi(entry.name.c_str())] = voice;
		}
	}
	return true;
}

uint32 GameAudio::play(const Common::Path &archive, uint index, Audio::Mixer::SoundType type, SoundChannel &channel, float volume,
		float side, Mode mode, uint start) {
	channel.stop();
	Common::ScopedPtr<Common::File> file(new Common::File);
	Entry entry;
	if (!file->open(archive) || index >= file->readUint32LE() || !file->seek(4 + index * kEntrySize) || !readEntry(*file, entry) ||
			!entry.size || (uint64)entry.offset + entry.size > (uint64)file->size())
		return 0;
	Audio::SeekableAudioStream *sound = nullptr;
	Common::SeekableReadStream *stream = new Common::SeekableSubReadStream(file.release(), entry.offset, entry.offset + entry.size,
		DisposeAfterUse::YES);
	if (entry.type == 1) {
#ifdef USE_MAD
		sound = Audio::makeMP3Stream(stream, DisposeAfterUse::YES);
#else
		delete stream;
#endif
	} else {
		sound = Audio::makeWAVStream(stream, DisposeAfterUse::YES);
	}
	if (!sound)
		return 0;
	const uint32 duration = sound->getLength().msecs();
	if (start)
		sound->seek(Audio::Timestamp(start % MAX<uint32>(duration, 1)));
	Common::Point position;
	const byte level = placeSound(volume, side, position);
	Audio::AudioStream *playback = sound;
	if (mode == kLoop)
		playback = new Audio::LoopingAudioStream(sound, 0);
	else if (mode == kRobotVoice)
		playback = new RobotVoice(sound);
	else if (mode == kMuffled)
		playback = new MuffledSound(sound);
	else if (mode == kRecorded)
		playback = new RecordedVoice(sound);
	if (_echo && (mode == kStep || (type == Audio::Mixer::kSpeechSoundType && mode != kNarration)))
		playback = new EchoedSound(playback, *_echo, _distant ? 0.35f : 0.2f);
	channel.play(_mixer, type, playback, level, &position, 0, 1, SoundChannel::kStereoPan);
	debugC(2, kDebugResources, "The Next BIG Thing: sound %u of %s, %u ms, volume %.2f, side %.2f", index, archive.toString().c_str(),
		duration, volume, side);
	return duration;
}

void GameAudio::playLine(uint position, uint32 id, Mode mode, float side) {
	_mouth.clear();
	if (_lipSync.seek(position * 8)) {
		const uint32 offset = _lipSync.readUint32LE(), count = _lipSync.readUint32LE();
		if (count && (uint64)offset + count <= (uint64)_lipSync.size() && _lipSync.seek(offset)) {
			_mouth.resize(count);
			_lipSync.read(_mouth.data(), count);
		}
	}
	_channel = !_channel;
	_lineDuration = playVoice(id, _speech[_channel], mode, side);
}

void GameAudio::playOtherLine(uint32 id, Mode mode) {
	_lineDuration = MAX(_lineDuration, playVoice(id, _otherSpeech, mode));
}

uint32 GameAudio::playVoice(uint32 id, SoundChannel &channel, Mode mode, float side) {
	if (!_voices.contains(id))
		return 0;
	const Voice &voice = _voices[id];
	return play(voiceArchive(voice.chapter), voice.index, Audio::Mixer::kSpeechSoundType, channel, 1, side, mode);
}

void GameAudio::stopSpeech(bool finished) {
	if (finished && _echo)
		return;
	for (SoundChannel &speech : _speech)
		speech.stop();
	_otherSpeech.stop();
}

byte GameAudio::mouth(uint32 elapsed) const {
	const uint i = elapsed / kMouthTime;
	return i < _mouth.size() && _mouth[i] <= 16 ? _mouth[i] : 0;
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
