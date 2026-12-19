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

#include "common/endian.h"
#include "common/mutex.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "topgun/games/mol/waveplay_driver.h"

namespace Topgun {

MolSoundDriverDevice *MolSoundDriverRegistry::find(int32 object) const {
	for (uint32 i = 0; i < _devices.size(); i++) {
		if (_devices[i]->object() == object)
			return _devices[i];
	}

	return nullptr;
}

int32 MolSoundDriverRegistry::add(MolSoundDriverDevice *device) {
	_lastObject++;
	_devices.push_back(device);

	return _lastObject;
}

void MolSoundDriverRegistry::remove(MolSoundDriverDevice *device) {
	for (uint32 i = 0; i < _devices.size(); i++) {
		if (_devices[i] == device) {
			_devices.remove_at(i);
			break;
		}
	}
}

MolSoundDriverDevice *MolSoundDriverDevice::create(MolSoundDriverRegistry *registry) {
	if (!g_system->getMixer()->isReady()) {
		warning("MolSoundDriverDevice::create(): the mixer is not ready");
		return nullptr;
	}

	return new MolSoundDriverDevice(registry);
}

MolSoundDriverDevice::MolSoundDriverDevice(MolSoundDriverRegistry *registry) : _registry(registry) {
	_object = _registry->add(this);
}

MolSoundDriverDevice::~MolSoundDriverDevice() {
	_registry->remove(this);
}

void MolSoundDriverDevice::addReference() {
	_references++;
}

void MolSoundDriverDevice::release() {
	_references--;

	if (_references == 0)
		delete this;
}

bool MolSoundDriverDevice::setCooperativeLevel(uint32 level) {
	_cooperativeLevel = level;

	return true;
}

MolSoundDriverBuffer *MolSoundDriverDevice::createSoundBuffer(uint32 flags, uint32 bufferBytes, const WaveFormat *format) {
	WaveFormat bufferFormat;

	if ((flags & kMolSoundDriverBufferPrimary) != 0) {
		if (_primary || bufferBytes != 0 || format)
			return nullptr;

		bufferFormat.tag = kMolSoundDriverFormatPcm;
		bufferFormat.channels = 1;
		bufferFormat.sampleRate = kMolSoundDriverDefaultRate;
		bufferFormat.bitsPerSample = kMolSoundDriverDefaultBits;
		bufferFormat.blockAlign = bufferFormat.channels * (bufferFormat.bitsPerSample >> 3);
		bufferFormat.averageBytesPerSecond = bufferFormat.sampleRate * bufferFormat.blockAlign;
	} else {
		if (!format || bufferBytes < kMolSoundDriverBufferSizeMinimum || bufferBytes > kMolSoundDriverBufferSizeMaximum)
			return nullptr;

		if (format->tag != kMolSoundDriverFormatPcm || (format->channels != 1 && format->channels != 2) ||
			(format->bitsPerSample != 8 && format->bitsPerSample != 16) ||
			format->blockAlign != format->channels * (format->bitsPerSample >> 3) ||
			format->sampleRate < kMolSoundDriverFrequencyMinimum || format->sampleRate > kMolSoundDriverFrequencyMaximum)
			return nullptr;

		bufferFormat = *format;
	}

	MolSoundDriverBuffer *buffer = new MolSoundDriverBuffer(this, flags, bufferBytes, bufferFormat);

	if ((flags & kMolSoundDriverBufferPrimary) != 0)
		_primary = buffer;

	addReference();
	registerBuffer(buffer);

	return buffer;
}

void MolSoundDriverDevice::registerBuffer(MolSoundDriverBuffer *buffer) {
	_buffers.push_back(buffer);
}

void MolSoundDriverDevice::unregisterBuffer(MolSoundDriverBuffer *buffer) {
	for (uint32 i = 0; i < _buffers.size(); i++) {
		if (_buffers[i] == buffer) {
			_buffers.remove_at(i);
			break;
		}
	}

	if (_primary == buffer)
		_primary = nullptr;
}

void MolSoundDriverDevice::updateBuffers() {
	for (uint32 i = 0; i < _buffers.size(); i++)
		_buffers[i]->updateMixer();

	for (uint32 i = 0; i < _followers.size(); i++)
		updateFollower(_followers[i]);
}

void MolSoundDriverDevice::addFollower(MolSoundDriverFollower *follower) {
	_followers.push_back(follower);
	updateFollower(follower);
}

void MolSoundDriverDevice::removeFollower(MolSoundDriverFollower *follower) {
	for (uint32 i = 0; i < _followers.size(); i++) {
		if (_followers[i] == follower) {
			_followers.remove_at(i);
			break;
		}
	}
}

void MolSoundDriverDevice::updateFollower(MolSoundDriverFollower *follower) const {
	byte faderLeft = MolSoundDriverBuffer::faderValue(MolSoundDriverBuffer::attenuation(_primary, nullptr, kMolSoundDriverVolumeMaximum, 0, true));
	byte faderRight = MolSoundDriverBuffer::faderValue(MolSoundDriverBuffer::attenuation(_primary, nullptr, kMolSoundDriverVolumeMaximum, 0, false));

	follower->followSoundDriver(faderLeft, faderRight);
}

MolSoundDriverBuffer::MolSoundDriverBuffer(MolSoundDriverDevice *device, uint32 flags, uint32 bufferBytes, const WaveFormat &format) :
	_device(device), _flags(flags), _format(format), _frequency(format.sampleRate) {
	byte silence = (format.bitsPerSample == 8) ? 0x80 : 0;

	_data.resize(bufferBytes);

	for (uint32 i = 0; i < bufferBytes; i++)
		_data[i] = silence;
}

MolSoundDriverBuffer::~MolSoundDriverBuffer() {
	Audio::Mixer *mixer = g_system->getMixer();

	{
		Common::StackLock mixerLock(mixer->mutex());

		_playing = false;
	}

	if (_channelCreated)
		mixer->stopHandle(_handle);

	_device->unregisterBuffer(this);
	_device->release();
}

int MolSoundDriverBuffer::readBuffer(int16 *buffer, const int numSamples) {
	uint32 unit = (_format.bitsPerSample == 16) ? 2 : 1;
	int done = 0;

	while (done < numSamples && _playing) {
		if (_playCursor + unit > _data.size()) {
			_playCursor = 0;

			if (!_looping) {
				_playing = false;
				break;
			}
		}

		if (unit == 2)
			buffer[done] = READ_LE_INT16(_data.data() + _playCursor);
		else
			buffer[done] = (int16)(((int)_data[_playCursor] - 128) << 8);

		_playCursor += unit;
		done++;
	}

	return done;
}

bool MolSoundDriverBuffer::isStereo() const {
	return _format.channels == 2;
}

int MolSoundDriverBuffer::getRate() const {
	return _format.sampleRate;
}

bool MolSoundDriverBuffer::endOfData() const {
	return !_playing;
}

bool MolSoundDriverBuffer::endOfStream() const {
	return false;
}

bool MolSoundDriverBuffer::getVolume(int32 &volume) const {
	if ((_flags & kMolSoundDriverBufferControlVolume) == 0)
		return false;

	volume = _volume;
	return true;
}

bool MolSoundDriverBuffer::setVolume(int32 volume) {
	if ((_flags & kMolSoundDriverBufferControlVolume) == 0 || volume < kMolSoundDriverVolumeMinimum || volume > kMolSoundDriverVolumeMaximum)
		return false;

	_volume = volume;

	if ((_flags & kMolSoundDriverBufferPrimary) != 0)
		_device->updateBuffers();
	else
		updateMixer();

	return true;
}

bool MolSoundDriverBuffer::getPan(int32 &pan) const {
	if ((_flags & kMolSoundDriverBufferControlPan) == 0)
		return false;

	pan = _pan;
	return true;
}

bool MolSoundDriverBuffer::setPan(int32 pan) {
	if ((_flags & kMolSoundDriverBufferControlPan) == 0 || pan < kMolSoundDriverPanLeft || pan > kMolSoundDriverPanRight)
		return false;

	_pan = pan;

	if ((_flags & kMolSoundDriverBufferPrimary) != 0)
		_device->updateBuffers();
	else
		updateMixer();

	return true;
}

bool MolSoundDriverBuffer::getFrequency(uint32 &frequency) const {
	if ((_flags & kMolSoundDriverBufferControlFrequency) == 0)
		return false;

	frequency = _frequency;
	return true;
}

bool MolSoundDriverBuffer::setFrequency(uint32 frequency) {
	if ((_flags & kMolSoundDriverBufferControlFrequency) == 0)
		return false;

	if (frequency == 0)
		frequency = _format.sampleRate;

	if (frequency < kMolSoundDriverFrequencyMinimum || frequency > kMolSoundDriverFrequencyMaximum)
		return false;

	_frequency = frequency;
	updateMixer();

	return true;
}

bool MolSoundDriverBuffer::getFormat(WaveFormat &format) const {
	format = _format;
	return true;
}

bool MolSoundDriverBuffer::setFormat(const WaveFormat &format) {
	if ((_flags & kMolSoundDriverBufferPrimary) == 0)
		return false;

	if (format.tag != kMolSoundDriverFormatPcm || (format.channels != 1 && format.channels != 2) ||
		(format.bitsPerSample != 8 && format.bitsPerSample != 16) ||
		format.blockAlign != format.channels * (format.bitsPerSample >> 3) ||
		format.averageBytesPerSecond != format.sampleRate * format.blockAlign || format.sampleRate == 0)
		return false;

	_format = format;
	return true;
}

bool MolSoundDriverBuffer::getStatus(uint32 &status) const {
	Common::StackLock mixerLock(g_system->getMixer()->mutex());

	status = 0;

	if (_playing) {
		status |= kMolSoundDriverStatusPlaying;

		if (_looping)
			status |= kMolSoundDriverStatusLooping;
	}

	return true;
}

bool MolSoundDriverBuffer::getCurrentPosition(uint32 &playCursor, uint32 &writeCursor) const {
	Common::StackLock mixerLock(g_system->getMixer()->mutex());

	uint32 position = _playCursor;

	if (position >= _data.size())
		position = 0;

	playCursor = position;
	writeCursor = position;

	return true;
}

bool MolSoundDriverBuffer::setCurrentPosition(uint32 position) {
	if ((_flags & kMolSoundDriverBufferPrimary) != 0 || position >= _data.size())
		return false;

	Common::StackLock mixerLock(g_system->getMixer()->mutex());

	_playCursor = position - position % _format.blockAlign;

	return true;
}

bool MolSoundDriverBuffer::lockRegion(uint32 offset, uint32 bytes, byte *&first, uint32 &firstBytes, byte *&second, uint32 &secondBytes) {
	first = nullptr;
	firstBytes = 0;
	second = nullptr;
	secondBytes = 0;

	uint32 size = _data.size();

	if ((_flags & kMolSoundDriverBufferPrimary) != 0 || offset >= size || bytes > size)
		return false;

	first = _data.data() + offset;

	if (offset + bytes > size) {
		firstBytes = size - offset;
		second = _data.data();
		secondBytes = bytes - firstBytes;
	} else {
		firstBytes = bytes;
	}

	return true;
}

bool MolSoundDriverBuffer::unlockRegion() {
	return true;
}

bool MolSoundDriverBuffer::play(bool looping) {
	if ((_flags & kMolSoundDriverBufferPrimary) != 0)
		return false;

	Audio::Mixer *mixer = g_system->getMixer();

	{
		Common::StackLock mixerLock(mixer->mutex());

		_looping = looping;
		_playing = true;
	}

	if (!_channelCreated || !mixer->isSoundHandleActive(_handle)) {
		mixer->playStream(Audio::Mixer::kPlainSoundType, &_handle, this, -1, Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::NO);
		_channelCreated = true;
	}

	updateMixer();

	return true;
}

bool MolSoundDriverBuffer::stop() {
	Common::StackLock mixerLock(g_system->getMixer()->mutex());

	_playing = false;

	return true;
}

int32 MolSoundDriverBuffer::attenuation(const MolSoundDriverBuffer *primary, const MolSoundDriverBuffer *buffer, int32 volume, int32 pan, bool left) {
	int32 total = volume;
	int32 panAttenuation = left ? MAX<int32>(pan, 0) : MAX<int32>(-pan, 0);

	if (primary && primary != buffer) {
		total += primary->_volume;
		panAttenuation += left ? MAX<int32>(primary->_pan, 0) : MAX<int32>(-primary->_pan, 0);
	}

	return total - panAttenuation;
}

byte MolSoundDriverBuffer::faderValue(int32 attenuationValue) {
	if (attenuationValue <= kMolSoundDriverVolumeMinimum)
		return 0;

	double gain = pow(10.0, (double)attenuationValue / kMolSoundDriverMixerUnit);

	return (byte)(Audio::Mixer::kMaxChannelVolume * gain + 0.5);
}

void MolSoundDriverBuffer::updateMixer() {
	if (!_channelCreated)
		return;

	Audio::Mixer *mixer = g_system->getMixer();

	const MolSoundDriverBuffer *primary = _device->primaryBuffer();

	mixer->setChannelFaderL(_handle, faderValue(attenuation(primary, this, _volume, _pan, true)));
	mixer->setChannelFaderR(_handle, faderValue(attenuation(primary, this, _volume, _pan, false)));

	if (_frequency != (uint32)getRate())
		mixer->setChannelRate(_handle, _frequency);
	else
		mixer->resetChannelRate(_handle);
}

} // End of namespace Topgun
