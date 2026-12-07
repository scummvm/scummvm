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

#ifndef BOLT_CARNIVAL_CDI_AUDIO_H
#define BOLT_CARNIVAL_CDI_AUDIO_H

#include "common/scummsys.h"

#include "audio/mixer.h"

#include "bolt/bolt.h"

namespace Audio {

class QueuingAudioStream;

} // End of namespace Audio

namespace Bolt {

class CdiAudio {
public:
	enum {
		kMapId = 1
	};

	CdiAudio(Audio::Mixer *mixer);
	~CdiAudio();

	void resetDecoder();
	void playDiscSector(byte coding, const byte *data);
	void stopDisc();

	void setAttenuation(uint32 attenuation);

	int32 smCreat(int32 mode, int32 groups, byte **memory);
	SoundmapDesc *smInfo(int32 id);
	int32 smOut(int32 id, DsStatBlock *block, uint32 now);
	int32 smOff();
	int32 smClose(int32 id);
	int32 sdLoop(int32 id, int32 start, int32 end, int32 count);

	void pump(uint32 now);

private:
	enum {
		kOutputRate = 37800,
		kGroupSize = 128,
		kRunGroups = 18,
		kMaxRunFrames = kRunGroups * 28 * 8 * 2,
		kPrerollMs = 120,
		kMaxLagFrames = kOutputRate / 5
	};

	static bool isSupportedCoding(byte coding);
	static int16 decodeSample(byte param, int16 sample, int16 *history);
	static int16 clampSample(float value);

	void decodeUnit(int32 channel, byte param, const byte *data, int32 shift, int16 *out);
	int32 decodeGroups(byte coding, const byte *data, int32 groups, byte *out);

	void playStream(Audio::QueuingAudioStream *stream, Audio::SoundHandle *handle);
	void queueSilence(Audio::QueuingAudioStream *stream, int32 milliseconds);
	bool queueMapRun();
	void startMapClock(uint32 now);
	void finishMapStream();
	void completeMap();
	void stopMap();

	Audio::Mixer *_mixer;

	byte _atten[4];
	int16 _history[4];

	Audio::QueuingAudioStream *_discStream;
	Audio::SoundHandle _discHandle;

	SoundmapDesc *_desc;
	byte *_memory;
	DsStatBlock *_status;

	Audio::QueuingAudioStream *_mapStream;
	Audio::SoundHandle _mapHandle;
	bool _mapActive;
	bool _mapEnded;
	bool _mapLooping;
	byte *_mapAddress;
	int32 _mapGroups;
	int32 _mapGroup;
	int32 _mapLoopStart;
	int32 _mapLoopEnd;
	byte _mapCoding;
	uint32 _mapEpoch;
	uint64 _mapDueFrames;
};

} // End of namespace Bolt

#endif // BOLT_CARNIVAL_CDI_AUDIO_H
