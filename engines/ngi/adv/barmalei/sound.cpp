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
#include "audio/decoders/wave.h"
#include "common/memstream.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/dsoundmix.h"
#include "ngi/ngiarchive.h"
#include "ngi/utils.h"
#include "ngi/adv/barmalei/sound.h"

namespace NGI {

namespace Barmalei {

namespace {

const uint32 kTagRiff = MKTAG('R', 'I', 'F', 'F');
const uint32 kTagWave = MKTAG('W', 'A', 'V', 'E');
const uint32 kTagFormat = MKTAG('f', 'm', 't', ' ');
const uint32 kTagData = MKTAG('d', 'a', 't', 'a');

// mmioDescend with MMIO_FINDCHUNK: the chunks follow one another, an odd size is padded
bool findChunk(const byte *data, uint size, uint32 tag, uint begin, uint end, uint &offset, uint32 &chunkSize) {
	uint pos = begin;

	while (pos + 8 <= end && pos + 8 <= size) {
		const uint32 id = READ_BE_UINT32(data + pos);
		const uint32 length = READ_LE_UINT32(data + pos + 4);

		if (id == tag) {
			offset = pos + 8;
			chunkSize = length;

			return true;
		}

		pos += 8 + length + (length & 1);
	}

	return false;
}

} // End of anonymous namespace

// wav_open (47F1E0), wav_read (47FA40)
bool parseWave(const byte *data, uint size, WaveInfo &info) {
	if (size < 12 || READ_BE_UINT32(data) != kTagRiff || READ_BE_UINT32(data + 8) != kTagWave)
		return false;

	const uint end = MIN<uint64>(8 + static_cast<uint64>(READ_LE_UINT32(data + 4)), size);
	uint offset = 0;
	uint32 length = 0;

	if (!findChunk(data, size, kTagFormat, 12, end, offset, length) || length < 16 || offset + 16 > size)
		return false;

	info._tag = READ_LE_UINT16(data + offset);
	info._channels = READ_LE_UINT16(data + offset + 2);
	info._rate = READ_LE_UINT32(data + offset + 4);
	info._bytesPerSecond = READ_LE_UINT32(data + offset + 8);
	info._bits = READ_LE_UINT16(data + offset + 14);

	if (info._tag != 1 && offset + 18 > size)
		return false;

	if (!findChunk(data, size, kTagData, 12, end, offset, length))
		return false;

	// a data chunk longer than the file is corrupt, an empty one makes no buffer
	if (!length || static_cast<uint64>(offset) + length > size)
		return false;

	info._dataOffset = offset;
	info._dataSize = length;

	return true;
}

SoundBuffer::SoundBuffer(const WaveData &wave, const WaveInfo &info, Audio::Mixer::SoundType type) : _wave(wave), _info(info), _type(type) {
	_frequency = info._rate;
}

SoundBuffer::~SoundBuffer() {
	stop();
}

// IDirectSoundBuffer::SetVolume
bool SoundBuffer::setVolume(int volume) {
	if (volume < kVolumeMin || volume > 0)
		return false;

	_volume = volume;

	Audio::Mixer *mixer = g_system->getMixer();

	if (mixer->isSoundHandleActive(_handle))
		mixer->setChannelVolume(_handle, dsoundMixerVolume(_volume));

	return true;
}

// IDirectSoundBuffer::SetPan
bool SoundBuffer::setPan(int pan) {
	if (pan < -kPanMax || pan > kPanMax)
		return false;

	_pan = pan;

	Audio::Mixer *mixer = g_system->getMixer();

	if (mixer->isSoundHandleActive(_handle))
		mixer->setChannelBalance(_handle, dsoundMixerBalance(_pan));

	return true;
}

// IDirectSoundBuffer::SetFrequency
bool SoundBuffer::setFrequency(int frequency) {
	if (frequency && (frequency < kFrequencyMin || frequency > kFrequencyMax))
		return false;

	_frequency = frequency ? frequency : _info._rate;

	Audio::Mixer *mixer = g_system->getMixer();

	if (mixer->isSoundHandleActive(_handle))
		mixer->setChannelRate(_handle, _frequency);

	return true;
}

// IDirectSoundBuffer::GetStatus
uint32 SoundBuffer::status() const {
	if (!g_system->getMixer()->isSoundHandleActive(_handle))
		return 0;

	return kStatusPlaying | (_looping ? kStatusLooping : 0);
}

// IDirectSoundBuffer::SetCurrentPosition: a stopped buffer plays from its start in any case
void SoundBuffer::setPosition(uint32 position) {
}

// IDirectSoundBuffer::GetCurrentPosition: the time that the mixer has played, in bytes of the wave
uint32 SoundBuffer::playPosition() const {
	Audio::Mixer *mixer = g_system->getMixer();

	if (!mixer->isSoundHandleActive(_handle) || !_info._dataSize)
		return 0;

	const uint64 elapsed = mixer->getSoundElapsedTime(_handle);

	return static_cast<uint32>(elapsed * _info._bytesPerSecond / 1000 % _info._dataSize);
}

// IDirectSoundBuffer::Play
void SoundBuffer::play(uint32 flags) {
	Audio::Mixer *mixer = g_system->getMixer();

	if (mixer->isSoundHandleActive(_handle))
		return;

	Common::MemoryReadStream *stream = new Common::MemoryReadStream(_wave->data(), _wave->size(), DisposeAfterUse::NO);
	Audio::SeekableAudioStream *wave = Audio::makeWAVStream(stream, DisposeAfterUse::YES);

	if (!wave) {
		warning("SoundBuffer::play: the wave does not decode");

		return;
	}

	Audio::AudioStream *audio = wave;

	_looping = (flags & kPlayLooping) != 0;

	if (_looping)
		audio = Audio::makeLoopingAudioStream(wave, 0);

	mixer->playStream(_type, &_handle, audio, -1, dsoundMixerVolume(_volume), dsoundMixerBalance(_pan));

	if (_frequency != static_cast<int>(_info._rate))
		mixer->setChannelRate(_handle, _frequency);
}

// IDirectSoundBuffer::Stop
void SoundBuffer::stop() {
	g_system->getMixer()->stopHandle(_handle);
	_looping = false;
}

// IDirectSound::DuplicateSoundBuffer
SoundBuffer *SoundBuffer::duplicate() const {
	SoundBuffer *buffer = new SoundBuffer(_wave, _info, _type);

	buffer->_volume = _volume;
	buffer->_pan = _pan;
	buffer->_frequency = _frequency;

	return buffer;
}

Sound::Sound(SoundSystem &system) : _system(system) {
}

Sound::~Sound() {
	release();
}

// Sound_ctorFromArchive (47B940)
bool Sound::read(MfcArchive &file, const NlLibrary *library) {
	_fileName = file.readPascalString();
	_id = file.readUint32LE();
	file.readPascalString();
	_aniId = file.readUint16LE();

	_wave.reset();

	if (!library)
		return true;

	// getFileInfo (477B80): the name without its folder
	Common::String name = _fileName;
	const uint slash = name.findLastOf('\\');

	if (slash != Common::String::npos)
		name = name.substr(slash + 1);

	WaveData data(new Common::Array<byte>());

	if (library->loadByName(name, *data))
		_wave = data;

	return true;
}

// wav_load (47EE30)
void Sound::makeBuffer() {
	WaveInfo info;

	if (!_wave || !_system.directSound())
		return;

	if (!parseWave(_wave->data(), _wave->size(), info)) {
		warning("Sound::load: the wave %s does not parse", transCyrillic(_fileName));

		return;
	}

	_buffer.reset(new SoundBuffer(_wave, info, _system.typeOf(*this)));
}

// Sound_load (47BB50)
void Sound::load() {
	if (_buffer)
		return;

	makeBuffer();

	if (_buffer)
		_buffer->setVolume(_system._fullVolume);
}

// Sound_play (47BC80)
void Sound::play(uint32 flags) {
	if (!_buffer) {
		load();

		if (_buffer) {
			_buffer->setType(_system.typeOf(*this));
			_buffer->setPosition(0);
			_buffer->play(flags);
		}

		return;
	}

	if (!(_buffer->status() & SoundBuffer::kStatusPlaying)) {
		_buffer->setType(_system.typeOf(*this));
		_buffer->setPosition(0);
		_buffer->play(flags);

		return;
	}

	// the sound plays: the first duplicate that is silent plays it again, up to seven at once
	int index = 0;

	while (_duplicates[index]) {
		if (!(_duplicates[index]->status() & SoundBuffer::kStatusPlaying))
			break;

		if (++index >= kDuplicates)
			return;
	}

	if (!_duplicates[index])
		_duplicates[index].reset(_buffer->duplicate());

	_duplicates[index]->setType(_system.typeOf(*this));
	_duplicates[index]->setPosition(0);
	_duplicates[index]->play(flags);
}

// Sound_release (47BD80)
void Sound::release() {
	for (int i = kDuplicates - 1; i >= 0; i--)
		_duplicates[i].reset();

	_buffer.reset();
}

// Sound_getDurationMs (47BBE0): the original counts in the ticks of the game
int Sound::durationTicks() {
	if (!_buffer)
		load();

	// crash guard: the original takes the buffer without a test
	if (!_buffer || !_buffer->info()._bytesPerSecond)
		return 0;

	return static_cast<int>(static_cast<double>(_system._ticksPerSecond) * _buffer->size() / _buffer->info()._bytesPerSecond);
}

// Sound_setVolumePan (47CFE0)
void Sound::setVolumePan(int volume, int pan) {
	if (!_buffer)
		return;

	_buffer->setVolume(volume);
	_buffer->setPan(pan);
}

// sound_updatePanVolume (47D000): quieter the farther the object is off the view
void Sound::updatePanVolume() {
	if (!_buffer || !_aniId || !_system.host())
		return;

	int x = 0;
	int y = 0;

	if (!_system.host()->aniPosition(_aniId, x, y))
		return;

	const Common::Rect &view = _system._view;
	const int full = _system._fullVolume;
	const int quiet = _system._minVolume;

	if (x < view.left || x > view.right) {
		const int distance = x < view.left ? view.left - x : x - view.right;

		if (distance > 800) {
			_buffer->setVolume(quiet);
			_buffer->setPan(0);

			return;
		}

		int volume = quiet + (800 - distance) * (full - quiet) / 800;

		if (volume > full)
			volume = full;

		// the pan is a part of the quiet volume: negative on the left, positive on the right
		const int pan = quiet * distance / 800;

		_buffer->setVolume(volume);
		_buffer->setPan(x < view.left ? pan : -pan);

		return;
	}

	if (y <= view.bottom && y >= view.top) {
		_buffer->setVolume(full);
		_buffer->setPan(0);

		return;
	}

	const int distance = y < view.top ? view.top - y : y - view.bottom;

	if (distance <= 800)
		_buffer->setVolume(quiet + (800 - distance) * (full - quiet) / 800);
	else
		_buffer->setVolume(quiet);

	_buffer->setPan(0);
}

} // End of namespace Barmalei

} // End of namespace NGI
