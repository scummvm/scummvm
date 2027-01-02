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

#ifndef TOPGUN_GAMES_MOL_WAVEPLAY_H
#define TOPGUN_GAMES_MOL_WAVEPLAY_H

#include "common/array.h"
#include "common/scummsys.h"
#include "common/str.h"

#include "topgun/games/mol/waveplay_driver.h"
#include "topgun/libraries/audio/audio.h"
#include "topgun/plugin.h"

#define TG_WAVEPLAY_CD_VOLUME_STEP               39.0625

namespace Topgun {

enum {
	kWavePlayFunctionCount = 36,
	kWavePlayMaxArguments = 9,
	kWavePlayMaxBuffers = 20,
	kWavePlayServiceInterval = 5,
	kWavePlayStreamInterval = 25,
	kWavePlayCacheListSize = 64,
	kWavePlayCacheLifetime = 10000,
	kWavePlayRingMinimum = 0x2000,
	kWavePlayStreamChunk = 4096,
	kWavePlayHeaderSize = 32,
	kWavePlayImaStateSize = 12,
	kWavePlayBufferFlags = 0xF0,
	kWavePlayPrimaryFlags = 0xC1,
	kWavePlayCooperativeLevelPriority = 2,
	kWavePlayNoEntry = -1,
	kWavePlayVolumeBias = 10000,
	kWavePlayPanFailure = -10001,
	kWavePlayCdVolumeMaximum = 0xFFFF,
	kWavePlayMciInvalidDevice = 263,
	kWavePlayChunkRiff = 0x46464952,
	kWavePlayChunkWave = 0x45564157,
	kWavePlayChunkWaveSeven = 0x37564157,
	kWavePlayChunkFormat = 0x20746D66,
	kWavePlayChunkData = 0x61746164,
	kWavePlayChunkList = 0x5453494C,
	kWavePlayFindChunk = 0x10,
	kWavePlayFindRiff = 0x20,
	kWavePlayFindList = 0x40,
	kWavePlayFormatChunkSize = 16
};

struct WaveEntry {
	int32 id = 0;
	uint32 fileHandle = 0;
	uint32 size = 0;
	uint32 preload = 0;
	uint32 streaming = 0;
	uint16 priority = 0;
	uint32 cacheSize = 0;
	Common::Array<byte> cache;
	uint32 consumed = 0;
	uint32 bufferSize = 0;
	WaveFormat format;
	uint32 reserved = 0;
	int32 cachePosition = 0;
};

struct WaveSlot {
	int32 id = 0;
	uint32 fileHandle = 0;
	uint32 total = 0;
	uint32 bufferSize = 0;
	uint32 writePosition = 0;
	uint32 played = 0;
	uint32 position = 0;
	uint32 streaming = 0;
	uint32 preload = 0;
	int16 priority = 0;
	uint32 active = 0;
	uint32 loop = 0;
	uint32 draining = 0;
	int32 script = 0;
	uint32 shift = 0;
	uint32 stereo = 0;
	byte imaState[kWavePlayImaStateSize];
	uint32 sourceEnd = 0;
	uint32 sourcePosition = 0;
	Common::Array<byte> temp;
	MolSoundDriverBuffer *buffer = nullptr;
	int32 tableIndex = 0;
	uint32 savedPlayCursor = 0;
	uint32 savedWriteCursor = 0;
	uint32 paused = 0;
	uint32 loopPlay = 0;
	uint32 lastServiceTime = 0;

	WaveSlot() {
		memset(imaState, 0, sizeof(imaState));
	}
};

struct WaveCachePair {
	int32 entry = 0;
	uint32 time = 0;
};

struct WaveChunk {
	uint32 id = 0;
	uint32 size = 0;
	uint32 formType = 0;
	uint32 dataOffset = 0;
};

struct WavePlayContext {
	MolSoundDriverDevice *sound = nullptr;
	MolSoundDriverBuffer *primary = nullptr;
	int32 primaryVolume = 0;
	int32 primaryPan = 0;
	uint32 cdVolume = 0;
	Common::Array<WaveEntry> waves;
	uint32 activeSlots = 0;
	uint32 maxBuffers = 0;
	WaveSlot slots[kWavePlayMaxBuffers];
	int32 paused = 0;
	uint32 cdStartTime = 0;
	uint32 cdLength = 0;
	int32 cdScript = 0;
	uint32 cdPausePosition = 0;
	uint32 cacheCount = 0;
	WaveCachePair cacheList[kWavePlayCacheListSize];
};

class WavePlayPlugin : public Plugin32 {
public:
	WavePlayPlugin(PluginServices32 *host);
	~WavePlayPlugin() override;

	bool init() override;
	void free() override;
	int findFunction(const Common::String &name) const override;
	int32 callFunction(int function, const int32 *arguments, uint32 count) override;
	void tick() override;

private:
	PluginServices32 *_host;
	WavePlayContext *_context = nullptr;
	uint32 _lastServiceTime = 0;

	// Lifecycle
	bool initContext();
	void freeContext();

	// Table of loaded waves
	WaveEntry *findEntry(int32 index);
	int32 findLoadedEntryById(int32 id);
	int32 allocWaveEntry();
	int32 openWaveFileEntry(const char *fileName);
	bool descendChunk(uint32 handle, WaveChunk &chunk, uint32 flags);
	void releaseEntryData(uint32 index);

	// Slots
	int32 findSlotById(int32 id);
	int32 findSlotByFileHandle(uint32 handle);
	int32 runCompletionScript(uint32 slot);
	int32 createBufferForEntry(int32 entry, uint32 flags, int16 priority);
	bool releaseSlotBuffer(uint32 slot);
	void clearSlot(uint32 slot);
	void startSlot(uint32 slot);
	void saveSlotCursors(uint32 slot);
	void listCachedEntry(int32 entry, bool cache);
	uint32 decodeIma(byte *state, byte *destination, uint32 destinationSize, const byte *source, uint32 count, bool stereo);

	// Service
	uint32 elapsedSince(uint32 now, uint32 then) const;
	void serviceCdTrack();
	void serviceCacheList();
	void serviceSlot(uint32 slot, uint32 now);
	void serviceStreamSlot(uint32 slot);
	uint32 streamSegment(uint32 slot, byte *destination, uint32 length);

	// Functions called by scripts
	int32 scriptInitWavePlay();
	int32 scriptDeInitWavePlay();
	int32 scriptLoadWave(int32 id, int32 preDecode);
	int32 scriptLoadWaveFile(int32 nameId);
	int32 scriptUnloadWave(int32 id);
	int32 scriptUnloadWaveFile(int32 index);
	int32 scriptPlayWave(int32 id, int32 volume, int32 pan, int32 loop, int32 script, int32 priority, int32 restart, int32 preDecode, int32 cache);
	int32 scriptPlayWaveFile(int32 index, int32 volume, int32 pan, int32 loop, int32 script, int32 priority, int32 restart);
	int32 scriptStopWave(int32 id);
	int32 scriptStopWaveIndex(int32 index);
	int32 scriptGetObject();
	int32 scriptGetVolume(int32 id);
	int32 scriptGetVolumeIndex(int32 index);
	int32 scriptSetVolume(int32 id, int32 volume);
	int32 scriptSetVolumeIndex(int32 index, int32 volume);
	int32 scriptGetPan(int32 id);
	int32 scriptGetPanIndex(int32 index);
	int32 scriptSetPan(int32 id, int32 pan);
	int32 scriptSetPanIndex(int32 index, int32 pan);
	int32 scriptGetFormatPrimary(int32 channelsAddress, int32 rateAddress, int32 bitsAddress);
	int32 scriptSetFormatPrimary(int32 channels, int32 rate, int32 bits);
	int32 scriptGetFormat(int32 id, int32 channelsAddress, int32 rateAddress, int32 bitsAddress);
	int32 scriptGetFrequency(int32 id);
	int32 scriptGetFrequencyIndex(int32 index);
	int32 scriptSetFrequency(int32 id, int32 frequency);
	int32 scriptSetFrequencyIndex(int32 index, int32 frequency);
	int32 scriptGetMaxBuffers();
	int32 scriptSetMaxBuffers(int32 count);
	int32 scriptPauseAudio(int32 pause, int32 cd);
	int32 scriptCheckCDIdentity(int32 nameId, int32 flag);
	int32 scriptPlayCDTrack(int32 track, int32 script);
	int32 scriptStopCDTrack();
	int32 scriptNumCDTracks();
	int32 scriptCDTrackLen(int32 track);
	int32 scriptSetCDVolume(int32 volume);
	int32 scriptGetCDVolume();
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_MOL_WAVEPLAY_H
