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
#include "audio/mididrv.h"
#include "audio/midiparser.h"
#include "audio/midiplayer.h"
#include "audio/mixer.h"
#include "audio/decoders/aiff.h"
#include "audio/decoders/raw.h"
#include "audio/decoders/wave.h"
#include "audio/decoders/wave_types.h"
#include "common/file.h"
#include "common/memstream.h"
#include "awe/aifc_player.h"
#include "awe/detection.h"
#include "awe/sfx_player.h"
#include "awe/sound.h"

namespace Awe {

// Music files are played at half volume, like in rawgl
static const byte MUSIC_VOLUME = Audio::Mixer::kMaxChannelVolume / 2;

// The WAV files at higher rates are resampled versions of 9943 Hz sounds
static const int BASE_WAV_RATE = 9943;

/**
 * Plays the music modules of the DOS, Amiga and Atari versions
 */
class SfxMusicStream : public Audio::AudioStream {
private:
	SfxPlayer *_player;

public:
	explicit SfxMusicStream(SfxPlayer *player) : _player(player) {}

	bool isStereo() const override { return true; }
	int getRate() const override { return _player->_rate; }
	bool endOfData() const override { return false; }

	int readBuffer(int16 *buffer, const int numSamples) override {
		memset(buffer, 0, numSamples * sizeof(int16));
		_player->readSamples(buffer, numSamples);
		return numSamples;
	}
};

/**
 * Plays the music of the 3DO version, which always loops
 */
class AifcMusicStream : public Audio::AudioStream {
private:
	AifcPlayer _player;
	int _rate;

public:
	explicit AifcMusicStream(int rate) : _rate(rate) {}

	bool open(const char *path, uint32 offset) {
		return _player.play(_rate, path, offset);
	}

	bool isStereo() const override { return true; }
	int getRate() const override { return _rate; }
	bool endOfData() const override { return false; }

	int readBuffer(int16 *buffer, const int numSamples) override {
		_player.readSamples(buffer, numSamples);
		return numSamples;
	}
};

/**
 * Plays the MIDI music of the Windows 3.1 version
 */
class MidiMusicPlayer : public Audio::MidiPlayer {
public:
	MidiMusicPlayer() {
		createDriver();

		if (_driver->open() == 0) {
			if (_nativeMT32)
				_driver->sendMT32Reset();
			else
				_driver->sendGMReset();

			_driver->setTimerCallback(this, &timerCallback);
		}
	}

	void play(const char *path, bool loop) {
		stop();

		Common::File f;
		if (!f.open(path)) {
			warning("Unable to open music '%s'", path);
			return;
		}

		Common::StackLock lock(_mutex);

		const uint32 size = f.size();
		_midiData = (byte *)malloc(size);
		if (!_midiData || f.read(_midiData, size) != size) {
			warning("Unable to read music '%s'", path);
			stop();
			return;
		}

		_parser = MidiParser::createParser_SMF();
		if (!_parser->loadMusic(_midiData, size)) {
			warning("Unable to play music '%s'", path);
			stop();
			return;
		}

		_parser->setTrack(0);
		_parser->setMidiDriver(this);
		_parser->setTimerRate(_driver->getBaseTempo());

		syncVolume();
		_isLooping = loop;
		_isPlaying = true;
	}

	void setPaused(bool paused) {
		Common::StackLock lock(_mutex);

		// Nothing to do if the music has already ended
		if (!_parser)
			return;

		if (paused)
			pause();
		else
			resume();
	}

protected:
	void sendToChannel(byte channel, uint32 b) override {
		const bool isNew = !_channelsTable[channel];
		if (isNew) {
			_channelsTable[channel] = (channel == 9) ? _driver->getPercussionChannel() : _driver->allocateChannel();
		}
		if (_channelsTable[channel]) {
			if (isNew)
				_channelsTable[channel]->volume(_channelsVolume[channel] * _masterVolume / 255);
			_channelsTable[channel]->send(b);
		}
	}
};

Sound::Sound(Audio::Mixer *mixer) : _mixer(mixer) {
}

Sound::~Sound() {
	stopAll();
	delete _midi;
}

void Sound::playMusicStream(Audio::AudioStream *stream, byte volume) {
	_mixer->stopHandle(_musicHandle);
	_mixer->playStream(Audio::Mixer::kMusicSoundType, &_musicHandle, stream, -1, volume);
}

void Sound::playMusic(const char *path, bool loop) {
	debugC(kDebugSound, "Sound::playMusic(%s, %d)", path, loop);
	stopMusic();

	Common::Path musicPath(path);
	if (musicPath.baseName().hasSuffixIgnoreCase(".mid")) {
		if (!_midi)
			_midi = new MidiMusicPlayer();
		_midi->play(path, loop);
		return;
	}

	musicPath.removeExtension();
	Audio::SeekableAudioStream *stream = Audio::SeekableAudioStream::openStreamFile(musicPath);
	if (!stream) {
		warning("Unable to play music '%s'", path);
		return;
	}

	playMusicStream(Audio::makeLoopingAudioStream(stream, loop ? 0 : 1), MUSIC_VOLUME);
}

void Sound::playSfxMusic() {
	// Stop the previous music first, since the player is shared
	_mixer->stopHandle(_musicHandle);
	_sfx->play(_mixer->getOutputRate());
	playMusicStream(new SfxMusicStream(_sfx));
}

void Sound::playAifcMusic(const char *path, uint32 offset) {
	debugC(kDebugSound, "Sound::playAifcMusic(%s)", path);
	stopMusic();

	AifcMusicStream *stream = new AifcMusicStream(_mixer->getOutputRate());
	if (!stream->open(path, offset)) {
		warning("Unable to play music '%s'", path);
		delete stream;
		return;
	}

	playMusicStream(stream);
}

void Sound::stopMusic() {
	_mixer->stopHandle(_musicHandle);
	if (_midi)
		_midi->stop();
}

void Sound::stopAll() {
	stopMusic();
	for (int i = 0; i < MAX_CHANNELS; ++i)
		stopSound(i);
	_preloads.clear();
}

void Sound::playMenuSound(const char *path) {
	Audio::SeekableAudioStream *stream = Audio::SeekableAudioStream::openStreamFile(path);
	if (stream) {
		_mixer->stopHandle(_menuHandle);
		_mixer->playStream(Audio::Mixer::kSFXSoundType, &_menuHandle, stream);
	}
}

void Sound::pauseGameSounds(bool pause) {
	_mixer->pauseHandle(_musicHandle, pause);
	for (int i = 0; i < MAX_CHANNELS; ++i)
		_mixer->pauseHandle(_channels[i], pause);
	pauseMidi(pause);
}

void Sound::pauseMidi(bool pause) {
	if (_midi)
		_midi->setPaused(pause);
}

void Sound::syncMidiVolume() {
	// Paused music gets the new volume when it's resumed
	if (_midi && _midi->isPlaying())
		_midi->syncVolume();
}

void Sound::playSoundStream(byte channel, Audio::AudioStream *stream, byte volume) {
	stopSound(channel);
	_mixer->playStream(Audio::Mixer::kSFXSoundType, &_channels[channel], stream, -1,
		MIN<int>(volume * Audio::Mixer::kMaxChannelVolume / 63, Audio::Mixer::kMaxChannelVolume));
}

void Sound::playSoundRaw(byte channel, const byte *data, uint32 size, int freq, byte volume) {
	// Empty sounds still stop the current one, which may be looping
	if (size <= 8) {
		stopSound(channel);
		return;
	}

	// The first part of the sound is played once, followed by an optional looping part
	const uint32 introSize = READ_BE_UINT16(data) * 2;
	const uint32 loopSize = READ_BE_UINT16(data + 2) * 2;
	const uint32 totalSize = MIN<uint32>(introSize + loopSize, size - 8);
	if (totalSize == 0) {
		stopSound(channel);
		return;
	}

	Audio::SeekableAudioStream *stream = Audio::makeRawStream(data + 8, totalSize, freq, 0, DisposeAfterUse::NO);
	if (loopSize != 0 && introSize < totalSize) {
		playSoundStream(channel, new Audio::SubLoopingAudioStream(stream, 0,
			Audio::Timestamp(0, introSize, freq), Audio::Timestamp(0, totalSize, freq)), volume);
	} else {
		playSoundStream(channel, stream, volume);
	}
}

void Sound::playSoundWav(byte channel, const byte *data, uint32 size, int freq, byte volume, bool loop) {
	Common::MemoryReadStream wav(data, size);
	int dataSize, rate;
	byte flags;
	uint16 type;
	if (!Audio::loadWAVFromStream(wav, dataSize, rate, flags, &type) || type != Audio::kWaveFormatPCM) {
		warning("Unsupported WAV sound");
		return;
	}

	// Ignore incomplete samples at the end
	const uint32 sampleSize = ((flags & Audio::FLAG_16BITS) ? 2 : 1) * ((flags & Audio::FLAG_STEREO) ? 2 : 1);
	const uint32 pos = wav.pos();
	uint32 pcmSize = MIN<uint32>(dataSize, size - pos);
	pcmSize -= pcmSize % sampleSize;
	if (pcmSize == 0) {
		stopSound(channel);
		return;
	}

	if (rate == 22050 || rate == 44100 || rate == 48000)
		freq = (int)(freq * ((float)rate / BASE_WAV_RATE));

	Audio::SeekableAudioStream *stream = Audio::makeRawStream(data + pos, pcmSize, freq, flags, DisposeAfterUse::NO);
	playSoundStream(channel, Audio::makeLoopingAudioStream(stream, loop ? 0 : 1), volume);
}

void Sound::preloadSoundAiff(byte num, const byte *data) {
	_preloads[num] = data;
}

void Sound::playSoundAiff(byte channel, byte num, byte volume) {
	if (!_preloads.contains(num)) {
		warning("AIFF sound %d is not preloaded", num);
		return;
	}

	const byte *data = _preloads[num];
	Audio::AudioStream *stream = Audio::makeAIFFStream(
		new Common::MemoryReadStream(data, READ_BE_UINT32(data + 4) + 8), DisposeAfterUse::YES);
	if (stream)
		playSoundStream(channel, stream, volume);
}

void Sound::stopSound(byte channel) {
	assert(channel < MAX_CHANNELS);
	_mixer->stopHandle(_channels[channel]);
}

} // namespace Awe
