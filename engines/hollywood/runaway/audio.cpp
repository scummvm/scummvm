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
#include "common/random.h"
#include "common/substream.h"
#include "hollywood/debug.h"
#include "hollywood/runaway/audio.h"

namespace Hollywood {

Audio::SeekableAudioStream *makeRunawayAudioStream(Common::SeekableReadStream *stream, bool compressed) {
	if (!compressed)
		return Audio::makeWAVStream(stream, DisposeAfterUse::YES);
#ifdef USE_MAD
	return Audio::makeMP3Stream(stream, DisposeAfterUse::YES);
#else
	delete stream;
	return nullptr;
#endif
}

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

bool RunawaySoundBank::load(uint lipRecordSize) {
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

int RunawaySoundBank::findLine(uint32 id) const {
	// The last digit numbers the fragments of a phrase. Some English lines
	// start at fragment 1, so match the first fragment present in the table.
	for (uint i = 0; i < _ids.size(); ++i) {
		if (_ids[i] / 10 == id / 10)
			return i;
	}
	return -1;
}

bool RunawaySoundBank::readLine(uint index, Common::U32String &subtitle) {
	byte record[401];
	if (index >= _ids.size() || !_text.seek(4 + _ids.size() * 4 + index * sizeof(record)) ||
			_text.read(record, sizeof(record)) != sizeof(record))
		return false;
	subtitle = decodeRunawayText(record, sizeof(record), index, _codePage);
	return true;
}

bool RunawaySoundBank::playLine(uint index, Common::U32String &subtitle) {
	if (!readLine(index, subtitle))
		return false;
	loadLipSync(index, _mouth, &_eyes);
	_lineDuration = playSpeech(index);
	return true;
}

uint32 RunawaySoundBank::playSpeech(uint index) {
	_speech.volume = 0;
	return play("DATAAA.000", index, Audio::Mixer::kSpeechSoundType, _speech.channel, Audio::Mixer::kMaxChannelVolume);
}

void RunawaySoundBank::loadLipSync(uint index, Common::Array<byte> &mouth, Common::Array<byte> *eyes) {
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

byte RunawaySoundBank::mouth(uint32 elapsed, bool background, byte maxFrame) const {
	const byte frame = lipSyncFrame(background ? _backgroundMouth : _mouth, elapsed);
	return frame <= maxFrame ? frame : 0;
}

byte RunawaySoundBank::faceFrame(uint32 elapsed, bool eyes) const {
	return lipSyncFrame(eyes ? _eyes : _mouth, elapsed);
}

uint32 RunawaySoundBank::play(const char *archive, uint index, Audio::Mixer::SoundType type, SoundChannel &channel, byte volume, bool loop, uint startMs,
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
	Common::SeekableReadStream *stream = new Common::SeekableSubReadStream(file.release(), offset, (uint64)offset + size, DisposeAfterUse::YES);
	Audio::SeekableAudioStream *sound = makeRunawayAudioStream(stream, compressed);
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
	debugC(2, kDebugResources, "Runaway audio: %s sample %u, %u ms, start %u, loop %d, volume %u",
		archive, index, duration, startMs, loop, volume);
	return duration;
}

uint32 RunawaySoundBank::playMenuSample(uint index, Audio::Mixer::SoundType type, SoundChannel &channel, byte volume, bool loop) {
	return play("RESOURCE.S00", index, type, channel, volume, loop);
}

Common::Point RunawaySoundBank::Effect::project(Common::Point listener, byte &level) const {
	// Miles uses world coordinates, with full volume out to 400 units.
	const int dx = x - listener.x, dy = y - listener.y;
	const float depth = sqrtf((float)dy * dy + (float)z * z);
	const float distance = sqrtf((float)dx * dx + depth * depth);
	level = distance >= 6400 ? 0 : (byte)(volume * 400 / MAX(400.0f, distance) + 0.5f);
	return Common::Point(dx, (int)depth);
}

void RunawaySoundBank::Effect::update(Common::Point listener) {
	if (channel.isPlaying()) {
		byte level;
		const Common::Point position = project(listener, level);
		channel.setPosition(position, level);
	}
}

} // End of namespace Hollywood
