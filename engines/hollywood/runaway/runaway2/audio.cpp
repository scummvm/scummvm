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
#include "hollywood/runaway/runaway2/audio.h"
#include "hollywood/runaway/runaway2/scenes/scene.h"

namespace Hollywood {
namespace Runaway2 {

bool RunawayAudio::load() {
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
	for (uint i = 0; i < _ids.size(); ++i) {
		if (_ids[i] == id)
			return i;
	}
	return -1;
}

bool RunawayAudio::readLine(uint index, Common::U32String &subtitle) {
	byte record[401];
	if (index >= _ids.size() || !_text.seek(4 + _ids.size() * 4 + index * sizeof(record)) ||
			_text.read(record, sizeof(record)) != sizeof(record))
		return false;
	byte previous = index;
	uint len = 0;
	for (; len < sizeof(record); ++len) {
		const byte encoded = record[len];
		record[len] ^= previous;
		previous = encoded;
		if (!record[len])
			break;
	}
	subtitle = Common::U32String((const char *)record, len, Common::kWindows1252);
	return true;
}

bool RunawayAudio::playLine(uint index, Common::U32String &subtitle) {
	if (!readLine(index, subtitle))
		return false;
	_mouth.clear();
	_eyes.clear();
	if (_lipSync.seek(7 * index)) {
		const uint32 offset = _lipSync.readUint32LE();
		const uint16 count = _lipSync.readUint16LE();
		const bool eyes = _lipSync.readByte() != 0;
		if (count && offset && (uint64)offset + count <= (uint64)_lipSync.size() && _lipSync.seek(offset)) {
			_mouth.resize(count);
			if (_lipSync.read(_mouth.data(), count) != count)
				_mouth.clear();
			if (eyes && (uint64)offset + 2 * count <= (uint64)_lipSync.size()) {
				_eyes.resize(count);
				if (_lipSync.read(_eyes.data(), count) != count)
					_eyes.clear();
			}
		}
	}
	_lineDuration = play("DATAAA.000", index, Audio::Mixer::kSpeechSoundType, _speech, Audio::Mixer::kMaxChannelVolume);
	return true;
}

byte RunawayAudio::mouth(uint32 elapsed) const {
	const byte frame = faceFrame(elapsed, false);
	return frame <= 8 ? frame : 0;
}

byte RunawayAudio::faceFrame(uint32 elapsed, bool eyes) const {
	const Common::Array<byte> &track = eyes ? _eyes : _mouth;
	const uint i = elapsed / 50;
	return i < track.size() ? track[i] : 0;
}

uint32 RunawayAudio::play(const char *archive, uint index, Audio::Mixer::SoundType type, SoundChannel &channel, byte volume, bool loop, uint startMs) {
	channel.stop();
	Common::ScopedPtr<Common::File> file(new Common::File);
	if (!file->open(Common::Path(archive)))
		return 0;
	const uint32 count = file->readUint32LE();
	if (index >= count || 4 + (uint64)count * 9 > (uint64)file->size() || !file->seek(4 + index * 9))
		return 0;
	const uint32 offset = file->readUint32LE(), size = file->readUint32LE();
	const byte compressed = file->readByte();
	if (!size || offset < 4 + count * 9 || (uint64)offset + size > (uint64)file->size() || compressed > 1)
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
	if (startMs && startMs < duration)
		sound->seek(startMs);
	channel.play(_mixer, type, loop ? Audio::makeLoopingAudioStream(sound, 0) : sound, volume);
	return duration;
}

uint32 RunawayAudio::playMenuSample(uint index, Audio::Mixer::SoundType type, SoundChannel &channel, byte volume, bool loop) {
	return play("RESOURCE.S00", index, type, channel, volume, loop);
}

void RunawayAudio::playMusic(uint index) {
	_musicTrack = index;
	play(Common::String::format("RESOURCE.M%02u", _chapter).c_str(), index, Audio::Mixer::kMusicSoundType, _music, 128, true);
}

void RunawayAudio::playEffect(uint index) {
	play(Common::String::format("RESOURCE.S%02u", _chapter).c_str(), index, Audio::Mixer::kSFXSoundType, _effect, 128);
}

void RunawayAudio::playAmbientEffect(uint index) {
	play(Common::String::format("RESOURCE.S%02u", _chapter).c_str(), index, Audio::Mixer::kSFXSoundType, _ambientEffect, 96);
}

void RunawayAudio::stopRoomSound() {
	_musicTrack = -1;
	_music.stop();
	_ambience.stop();
	_ambientEffect.stop();
	_effect.stop();
}

void RunawayAudio::roomSound(uint room) {
	_ambientEffect.stop();
	const uint chapter = room >= kColiseum ? 3 : _demo || (room >= kSimonsHouse && room <= kGhostTown) ? 4 : room >= kCabin ? 6 : room >= kFlashback ? 5 : 1;
	if (_chapter != chapter) {
		stopRoomSound();
		_chapter = chapter;
	}
	if (_chapter == 3) {
		const int track = room == kHummers || room == kOConnor ? 4 : room == kCrypt ? 6 :
			room == kBallRoom ? 8 : room == kStatueMouth || room == kOpening || room == kColiseum ? 9 : room == kTemple ? 7 : 0;
		if (track != _musicTrack)
			playMusic(track);
		_ambience.stop();
		if (room == kTemple || room == kCrypt || room == kBallRoom)
			play("RESOURCE.S03", 20, Audio::Mixer::kSFXSoundType, _ambience, 64, true);
		else if (room == kHummers || room == kOConnor || room == kCove)
			play("RESOURCE.S03", 21, Audio::Mixer::kSFXSoundType, _ambience, 64, true);
		return;
	}
	if (_chapter == 5) {
		const int track = room == kWheelhouse ? 2 : room == kWorkshop ? 3 : room == kDeck ? 4 :
			room == kHallway || room == kStairwell ? 5 : room == kTank || room == kLaunch ? 6 : room == kSeaLock ? 1 : 0;
		if (track == _musicTrack)
			return;
		playMusic(track);
		_ambience.stop();
		if (room == kSeaLock || room == kTank || room == kLaunch)
			play("RESOURCE.S05", 21, Audio::Mixer::kSFXSoundType, _ambience, 89, true);
		else if (room == kDeck || room == kWorkshop)
			play("RESOURCE.S05", 20, Audio::Mixer::kSFXSoundType, _ambience, 51, true);
		else if (room == kHallway || room == kStairwell || room == kWheelhouse)
			play("RESOURCE.S05", 22, Audio::Mixer::kSFXSoundType, _ambience, 76, true);
		return;
	}
	if (_chapter == 6) {
		const int track = room == kOffice ? 1 : room == kTreasure ? 2 : 0;
		if (track != _musicTrack)
			playMusic(track);
		return;
	}
	if (_chapter == 1) {
		// Adjacent rooms share a track, including the two parts of the plane.
		const int track = room == kBridge ? 7 : (room == kPlane || room == kCockpit) ? 6 : 0;
		if (track == _musicTrack)
			return;
		playMusic(track);
		play("RESOURCE.S01", room == kBridge ? 31 : 30, Audio::Mixer::kSFXSoundType, _ambience, 64, true);
		return;
	}
	_ambience.stop();
	_music.stop();
	if (room == kShelter) {
		playMusic(6);
		play("RESOURCE.S04", 26, Audio::Mixer::kSFXSoundType, _ambience, 51, true);
	} else if (room == kLookout) {
		playMusic(8);
	} else if (room == kLake) {
		playMusic(6);
		play("RESOURCE.S04", 27, Audio::Mixer::kSFXSoundType, _ambience, 64, true);
	} else if (room == kSimonsHouse || room == kGhostTown) {
		playMusic(room == kSimonsHouse ? 0 : 15);
		play("RESOURCE.S04", 25, Audio::Mixer::kSFXSoundType, _ambience, 64, true);
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
