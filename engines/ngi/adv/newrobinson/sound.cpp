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

#include "ngi/adv/newrobinson/sound.h"

namespace NGI {

namespace Newrobinson {

Sound::Sound(const Common::Array<byte> &wave, int copies, Audio::Mixer::SoundType type) : _wave(wave), _type(type) {
	_buffers.resize(MAX(copies, 1));
}

Sound::~Sound() {
	stop();
}

// the volume of DirectSound is a gain in hundredths of a decibel, the mixer wants 0 .. 255
static byte mixerVolume(int volume) {
	if (volume <= -10000)
		return 0;

	if (volume >= 0)
		return Audio::Mixer::kMaxChannelVolume;

	return static_cast<byte>(Audio::Mixer::kMaxChannelVolume * pow(10.0, volume / 2000.0) + 0.5);
}

// the pan of DirectSound is the attenuation of one side in hundredths of a decibel
static int8 mixerBalance(int pan) {
	if (pan == 0)
		return 0;

	const int amount = static_cast<int>(127.0 * (1.0 - pow(10.0, -ABS(pan) / 2000.0)) + 0.5);

	return pan < 0 ? -amount : amount;
}

// sound_setParams (4224A0)
void Sound::setParams(int pan, int volume, int frequency) {
	for (uint i = 0; i < _buffers.size(); i++) {
		Buffer &buffer = _buffers[i];

		buffer._pan = pan;
		buffer._volume = volume;
		buffer._frequency = frequency;

		Audio::Mixer *mixer = g_system->getMixer();

		if (mixer->isSoundHandleActive(buffer._handle)) {
			mixer->setChannelVolume(buffer._handle, mixerVolume(volume));
			mixer->setChannelBalance(buffer._handle, mixerBalance(pan));

			if (frequency)
				mixer->setChannelRate(buffer._handle, frequency);
			else
				mixer->resetChannelRate(buffer._handle);
		}
	}
}

// sound_pickBuffer (422DD0), sound_play (4223E0)
bool Sound::play(int flags) {
	if ((flags & kLoop) && _buffers.size() != 1)
		return false;

	Audio::Mixer *mixer = g_system->getMixer();
	Buffer *buffer = &_buffers[_current];

	if (mixer->isSoundHandleActive(buffer->_handle)) {
		if (_buffers.size() <= 1)
			return false;

		_current = (_current + 1) % _buffers.size();
		buffer = &_buffers[_current];

		if (mixer->isSoundHandleActive(buffer->_handle))
			mixer->stopHandle(buffer->_handle);
	}

	Common::MemoryReadStream *stream = new Common::MemoryReadStream(_wave.data(), _wave.size(), DisposeAfterUse::NO);
	Audio::SeekableAudioStream *wave = Audio::makeWAVStream(stream, DisposeAfterUse::YES);

	if (!wave) {
		warning("Sound::play: the wave does not decode");

		return false;
	}

	Audio::AudioStream *audio = wave;

	if (flags & kLoop)
		audio = Audio::makeLoopingAudioStream(wave, 0);

	mixer->playStream(_type, &buffer->_handle, audio, -1, mixerVolume(buffer->_volume), mixerBalance(buffer->_pan));

	if (buffer->_frequency)
		mixer->setChannelRate(buffer->_handle, buffer->_frequency);

	return true;
}

// sound_stop (422520)
void Sound::stop() {
	Audio::Mixer *mixer = g_system->getMixer();

	for (uint i = 0; i < _buffers.size(); i++)
		mixer->stopHandle(_buffers[i]._handle);
}

// sound_isPlaying (422430)
bool Sound::isPlaying() const {
	Audio::Mixer *mixer = g_system->getMixer();

	for (uint i = 0; i < _buffers.size(); i++) {
		if (mixer->isSoundHandleActive(_buffers[i]._handle))
			return true;
	}

	return false;
}

// the volume of a slider option 0 .. 5000: 5000 is the full volume, -4600 and lower is mute
int Sound::volumeOf(int option) {
	const int volume = option - 5000;

	return volume < -4600 ? -10000 : volume;
}

} // End of namespace Newrobinson

} // End of namespace NGI
