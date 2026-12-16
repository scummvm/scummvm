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
#include "audio/decoders/raw.h"
#include "common/debug.h"
#include "common/file.h"
#include "common/random.h"
#include "common/substream.h"

#include "hollywood/debug.h"
#include "hollywood/runaway/runaway1/audio.h"
#include "hollywood/runaway/runaway1/engine.h"
#include "hollywood/runaway/runaway1/graphics.h"
#include "hollywood/runaway/runaway1/ios.h"

namespace Hollywood {

RunawayAudio::~RunawayAudio() {
	stopMusic();
	stopSpeech();
	stopEffect();
}

byte RunawayAudio::mixerVolume(byte volume, int base, int attenuation) const {
	// Retail 0x408120 / 0x4091e0: preserve the category balance at native
	// master volume 100. ScummVM applies the user's volume separately.
	// The museum demo fixes music at -15.4 dB and effects at -13 dB,
	// with the earlier Hollywood Monsters 25 dB percentage curve.
	const int range = _museum ? 2500 : 4000;
	if (_museum)
		base = base == kMusicVolumeBase ? 960 : 1200;
	return decibelsToMixerVolume(base * MIN<int>(volume, 100) / 100 - range + attenuation);
}

void RunawayAudio::setChapter(byte chapter) {
	assert(chapter >= 1 && chapter <= 6);
	if (_chapter == chapter)
		return;
	stopMusic();
	stopSpeech();
	stopEffect();
	_chapter = chapter;
}

static Audio::SeekableAudioStream *openPCSound(const char *archive, uint16 cue, uint tableCount,
		bool pairedTables, byte flags, uint rate) {
	const uint headerSize = tableCount * (pairedTables ? 8 : 4);
	Common::File *file = new Common::File();
	if (cue >= tableCount - (pairedTables ? 0 : 1) || !file->open(archive) || file->size() < headerSize) {
		warning("Runaway: cannot read %s cue %u", archive, cue);
		delete file;
		return nullptr;
	}
	file->seek(cue * 4);
	uint32 start = file->readUint32LE();
	uint32 size;
	if (pairedTables) {
		file->seek((tableCount + cue) * 4);
		size = file->readUint32LE();
		const uint16 readyCue = 248;
		if ((cue == readyCue || cue == readyCue + 1) && !strcmp(archive, "DATAACA0.000")) {
			// The English dub puts "Ready..." and "No need to put any more gunpowder on it."
			// in one recording. The following cue contains only 14 ms of silence.
			const uint32 combinedSize = 50231;
			file->seek((tableCount + readyCue) * 4);
			if (file->readUint32LE() == combinedSize && file->readUint32LE() == 228) {
				const uint32 readySize = 12800; // 800 ms, in the pause after "Ready...".
				file->seek(readyCue * 4);
				start = file->readUint32LE() + (cue == readyCue ? 0 : readySize);
				size = cue == readyCue ? readySize : combinedSize - readySize;
			}
		}
	} else {
		const uint32 end = file->readUint32LE();
		size = end > start ? end - start : 0;
	}
	const uint frameSize = ((flags & Audio::FLAG_16BITS) ? 2 : 1) * ((flags & Audio::FLAG_STEREO) ? 2 : 1);
	if (file->err() || start < headerSize || !size || start > file->size() ||
			size > file->size() - start || size % frameSize) {
		warning("Runaway: invalid %s cue %u range", archive, cue);
		delete file;
		return nullptr;
	}
	Common::SeekableReadStream *stream = new Common::SeekableSubReadStream(file, start, start + size, DisposeAfterUse::YES);
	Audio::SeekableAudioStream *pcm = Audio::makeRawStream(stream, rate, flags, DisposeAfterUse::YES);
	if (!pcm) {
		delete stream;
		return nullptr;
	}
	const uint32 duration = (uint64)size * 1000 / (rate * frameSize);
	debugC(1, kDebugResources, "Runaway audio: %s cue %u, %u Hz, %u-bit %s, %u ms, offset=%u size=%u",
		archive, cue, rate, (flags & Audio::FLAG_16BITS) ? 16 : 8,
		(flags & Audio::FLAG_STEREO) ? "stereo" : "mono", duration, start, size);
	return pcm;
}

uint32 RunawayAudio::play(const char *archive, uint16 cue, uint tableCount, bool pairedTables,
		byte flags, Audio::Mixer::SoundType type, SoundChannel &channel, byte volume, bool loop, uint rate, const Common::Point *position) {
	channel.stop();
	const RunawayIOSResources *ios = RunawayEngine::getIOSResources();
	Audio::SeekableAudioStream *pcm = ios ? ios->openSound(archive, cue, pairedTables) :
		openPCSound(archive, cue, tableCount, pairedTables, flags, rate);
	if (!pcm) {
		if (ios)
			warning("Runaway: cannot read iOS %s cue %u", archive, cue);
		return 0;
	}
	const uint32 duration = pcm->getLength().msecs();
	Audio::AudioStream *playback = loop ? Audio::makeLoopingAudioStream(pcm, 0) : pcm;
	// Retail 0x408120 sets DirectSound's rolloff to 0.0005, with a
	// minimum distance of 1. Positions and the listener share world units.
	channel.play(_mixer, type, playback, volume, _museum ? nullptr : position, _listenerX, 0.0005f);
	return duration;
}

void RunawayAudio::playIntroMusic(uint16 cue) {
	stopMusic();
	_musicVolumeBase = kMusicVolumeBase;
	// The Pendulo logo uses RESOURCE.002 cue 2 on native channel 7, which
	// has the same 16 kHz stereo PCM format as the room music channels.
	// Cue 4 accompanies the retail narrator's montage.
	play("RESOURCE.002", cue, 100, false, Audio::FLAG_16BITS | Audio::FLAG_LITTLE_ENDIAN | Audio::FLAG_STEREO,
		Audio::Mixer::kMusicSoundType, _music, mixerVolume(100, _musicVolumeBase), false, 16000);
}

uint32 RunawayAudio::playMusic(uint16 cue, bool loop, bool fullVolume) {
	if (_museum) {
		// The demo loops one track throughout the museum, including its films.
		cue = 11;
		loop = true;
		if (_musicCue == cue && musicPlaying())
			return 0;
	}
	return playChapterMusic(_museum ? 4 : _chapter, cue, loop, fullVolume);
}

uint32 RunawayAudio::playChapterMusic(byte chapter, uint16 cue, bool loop, bool fullVolume) {
	_musicCue = cue;
	_musicVolumeBase = fullVolume ? kSpeechVolumeBase : kMusicVolumeBase;
	_musicLooping = loop;
	_nextMusic = 0;
	// Retail/cabin PCM is 16 kHz; the old museum demo uses 22.05 kHz music.
	const Common::String archive = Common::String::format("RESOURCE.M%02u", chapter);
	return play(archive.c_str(), cue, 100, false, Audio::FLAG_16BITS | Audio::FLAG_LITTLE_ENDIAN | Audio::FLAG_STEREO,
		Audio::Mixer::kMusicSoundType, _music, mixerVolume(100, _musicVolumeBase), loop, _museum ? 22050 : 16000);
}

void RunawayAudio::updateBackgroundMusic(uint32 now, Common::RandomSource &random, byte firstCue, byte cueCount, byte volume, int repeatDelay) {
	assert(cueCount);
	if (musicPlaying()) {
		_nextMusic = 0;
		return;
	}
	if (!_nextMusic) {
		// The original leaves these pauses between background tracks.
		static const uint delays[] = {0, 60000, 30000, 15000};
		_nextMusic = now + (repeatDelay < 0 ? delays[random.getRandomNumber(ARRAYSIZE(delays) - 1)] : (uint)repeatDelay);
	}
	if ((int32)(now - _nextMusic) >= 0) {
		byte cue;
		do {
			cue = firstCue + random.getRandomNumber(cueCount - 1);
		} while (cueCount > 1 && cue == _musicCue);
		playMusic(cue, false);
		setMusicVolume(volume);
	}
}

void RunawayAudio::setMusicVolume(byte volume, int attenuation) {
	_music.setVolume(mixerVolume(volume, _musicVolumeBase, attenuation));
}

void RunawayAudio::pauseMusic(bool paused) {
	_music.pause(paused);
}

void RunawayAudio::setListenerPosition(int x) {
	_listenerX = x;
	_speech.setListenerPosition(x);
	for (uint i = 0; i < ARRAYSIZE(_footsteps); ++i) {
		_footsteps[i].setListenerPosition(x);
	}
	for (uint i = 0; i < ARRAYSIZE(_effects); ++i) {
		_effects[i].setListenerPosition(x);
	}
}

void RunawayAudio::playMusicEffect(uint16 cue, byte volume, byte channel, bool loop) {
	assert(channel < ARRAYSIZE(_effects));
	_effectVolumeBase[channel] = kAmbientVolumeBase;
	// Notes and some ambient effects are stereo samples in the music archive.
	const Common::String archive = Common::String::format("RESOURCE.M%02u", _chapter);
	play(archive.c_str(), cue, 100, false, Audio::FLAG_16BITS | Audio::FLAG_LITTLE_ENDIAN | Audio::FLAG_STEREO,
		Audio::Mixer::kSFXSoundType, _effects[channel], mixerVolume(volume, _effectVolumeBase[channel]), loop, 16000);
}

uint32 RunawayAudio::playSpeech(uint16 sample, bool global) {
	if (_museum)
		return 0; // The museum demo has subtitles only; RESOURCE.004 is not speech.
	// DATAACA archives have independent 6000-entry offset and length tables. Their global
	// sample IDs include stale offsets for other chapters, so never derive a
	// length by subtracting adjacent offsets as with the M/S archives.
	const Common::String archive = Common::String::format("DATAACA%u.000", global ? 0 : _chapter);
	// 0x4139b0 / 0x414110 place dialogue at the camera center when it starts,
	// two units in front of the listener, independently of the speaker.
	const Common::Point position(_listenerX, 2);
	return play(archive.c_str(), sample, 6000, true, Audio::FLAG_UNSIGNED,
		Audio::Mixer::kSpeechSoundType, _speech, Audio::Mixer::kMaxChannelVolume, false, 16000, &position);
}

uint32 RunawayAudio::playBackgroundSpeech(uint16 sample, byte channel, const Common::Point *position) {
	assert(channel < ARRAYSIZE(_effects));
	_effectVolumeBase[channel] = kSpeechVolumeBase;
	const Common::String archive = Common::String::format("DATAACA%u.000", _chapter);
	return play(archive.c_str(), sample, 6000, true, Audio::FLAG_UNSIGNED,
		Audio::Mixer::kSpeechSoundType, _effects[channel], Audio::Mixer::kMaxChannelVolume, false, 16000, position);
}

void RunawayAudio::setSpeechVolume(byte volume) {
	_speech.setVolume(mixerVolume(volume, kSpeechVolumeBase));
}

void RunawayAudio::playEffect(uint16 cue, byte volume, byte channel, bool loop) {
	playEffect(cue, volume, channel, loop, nullptr);
}

void RunawayAudio::playEffectAt(uint16 cue, Common::Point position, byte volume, byte channel, bool loop) {
	playEffect(cue, volume, channel, loop, &position);
}

void RunawayAudio::playEffect(uint16 cue, byte volume, byte channel, bool loop, const Common::Point *position) {
	assert(channel < ARRAYSIZE(_effects));
	_effectVolumeBase[channel] = kEffectVolumeBase;
	if (_museum) {
		// Translate the shared museum scripts' retail cues to the demo archive.
		if (cue == 58 || cue == 59)
			cue -= 55;
		else if (cue >= 18 && cue <= 27)
			cue -= 7;
		else if (cue != 1) // The inventory pickup effect has the same number.
			return;
	}
	// Museum effects use unsigned 8-bit PCM (native 0x43ae40).
	byte flags = Audio::FLAG_16BITS | Audio::FLAG_LITTLE_ENDIAN;
	if (_museum)
		flags = Audio::FLAG_UNSIGNED;
	const Common::String archive = Common::String::format("RESOURCE.S%02u", _museum ? 4 : _chapter);
	play(archive.c_str(), cue, 1000, false, flags,
		Audio::Mixer::kSFXSoundType, _effects[channel], _museum && !volume ? 0 : mixerVolume(volume, _effectVolumeBase[channel]),
		loop, _museum ? 11025 : 16000, position);
}

void RunawayAudio::playFootstep(byte surface, byte variant, byte volume, int x) {
	if (_museum)
		return;
	assert(surface >= 1 && surface <= 7 && variant < 2);
	// Retail 0x40a370 / cabin demo 0x407410 select one of two mono samples
	// per surface, starting at cue 21 in the shared music archive.
	// Each sample has its own playback buffer, so different steps can overlap.
	const uint footstep = (surface - 1) * 2 + variant;
	const Common::Point position(x, 200);
	play("RESOURCE.002", 21 + footstep, 100, false,
		Audio::FLAG_16BITS | Audio::FLAG_LITTLE_ENDIAN, Audio::Mixer::kSFXSoundType, _footsteps[footstep], mixerVolume(volume, kFootstepVolumeBase), false, 16000,
		x >= 0 ? &position : nullptr);
}

void RunawayAudio::stopMusic() {
	_music.stop();
	_musicCue = 0;
	_musicLooping = false;
	_nextMusic = 0;
}

void RunawayAudio::playPointer() {
	if (_museum)
		return;
	// Retail 0x40a490: RESOURCE.000 chunk 150, 16 kHz,
	// signed 16-bit mono. This short effect accompanies a cursor change.
	Common::Array<byte> data;
	if (!readRunawayGlobalChunk(150, data) || data.size() % 2)
		return;
	byte *samples = (byte *)malloc(data.size());
	if (!samples) {
		warning("Runaway demo: cannot allocate pointer sound buffer");
		return;
	}
	memcpy(samples, data.data(), data.size());
	_pointer.stop();
	_pointer.play(_mixer, Audio::Mixer::kSFXSoundType,
		Audio::makeRawStream(samples, data.size(), 16000, Audio::FLAG_16BITS | Audio::FLAG_LITTLE_ENDIAN), decibelsToMixerVolume(-3200));
}

void RunawayAudio::playInventoryIdle() {
	// The old museum demo calls cue 22, but ships no sample for it.
	if (_museum)
		return;
	// Chapter six omits the shared knock; chapter five has the same sample
	// as chapters one through four and is present on the same retail disc.
	const Common::String archive = Common::String::format("RESOURCE.S%02u", MIN<byte>(_chapter, 5));
	_effectVolumeBase[0] = kEffectVolumeBase;
	// Retail 0x411a10 uses the default sound position (512, 0, 600).
	const Common::Point position(512, 600);
	play(archive.c_str(), 5, 1000, false, Audio::FLAG_16BITS | Audio::FLAG_LITTLE_ENDIAN,
		Audio::Mixer::kSFXSoundType, _effects[0], mixerVolume(100, _effectVolumeBase[0]), false, 16000, &position);
}

void RunawayAudio::playMenuMusic() {
	if (_museum) {
		playMusic(11);
		return;
	}
	stopMusic();
	// Options volume preview and credits use shared music cue 1, channel 7.
	_musicVolumeBase = kMusicVolumeBase;
	play("RESOURCE.002", 1, 100, false, Audio::FLAG_16BITS | Audio::FLAG_LITTLE_ENDIAN | Audio::FLAG_STEREO,
		Audio::Mixer::kMusicSoundType, _music, mixerVolume(100, _musicVolumeBase), true, 16000);
}

bool RunawayAudio::playCreditsMusic() {
	// The iOS credits select the theme from chapter one, even during the finale.
	if (playChapterMusic(1, 17, false, false))
		return true;
	stopMusic();
	return false;
}

void RunawayAudio::playDemoSlideshowMusic() {
	assert(_museum);
	stopMusic();
	_musicVolumeBase = kMusicVolumeBase;
	play("RESOURCE.M04", 12, 100, false, Audio::FLAG_16BITS | Audio::FLAG_LITTLE_ENDIAN | Audio::FLAG_STEREO,
		Audio::Mixer::kMusicSoundType, _music, mixerVolume(100, _musicVolumeBase), true, 22050);
}

void RunawayAudio::stopSpeech() {
	_speech.stop();
}

void RunawayAudio::stopEffect() {
	_pointer.stop();
	for (uint i = 0; i < ARRAYSIZE(_footsteps); ++i) {
		_footsteps[i].stop();
	}
	for (uint i = 0; i < ARRAYSIZE(_effects); ++i)
		_effects[i].stop();
}

void RunawayAudio::stopEffect(byte channel) {
	assert(channel < ARRAYSIZE(_effects));
	_effects[channel].stop();
}

void RunawayAudio::pauseEffect(byte channel, bool paused) {
	assert(channel < ARRAYSIZE(_effects));
	_effects[channel].pause(paused);
}

void RunawayAudio::setEffectVolume(byte channel, byte volume) {
	assert(channel < ARRAYSIZE(_effects));
	_effects[channel].setVolume(mixerVolume(volume, _effectVolumeBase[channel]));
}

bool RunawayAudio::musicPlaying() const {
	return _music.isPlaying();
}

bool RunawayAudio::speechPlaying() const {
	return _speech.isPlaying();
}

bool RunawayAudio::effectPlaying(byte channel) const {
	assert(channel < ARRAYSIZE(_effects));
	return _effects[channel].isPlaying();
}

} // End of namespace Hollywood
