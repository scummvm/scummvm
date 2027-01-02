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

#ifndef TOPGUN_GAMES_MOL_WAVEPLAY_DRIVER_H
#define TOPGUN_GAMES_MOL_WAVEPLAY_DRIVER_H

#include "audio/audiostream.h"
#include "audio/mixer.h"
#include "common/array.h"
#include "common/scummsys.h"

#include "topgun/libraries/audio/audio.h"

namespace Topgun {

enum {
	kMolSoundDriverBufferPrimary = 0x01,
	kMolSoundDriverBufferControlFrequency = 0x20,
	kMolSoundDriverBufferControlPan = 0x40,
	kMolSoundDriverBufferControlVolume = 0x80,
	kMolSoundDriverBufferSizeMinimum = 4,
	kMolSoundDriverBufferSizeMaximum = 0x0FFFFFFF,
	kMolSoundDriverStatusPlaying = 1,
	kMolSoundDriverStatusLooping = 4,
	kMolSoundDriverVolumeMinimum = -10000,
	kMolSoundDriverVolumeMaximum = 0,
	kMolSoundDriverPanLeft = -10000,
	kMolSoundDriverPanRight = 10000,
	kMolSoundDriverFrequencyMinimum = 100,
	kMolSoundDriverFrequencyMaximum = 100000,
	kMolSoundDriverFormatPcm = 1,
	kMolSoundDriverDefaultRate = 22050,
	kMolSoundDriverDefaultBits = 8,
	kMolSoundDriverMixerUnit = 2000
};

class MolSoundDriverBuffer;
class MolSoundDriverRegistry;

class MolSoundDriverFollower {
public:
	virtual ~MolSoundDriverFollower() {}

	virtual void followSoundDriver(byte faderLeft, byte faderRight) = 0;
};

class MolSoundDriverDevice {
public:
	static MolSoundDriverDevice *create(MolSoundDriverRegistry *registry);

	void addReference();
	void release();
	int32 object() const { return _object; }
	bool setCooperativeLevel(uint32 level);
	MolSoundDriverBuffer *createSoundBuffer(uint32 flags, uint32 bufferBytes, const WaveFormat *format);
	const MolSoundDriverBuffer *primaryBuffer() const { return _primary; }
	void updateBuffers();
	void addFollower(MolSoundDriverFollower *follower);
	void removeFollower(MolSoundDriverFollower *follower);

private:
	friend class MolSoundDriverBuffer;

	MolSoundDriverDevice(MolSoundDriverRegistry *registry);
	~MolSoundDriverDevice();

	void registerBuffer(MolSoundDriverBuffer *buffer);
	void unregisterBuffer(MolSoundDriverBuffer *buffer);
	void updateFollower(MolSoundDriverFollower *follower) const;

	MolSoundDriverRegistry *_registry;
	int32 _object = 0;
	uint32 _references = 1;
	uint32 _cooperativeLevel = 0;
	MolSoundDriverBuffer *_primary = nullptr;
	Common::Array<MolSoundDriverBuffer *> _buffers;
	Common::Array<MolSoundDriverFollower *> _followers;
};

class MolSoundDriverRegistry {
public:
	MolSoundDriverDevice *find(int32 object) const;
	int32 add(MolSoundDriverDevice *device);
	void remove(MolSoundDriverDevice *device);

private:
	Common::Array<MolSoundDriverDevice *> _devices;
	int32 _lastObject = 0;
};

class MolSoundDriverBuffer : public Audio::AudioStream {
public:
	MolSoundDriverBuffer(MolSoundDriverDevice *device, uint32 flags, uint32 bufferBytes, const WaveFormat &format);
	~MolSoundDriverBuffer() override;

	int readBuffer(int16 *buffer, const int numSamples) override;
	bool isStereo() const override;
	int getRate() const override;
	bool endOfData() const override;
	bool endOfStream() const override;

	bool getVolume(int32 &volume) const;
	bool setVolume(int32 volume);
	bool getPan(int32 &pan) const;
	bool setPan(int32 pan);
	bool getFrequency(uint32 &frequency) const;
	bool setFrequency(uint32 frequency);
	bool getFormat(WaveFormat &format) const;
	bool setFormat(const WaveFormat &format);
	bool getStatus(uint32 &status) const;
	bool getCurrentPosition(uint32 &playCursor, uint32 &writeCursor) const;
	bool setCurrentPosition(uint32 position);
	bool lockRegion(uint32 offset, uint32 bytes, byte *&first, uint32 &firstBytes, byte *&second, uint32 &secondBytes);
	bool unlockRegion();
	bool play(bool looping);
	bool stop();
	void updateMixer();

private:
	friend class MolSoundDriverDevice;

	static byte faderValue(int32 attenuationValue);
	static int32 attenuation(const MolSoundDriverBuffer *primary, const MolSoundDriverBuffer *buffer, int32 volume, int32 pan, bool left);

	MolSoundDriverDevice *_device;
	uint32 _flags;
	Common::Array<byte> _data;
	WaveFormat _format;
	int32 _volume = kMolSoundDriverVolumeMaximum;
	int32 _pan = 0;
	uint32 _frequency;
	uint32 _playCursor = 0;
	bool _playing = false;
	bool _looping = false;
	bool _channelCreated = false;
	Audio::SoundHandle _handle;
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_MOL_WAVEPLAY_DRIVER_H
