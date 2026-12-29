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
#include "common/ptr.h"
#include "common/substream.h"
#include "hollywood/debug.h"
#include "hollywood/runaway/runaway2/audio.h"
#include "hollywood/runaway/runaway2/scenes/scene.h"

namespace Hollywood {

Common::U32String decodeRunawayText(byte *record, uint size, byte key, Common::CodePage codePage) {
	byte previous = key;
	uint len = 0;
	for (; len < size; ++len) {
		const byte encoded = record[len];
		record[len] ^= previous;
		previous = encoded;
		if (!record[len])
			break;
	}
	return Common::U32String((const char *)record, len, codePage);
}

namespace Runaway2 {

bool RunawayAudio::load(uint lipRecordSize) {
	_lipRecordSize = lipRecordSize;
	if (!_text.open("RESOURCE.003") || !_lipSync.open("RESOURCE.004"))
		return false;
	const uint32 count = _text.readUint32LE();
	if (!count || count > 65535 || _text.size() != 4 + count * 405)
		return false;
	_ids.resize(count);
	for (uint i = 0; i < count; ++i)
		_ids[i] = _text.readUint32LE();
	return !_text.err();
}

int RunawayAudio::findLine(uint32 id) const {
	// The last digit numbers the fragments of a phrase. Some English lines
	// start at fragment 1, so match the first fragment present in the table.
	for (uint i = 0; i < _ids.size(); ++i) {
		if (_ids[i] / 10 == id / 10)
			return i;
	}
	return -1;
}

bool RunawayAudio::readLine(uint index, Common::U32String &subtitle) {
	byte record[401];
	if (index >= _ids.size() || !_text.seek(4 + _ids.size() * 4 + index * sizeof(record)) ||
			_text.read(record, sizeof(record)) != sizeof(record))
		return false;
	subtitle = decodeRunawayText(record, sizeof(record), index, _codePage);
	if (_ids[index] == 71280110) {
		// The Hungarian DVD left a translator's note before Brian's reply to Joshua.
		const Common::U32String note(U"Bevezet\u0151 2a vez | ");
		if (subtitle.find(note) == 0)
			subtitle.erase(0, note.size());
	}
	return true;
}

bool RunawayAudio::playLine(uint index, Common::U32String &subtitle) {
	if (!readLine(index, subtitle))
		return false;
	loadLipSync(index, _mouth, &_eyes);
	_lineDuration = playSpeech(index);
	return true;
}

void RunawayAudio::loadLipSync(uint index, Common::Array<byte> &mouth, Common::Array<byte> *eyes) {
	mouth.clear();
	if (eyes)
		eyes->clear();
	if (_lipSync.seek(_lipRecordSize * index)) {
		const uint32 offset = _lipSync.readUint32LE();
		const uint16 count = _lipSync.readUint16LE();
		const bool hasEyes = _lipSync.readByte() != 0;
		if (count && offset && (uint64)offset + count <= (uint64)_lipSync.size() && _lipSync.seek(offset)) {
			mouth.resize(count);
			if (_lipSync.read(mouth.data(), count) != count)
				mouth.clear();
			if (eyes && hasEyes && (uint64)offset + 2 * count <= (uint64)_lipSync.size()) {
				eyes->resize(count);
				if (_lipSync.read(eyes->data(), count) != count)
					eyes->clear();
			}
		}
	}
}

static byte lipSyncFrame(const Common::Array<byte> &track, uint32 elapsed) {
	const uint i = elapsed / 50;
	return i < track.size() ? track[i] : 0;
}

byte RunawayAudio::mouth(uint32 elapsed, bool background, byte maxFrame) const {
	const byte frame = lipSyncFrame(background ? _backgroundMouth : _mouth, elapsed);
	return frame <= maxFrame ? frame : 0;
}

byte RunawayAudio::faceFrame(uint32 elapsed, bool eyes) const {
	return lipSyncFrame(eyes ? _eyes : _mouth, elapsed);
}

uint32 RunawayAudio::play(const char *archive, uint index, Audio::Mixer::SoundType type, SoundChannel &channel, byte volume, bool loop, uint startMs,
		const Common::Point *position) {
	channel.stop();
	Common::ScopedPtr<Common::File> file(new Common::File);
	if (!file->open(Common::Path(archive)))
		return 0;
	const uint32 count = file->readUint32LE();
	if (index >= count || 4 + (uint64)count * 9 > (uint64)file->size() || !file->seek(4 + index * 9))
		return 0;
	const uint32 offset = file->readUint32LE(), size = file->readUint32LE();
	// Only 1 denotes MP3. The military camp WAVs in RESOURCE.S02 are marked 0xff.
	const bool compressed = file->readByte() == 1;
	// Unused entries can contain just an empty WAV header.
	if (size < 4 || (!compressed && size <= 44) || offset < 4 + count * 9 || (uint64)offset + size > (uint64)file->size())
		return 0;
	Audio::SeekableAudioStream *sound = nullptr;
	Common::SeekableReadStream *stream = new Common::SeekableSubReadStream(file.release(), offset, (uint64)offset + size, DisposeAfterUse::YES);
	if (compressed) {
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
	if (startMs == UINT32_MAX && duration >= 10)
		startMs = _random.getRandomNumber(duration / 10 - 1) * 10;
	if (startMs && startMs < duration)
		sound->seek(startMs);
	// A loop can start partway through a song and repeat from the beginning.
	Audio::AudioStream *playback = sound;
	if (loop)
		playback = new Audio::LoopingAudioStream(sound, 0, DisposeAfterUse::YES, false);
	channel.play(_mixer, type, playback, volume, position, 0, 1.0f, SoundChannel::kStereoPan);
	debugC(2, kDebugResources, "Runaway 2 audio: %s sample %u, %u ms, start %u, loop %d, volume %u",
		archive, index, duration, startMs, loop, volume);
	return duration;
}

uint32 RunawayAudio::playMenuSample(uint index, Audio::Mixer::SoundType type, SoundChannel &channel, byte volume, bool loop) {
	return play("RESOURCE.S00", index, type, channel, volume, loop);
}

Common::Point RunawayAudio::Effect::project(Common::Point listener, byte &level) const {
	// Miles uses world coordinates, with full volume out to 400 units.
	const int dx = x - listener.x, dy = y - listener.y;
	const float depth = sqrtf((float)dy * dy + (float)z * z);
	const float distance = sqrtf((float)dx * dx + depth * depth);
	level = distance >= 6400 ? 0 : (byte)(volume * 400 / MAX(400.0f, distance) + 0.5f);
	return Common::Point(dx, (int)depth);
}

void RunawayAudio::Effect::update(Common::Point listener) {
	if (channel.isPlaying()) {
		byte level;
		const Common::Point position = project(listener, level);
		channel.setPosition(position, level);
	}
}

void RunawayAudio::setListenerPosition(Common::Point listener) {
	if (listener == _listener)
		return;
	_listener = listener;
	for (Effect &effect : _effects)
		effect.update(listener);
	for (Effect &step : _footsteps)
		step.update(listener);
	for (Effect &vehicle : _traffic)
		vehicle.update(listener);
	_humming.update(listener);
	if (_speech.volume)
		_speech.update(listener);
	if (_backgroundSpeech.volume)
		_backgroundSpeech.update(listener);
}

uint32 RunawayAudio::playAt(Effect &effect, const char *archive, uint sample, int x, int y, int z, byte volume, Audio::Mixer::SoundType type) {
	effect.sample = sample;
	effect.x = x;
	effect.y = y;
	effect.z = z;
	effect.volume = volume;
	byte level;
	const Common::Point position = effect.project(_listener, level);
	return play(archive, sample, type, effect.channel, level, false, 0, &position);
}

uint32 RunawayAudio::playAt(uint sample, int x, int y, int z, byte volume) {
	for (Effect &effect : _effects) {
		if (!effect.channel.isPlaying())
			return playAt(effect, Common::String::format("RESOURCE.S%02u", _chapter).c_str(), sample, x, y, z, volume);
	}
	return 0;
}

void RunawayAudio::playFootstep(byte surface, int x, int y) {
	// The first ten sounds in the common bank belong to the interface.
	if (!surface || surface > 14)
		return;
	const int base = 10 + (surface - 1) * 4;
	int sample;
	do {
		sample = base + _random.getRandomNumber(3);
	} while (sample == _lastStep);
	_lastStep = sample;
	playFootstepSample(sample - 10, x, y);
}

void RunawayAudio::playFootstepSample(uint index, int x, int y) {
	assert(index < ARRAYSIZE(_footsteps));
	playAt(_footsteps[index], "RESOURCE.S00", index + 10, x, y, 100, 179);
}

void RunawayAudio::stopEffects() {
	for (Effect &effect : _effects)
		effect.channel.stop();
	for (Effect &step : _footsteps)
		step.channel.stop();
	for (Effect &vehicle : _traffic)
		vehicle.channel.stop();
	_interface.stop();
}

void RunawayAudio::ambience(uint channel, int sample, byte volume, uint startMs) {
	Ambience &ambient = _ambience[channel];
	if (sample < 0) {
		ambient.channel.stop();
	} else if (sample != ambient.sample || !ambient.channel.isPlaying()) {
		if (_room->id == kBeach && channel == 1)
			startMs = _random.getRandomNumber(121) * 80;
		ambient.start = startMs;
		ambient.duration = play(Common::String::format("RESOURCE.S%02u", _chapter).c_str(), sample,
				Audio::Mixer::kSFXSoundType, ambient.channel, volume, true, startMs);
	} else {
		ambient.channel.setVolume(volume);
	}
	ambient.sample = sample;
}

uint32 RunawayAudio::surfPosition() const {
	const Ambience &surf = _ambience[1];
	return surf.duration ? (surf.start + surf.channel.elapsed()) % surf.duration : 0;
}

void RunawayAudio::stopRoomSound() {
	stopEffects();
	_humming.channel.stop();
	_hummingFade = 0;
	for (Ambience &ambient : _ambience) {
		ambient.channel.stop();
		ambient.sample = -1;
	}
	for (Music &music : _music) {
		music.channel.stop();
		music.first = music.track = -1;
		music.count = music.delay = 0;
	}
	_fadeTime = _fadeDuration = _ambientTick = 0;
	_lastStep = -1;
}

void RunawayAudio::setRoom(uint chapter, const Room &room, uint entry, bool restore) {
	if (_chapter != chapter)
		stopRoomSound();
	else
		stopEffects();
	_room = &room;
	_repairDelay = 0;
	_entry = entry;
	_chapter = chapter;

	// Hound keeps humming across the doorway. Approximate the closed door's
	// occlusion with a lower volume in addition to the greater distance.
	if (restore || _hummingFade || (room.id != kOffice && room.id != kPassage)) {
		_humming.channel.stop();
		_hummingFade = 0;
	}
	if (room.id == kOffice || room.id == kPassage) {
		_humming.x = room.id == kOffice ? 512 : 1000;
		_humming.y = 50;
		_humming.z = room.id == kOffice ? 400 : 800;
		_humming.volume = room.id == kOffice ? 77 : 38;
		_humming.update(_listener);
	}
}

void RunawayAudio::playHumming(uint sample) {
	_hummingFade = 0;
	playAt(_humming, "RESOURCE.S06", sample, _humming.x, _humming.y, _humming.z, _humming.volume);
}

void RunawayAudio::fadeHumming(uint duration) {
	if (!_hummingFade && humming())
		_hummingFade = _hummingFadeDuration = duration;
}

void RunawayAudio::playMusic(uint index, bool loop) {
	selectMusic(index, 0, loop, 0);
}

void RunawayAudio::crossfadeMusic(uint index, uint fadeOut, uint fadeIn) {
	selectMusic(index, 0, false, fadeOut);
	_fadeInDuration = fadeIn;
}

void RunawayAudio::Music::suspend() {
	// Keep the previous room's score at its current position during a detour.
	if (count)
		channel.pause(true);
	else
		channel.stop();
}

void RunawayAudio::startMusic(int track, byte volume, bool loop, uint start) {
	Music &music = _music[_musicChannel];
	music.track = track;
	music.volume = volume;
	music.delay = 0;
	if (track < 0)
		music.channel.stop();
	else
		play(Common::String::format("RESOURCE.M%02u", _chapter).c_str(), track, Audio::Mixer::kMusicSoundType,
			music.channel, _fadeTime < _fadeDuration ? 0 : volume, loop, start);
}

void RunawayAudio::selectMusic(int first, uint count, bool loop, uint fade, uint start) {
	Music &outgoing = _music[_musicChannel];
	if (outgoing.first == first && outgoing.count == count && (count || first < 0 || outgoing.channel.isPlaying()))
		return;

	_fadeTime = 0;
	_fadeDuration = _fadeInDuration = fade;
	if (!fade)
		outgoing.suspend();
	_musicChannel ^= 1;
	Music &music = _music[_musicChannel];
	if (count && music.first == first && music.count == count) {
		music.channel.setVolume(fade ? 0 : music.volume);
		music.channel.pause(false);
		return;
	}

	music.first = first;
	music.count = count;
	int track = first;
	if (count > 1 && start == UINT32_MAX)
		track += _random.getRandomNumber(count - 1);
	const byte volume = _chapter == 6 ? 76 : (_room && _room->id == kSeaLock && track == 1 ? 102 : 128);
	startMusic(track, volume, loop, start);
}

void RunawayAudio::updateMusic(uint elapsed) {
	Music &music = _music[_musicChannel];
	if (_fadeTime < _fadeDuration) {
		_fadeTime = MIN(_fadeTime + elapsed, _fadeDuration);
		music.channel.setVolume(_fadeTime < _fadeInDuration ? music.volume * _fadeTime / _fadeInDuration : music.volume);
		Music &outgoing = _music[_musicChannel ^ 1];
		if (_fadeTime == _fadeDuration)
			outgoing.suspend();
		else
			outgoing.channel.setVolume(outgoing.volume * (_fadeDuration - _fadeTime) / _fadeDuration);
	}
	if (!music.count || music.channel.isPlaying() || (_chapter == 6 && (_entry == 5031 || _entry == 5034)))
		return;
	// The original waits 120, 240, 360 or 480 ticks of 250 ms between pieces.
	if (!music.delay)
		music.delay = 30000 * (1 + _random.getRandomNumber(3));
	if (elapsed < music.delay) {
		music.delay -= elapsed;
		return;
	}
	int track;
	do {
		track = music.first + _random.getRandomNumber(music.count - 1);
	} while (music.count > 1 && track == music.track);
	startMusic(track, _chapter == 6 ? 102 : _chapter == 5 ? 128 : 115, false, 0);
}

void RunawayAudio::update(uint elapsed) {
	updateMusic(elapsed);
	if (_hummingFade) {
		if (elapsed >= _hummingFade) {
			_humming.channel.stop();
			_hummingFade = 0;
		} else {
			byte level;
			_humming.project(_listener, level);
			_hummingFade -= elapsed;
			_humming.channel.setVolume(level * _hummingFade / _hummingFadeDuration);
		}
	}
	_ambientTick += elapsed;
	if (_ambientTick >= 250) {
		_ambientTick -= 250;
		const uint period = _chapter == 3 ? 20 : (_chapter == 2 || _chapter == 5) ? 30 : 40;
		if (!_random.getRandomNumber(period - 1))
			randomEffect();
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
