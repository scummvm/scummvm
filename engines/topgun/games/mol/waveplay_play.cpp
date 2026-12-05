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

#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "topgun/games/mol/waveplay.h"

namespace Topgun {

int32 WavePlayPlugin::scriptInitWavePlay() {
	if (_context->sound)
		return 1;

	_context->sound = MolSoundDriverDevice::create(_host->soundDriverRegistry());

	if (!_context->sound)
		return 0;

	if (!_context->sound->setCooperativeLevel(kWavePlayCooperativeLevelPriority))
		return 0;

	_context->primary = _context->sound->createSoundBuffer(kWavePlayPrimaryFlags, 0, nullptr);

	if (_context->primary) {
		_context->primary->getVolume(_context->primaryVolume);
		_context->primary->getPan(_context->primaryPan);
	}

	_context->cdVolume = scriptGetCDVolume();

	return 1;
}

int32 WavePlayPlugin::scriptDeInitWavePlay() {
	if (!_context->sound)
		return 0;

	if (_context->primary) {
		_context->primary->setVolume(_context->primaryVolume);
		_context->primary->setPan(_context->primaryPan);
		delete _context->primary;
		_context->primary = nullptr;
	}

	scriptSetCDVolume(_context->cdVolume);

	_context->sound->release();
	_context->sound = nullptr;

	return 1;
}

int32 WavePlayPlugin::scriptGetObject() {
	if (_context->sound)
		return _context->sound->object();

	return 0;
}

int32 WavePlayPlugin::findSlotById(int32 id) {
	for (uint32 i = 0; _context->maxBuffers > i; i++) {
		if (_context->slots[i].buffer && _context->slots[i].id == id)
			return i;
	}

	return -1;
}

int32 WavePlayPlugin::findSlotByFileHandle(uint32 handle) {
	for (uint32 i = 0; _context->maxBuffers > i; i++) {
		if (_context->slots[i].buffer && _context->slots[i].fileHandle == handle)
			return i;
	}

	return -1;
}

int32 WavePlayPlugin::runCompletionScript(uint32 slot) {
	if (_context->slots[slot].script == 0)
		return 0;

	int32 argument = _context->slots[slot].id;

	return _host->runMessage(_context->slots[slot].script, &argument, 1);
}

void WavePlayPlugin::clearSlot(uint32 slot) {
	Common::Array<byte> temp = _context->slots[slot].temp;

	_context->slots[slot] = WaveSlot();
	_context->slots[slot].temp = temp;
}

bool WavePlayPlugin::releaseSlotBuffer(uint32 slot) {
	WaveSlot &entry = _context->slots[slot];

	if (!entry.buffer) {
		warning("WavePlayPlugin::releaseSlotBuffer(): the slot %u has no buffer", slot);
		return false;
	}

	_context->activeSlots--;

	bool result = entry.buffer->stop();

	delete entry.buffer;
	entry.buffer = nullptr;

	return result;
}

int32 WavePlayPlugin::createBufferForEntry(int32 entry, uint32 flags, int16 priority) {
	int32 victim = -1;
	int16 lowest = 0x7FFF;
	uint32 i;

	for (i = 0; _context->maxBuffers > i && _context->slots[i].buffer; i++) {
		if (_context->slots[i].priority < priority && _context->slots[i].priority < lowest) {
			lowest = _context->slots[i].priority;
			victim = i;
		}
	}

	if (_context->maxBuffers == i) {
		if (victim == -1)
			return -1;

		i = victim;
	}

	if (_context->slots[i].buffer)
		scriptStopWaveIndex(i);

	WaveEntry *wave = findEntry(entry);

	if (!wave || !_context->sound) {
		warning("WavePlayPlugin::createBufferForEntry(): the wave %d cannot be played", entry);
		return -1;
	}

	if (_context->slots[i].buffer) {
		delete _context->slots[i].buffer;
		_context->slots[i].buffer = nullptr;
	}

	_context->slots[i].buffer = _context->sound->createSoundBuffer(flags, wave->bufferSize, &wave->format);

	if (!_context->slots[i].buffer)
		return -1;

	return i;
}

void WavePlayPlugin::saveSlotCursors(uint32 slot) {
	WaveSlot &entry = _context->slots[slot];

	entry.buffer->getCurrentPosition(entry.savedPlayCursor, entry.savedWriteCursor);
	entry.paused = 1;
}

void WavePlayPlugin::startSlot(uint32 slot) {
	WaveSlot &entry = _context->slots[slot];

	if (_context->paused != 0) {
		saveSlotCursors(slot);
		return;
	}

	if (entry.position < entry.total || entry.loop != 0) {
		entry.buffer->play(true);
		entry.loopPlay = 1;
	} else {
		entry.buffer->play(false);
		entry.loopPlay = 0;
	}

	entry.active = 1;
	entry.paused = 0;
	_context->activeSlots++;
}

void WavePlayPlugin::listCachedEntry(int32 entry, bool cache) {
	if (!cache)
		return;

	WaveEntry *wave = findEntry(entry);

	if (!wave)
		return;

	if (wave->cachePosition < 0) {
		for (int32 i = 0; i < kWavePlayCacheListSize; i++) {
			if (_context->cacheList[i].entry < 0) {
				_context->cacheList[i].entry = entry;
				_context->cacheList[i].time = g_system->getMillis();
				wave->cachePosition = i;
				_context->cacheCount++;
				return;
			}
		}

		return;
	}

	if (_context->cacheCount == 0) {
		warning("WavePlayPlugin::listCachedEntry(): the wave %d is listed in an empty list", entry);
		return;
	}

	for (uint32 j = wave->cachePosition; _context->cacheCount - 1 > j; j++) {
		_context->cacheList[j].entry = _context->cacheList[j + 1].entry;
		_context->cacheList[j].time = _context->cacheList[j + 1].time;

		WaveEntry *moved = findEntry(_context->cacheList[j].entry);

		if (moved)
			moved->cachePosition = j;
	}

	_context->cacheList[_context->cacheCount - 1].entry = entry;
	_context->cacheList[_context->cacheCount - 1].time = g_system->getMillis();
	wave->cachePosition = _context->cacheCount - 1;
}

uint32 WavePlayPlugin::decodeIma(byte *state, byte *destination, uint32 destinationSize, const byte *source, uint32 count, bool stereo) {
	uint32 needed = count * 4;

	if (needed <= destinationSize)
		return _host->imaToPcm(state, destination, source, count, stereo);

	warning("WavePlayPlugin::decodeIma(): %u decoded bytes do not fit in %u", needed, destinationSize);

	Common::Array<byte> scratch;

	scratch.resize(needed);

	uint32 consumed = _host->imaToPcm(state, scratch.data(), source, count, stereo);

	memcpy(destination, scratch.data(), destinationSize);

	return consumed;
}

int32 WavePlayPlugin::scriptPlayWave(int32 id, int32 volume, int32 pan, int32 loop, int32 script, int32 priority, int32 restart, int32 preDecode, int32 cache) {
	int32 entryIndex = scriptLoadWave(id, preDecode);

	if (entryIndex < 0)
		return -1;

	int16 slotPriority;

	if (priority != 0)
		slotPriority = (int16)priority;
	else
		slotPriority = (int16)findEntry(entryIndex)->priority;

	int32 slotIndex = findSlotById(id);

	if (slotIndex >= 0 && restart != 0) {
		_context->slots[slotIndex].buffer->stop();
		_context->slots[slotIndex].buffer->setCurrentPosition(0);
	} else {
		slotIndex = createBufferForEntry(entryIndex, kWavePlayBufferFlags, slotPriority);

		if (slotIndex < 0)
			return -1;
	}

	WaveEntry *entry = findEntry(entryIndex);

	if (!entry) {
		warning("WavePlayPlugin::scriptPlayWave(): the wave %d was unloaded while its sound was created", id);
		return -1;
	}

	WaveSlot &slot = _context->slots[slotIndex];

	slot.id = id;
	slot.fileHandle = 0;
	slot.total = entry->size + kWavePlayHeaderSize;
	slot.bufferSize = entry->bufferSize;
	slot.writePosition = 0;
	slot.played = 0;
	slot.position = entry->consumed;
	slot.streaming = entry->streaming;
	slot.preload = entry->preload;
	slot.loop = loop;
	slot.draining = 0;
	slot.script = script;
	slot.tableIndex = entryIndex;
	slot.lastServiceTime = 0;

	if (slot.streaming != 0) {
		slot.stereo = (entry->format.channels == 2) ? 1 : 0;
		slot.shift = (entry->format.bitsPerSample == 16) ? 2 : 1;

		if (slot.temp.empty())
			slot.temp.resize(kWavePlayStreamChunk);

		slot.sourceEnd = (entry->size >> slot.shift) + kWavePlayHeaderSize;
		slot.sourcePosition = entry->consumed;
		slot.position = ((entry->consumed - kWavePlayHeaderSize) << slot.shift) + kWavePlayHeaderSize;
		memset(slot.imaState, 0, sizeof(slot.imaState));
	}

	scriptSetVolumeIndex(slotIndex, volume);
	scriptSetPanIndex(slotIndex, pan);

	byte *first;
	byte *second;
	uint32 firstBytes;
	uint32 secondBytes;

	if (slot.buffer->lockRegion(0, slot.bufferSize, first, firstBytes, second, secondBytes)) {
		if (slot.streaming != 0) {
			uint32 count = slot.bufferSize >> slot.shift;

			if (count > entry->cache.size()) {
				warning("WavePlayPlugin::scriptPlayWave(): the wave %d holds %u bytes, %u are needed", id, entry->cache.size(), count);
				count = entry->cache.size();
			}

			decodeIma(slot.imaState, first, firstBytes, entry->cache.data(), count, slot.stereo != 0);
		} else {
			uint32 count = slot.bufferSize;

			if (count > entry->cache.size()) {
				warning("WavePlayPlugin::scriptPlayWave(): the wave %d holds %u bytes, %u are needed", id, entry->cache.size(), count);
				count = entry->cache.size();
			}

			memcpy(first, entry->cache.data(), count);
		}

		slot.buffer->unlockRegion();
		startSlot(slotIndex);
	} else {
		warning("WavePlayPlugin::scriptPlayWave(): the sound buffer of the wave %d cannot be locked", id);
	}

	listCachedEntry(entryIndex, cache != 0);

	return slotIndex;
}

int32 WavePlayPlugin::scriptPlayWaveFile(int32 index, int32 volume, int32 pan, int32 loop, int32 script, int32 priority, int32 restart) {
	uint32 entryIndex = (uint32)index;

	if (_context->waves.size() <= entryIndex)
		return -1;

	if (_context->waves[entryIndex].fileHandle == 0)
		return -1;

	int16 slotPriority;

	if (priority != 0)
		slotPriority = (int16)priority;
	else
		slotPriority = (int16)_context->waves[entryIndex].priority;

	int32 slotIndex = findSlotByFileHandle(_context->waves[entryIndex].fileHandle);

	if (slotIndex >= 0 && restart != 0) {
		_context->slots[slotIndex].buffer->stop();
		_context->slots[slotIndex].buffer->setCurrentPosition(0);
	} else {
		slotIndex = createBufferForEntry(entryIndex, kWavePlayBufferFlags, slotPriority);

		if (slotIndex < 0)
			return -1;
	}

	WaveEntry *entry = findEntry(entryIndex);

	if (!entry) {
		warning("WavePlayPlugin::scriptPlayWaveFile(): the wave %u was unloaded while its sound was created", entryIndex);
		return -1;
	}

	WaveSlot &slot = _context->slots[slotIndex];

	slot.id = 0;
	slot.fileHandle = entry->fileHandle;
	slot.total = entry->size;
	slot.bufferSize = entry->bufferSize;
	slot.writePosition = 0;
	slot.played = 0;
	slot.position = entry->consumed;
	slot.streaming = entry->streaming;
	slot.preload = entry->preload;
	slot.loop = loop;
	slot.draining = 0;
	slot.script = script;
	slot.tableIndex = entryIndex;
	slot.lastServiceTime = 0;

	if (slot.streaming != 0) {
		slot.stereo = (entry->format.channels == 2) ? 1 : 0;
		slot.shift = (entry->format.bitsPerSample == 16) ? 2 : 1;

		if (slot.temp.empty())
			slot.temp.resize(kWavePlayStreamChunk);

		slot.sourceEnd = entry->size >> slot.shift;
		slot.sourcePosition = entry->consumed;
		slot.position = entry->consumed << slot.shift;
		memset(slot.imaState, 0, sizeof(slot.imaState));
	}

	scriptSetVolumeIndex(slotIndex, volume);
	scriptSetPanIndex(slotIndex, pan);

	byte *first;
	byte *second;
	uint32 firstBytes;
	uint32 secondBytes;

	if (slot.buffer->lockRegion(0, slot.bufferSize, first, firstBytes, second, secondBytes)) {
		if (slot.streaming != 0) {
			uint32 count = slot.bufferSize >> slot.shift;

			_host->mmioRead(slot.fileHandle, slot.temp.data(), count);
			decodeIma(slot.imaState, first, firstBytes, slot.temp.data(), count, slot.stereo != 0);
			slot.position += count;
		} else {
			_host->mmioRead(slot.fileHandle, first, slot.bufferSize);
			slot.position += slot.bufferSize;
		}

		slot.buffer->unlockRegion();
		startSlot(slotIndex);
	} else {
		warning("WavePlayPlugin::scriptPlayWaveFile(): the sound buffer of the wave %u cannot be locked", entryIndex);
	}

	return slotIndex;
}

int32 WavePlayPlugin::scriptStopWave(int32 id) {
	if (id != 0) {
		int32 slotIndex = findSlotById(id);

		if (slotIndex < 0)
			return 0;

		if (runCompletionScript(slotIndex) != 0) {
			if (_context->slots[slotIndex].fileHandle != 0)
				return scriptUnloadWaveFile(_context->slots[slotIndex].tableIndex);

			return scriptUnloadWave(_context->slots[slotIndex].id);
		}

		bool result = releaseSlotBuffer(slotIndex);

		clearSlot(slotIndex);

		return result ? 1 : 0;
	}

	for (uint32 i = 0; ; i++) {
		if (_context->maxBuffers <= i)
			return 1;

		if (!_context->slots[i].buffer)
			continue;

		if (runCompletionScript(i) != 0) {
			if (_context->slots[i].fileHandle != 0)
				return scriptUnloadWaveFile(_context->slots[i].tableIndex);

			return scriptUnloadWave(_context->slots[i].id);
		}

		releaseSlotBuffer(i);
		clearSlot(i);
	}
}

int32 WavePlayPlugin::scriptStopWaveIndex(int32 index) {
	uint32 slotIndex = (uint32)index;

	if (_context->maxBuffers < slotIndex)
		return 0;

	if (slotIndex >= kWavePlayMaxBuffers) {
		warning("WavePlayPlugin::scriptStopWaveIndex(): the slot %u does not exist", slotIndex);
		return 0;
	}

	if (!_context->slots[slotIndex].buffer)
		return 0;

	runCompletionScript(slotIndex);

	bool result = releaseSlotBuffer(slotIndex);

	if (_context->slots[slotIndex].fileHandle != 0) {
		scriptUnloadWaveFile(_context->slots[slotIndex].tableIndex);
		_context->slots[slotIndex].fileHandle = 0;
	}

	clearSlot(slotIndex);

	return result ? 1 : 0;
}

int32 WavePlayPlugin::scriptGetVolume(int32 id) {
	int32 volume;

	if (id != 0) {
		int32 slotIndex = findSlotById(id);

		if (slotIndex < 0)
			return 0;

		if (!_context->slots[slotIndex].buffer->getVolume(volume))
			return -1;

		return volume + kWavePlayVolumeBias;
	}

	if (!_context->primary || !_context->primary->getVolume(volume))
		return -1;

	return volume + kWavePlayVolumeBias;
}

int32 WavePlayPlugin::scriptGetVolumeIndex(int32 index) {
	uint32 slotIndex = (uint32)index;
	int32 volume;

	if (_context->maxBuffers < slotIndex)
		return 0;

	if (slotIndex >= kWavePlayMaxBuffers || !_context->slots[slotIndex].buffer) {
		warning("WavePlayPlugin::scriptGetVolumeIndex(): the slot %u has no buffer", slotIndex);
		return -1;
	}

	if (!_context->slots[slotIndex].buffer->getVolume(volume))
		return -1;

	return volume + kWavePlayVolumeBias;
}

int32 WavePlayPlugin::scriptSetVolume(int32 id, int32 volume) {
	if (id != 0) {
		int32 slotIndex = findSlotById(id);

		return (slotIndex >= 0 && _context->slots[slotIndex].buffer->setVolume(volume - kWavePlayVolumeBias)) ? 1 : 0;
	}

	return (_context->primary && _context->primary->setVolume(volume - kWavePlayVolumeBias)) ? 1 : 0;
}

int32 WavePlayPlugin::scriptSetVolumeIndex(int32 index, int32 volume) {
	uint32 slotIndex = (uint32)index;

	if (_context->maxBuffers < slotIndex)
		return 0;

	if (slotIndex >= kWavePlayMaxBuffers) {
		warning("WavePlayPlugin::scriptSetVolumeIndex(): the slot %u does not exist", slotIndex);
		return 0;
	}

	if (_context->slots[slotIndex].buffer)
		return _context->slots[slotIndex].buffer->setVolume(volume - kWavePlayVolumeBias) ? 1 : 0;

	return 0;
}

int32 WavePlayPlugin::scriptGetPan(int32 id) {
	int32 pan;

	if (id != 0) {
		int32 slotIndex = findSlotById(id);

		if (slotIndex < 0)
			return 0;

		if (!_context->slots[slotIndex].buffer->getPan(pan))
			return kWavePlayPanFailure;

		return pan;
	}

	if (!_context->primary || !_context->primary->getPan(pan))
		return kWavePlayPanFailure;

	return pan;
}

int32 WavePlayPlugin::scriptGetPanIndex(int32 index) {
	uint32 slotIndex = (uint32)index;
	int32 pan;

	if (_context->maxBuffers < slotIndex)
		return 0;

	if (slotIndex >= kWavePlayMaxBuffers || !_context->slots[slotIndex].buffer) {
		warning("WavePlayPlugin::scriptGetPanIndex(): the slot %u has no buffer", slotIndex);
		return kWavePlayPanFailure;
	}

	if (!_context->slots[slotIndex].buffer->getPan(pan))
		return kWavePlayPanFailure;

	return pan;
}

int32 WavePlayPlugin::scriptSetPan(int32 id, int32 pan) {
	if (id != 0) {
		int32 slotIndex = findSlotById(id);

		return (slotIndex >= 0 && _context->slots[slotIndex].buffer->setPan(pan)) ? 1 : 0;
	}

	return (_context->primary && _context->primary->setPan(pan)) ? 1 : 0;
}

int32 WavePlayPlugin::scriptSetPanIndex(int32 index, int32 pan) {
	uint32 slotIndex = (uint32)index;

	if (_context->maxBuffers < slotIndex)
		return 0;

	if (slotIndex >= kWavePlayMaxBuffers) {
		warning("WavePlayPlugin::scriptSetPanIndex(): the slot %u does not exist", slotIndex);
		return 0;
	}

	if (_context->slots[slotIndex].buffer)
		return _context->slots[slotIndex].buffer->setPan(pan) ? 1 : 0;

	return 0;
}

int32 WavePlayPlugin::scriptGetFormatPrimary(int32 channelsAddress, int32 rateAddress, int32 bitsAddress) {
	WaveFormat format;

	if (!_context->primary)
		return 0;

	if (!_context->primary->getFormat(format))
		return 0;

	_host->writeAddress(channelsAddress, format.channels);
	_host->writeAddress(rateAddress, format.sampleRate);
	_host->writeAddress(bitsAddress, format.bitsPerSample);

	return 1;
}

int32 WavePlayPlugin::scriptSetFormatPrimary(int32 channels, int32 rate, int32 bits) {
	WaveFormat format;

	if (!_context->primary)
		return 0;

	if (!_context->primary->getFormat(format))
		return 0;

	format.channels = (uint16)channels;
	format.sampleRate = rate;
	format.blockAlign = (uint16)((uint32)(channels * bits) >> 3);
	format.averageBytesPerSecond = rate * format.blockAlign;
	format.bitsPerSample = (uint16)bits;

	return _context->primary->setFormat(format) ? 1 : 0;
}

int32 WavePlayPlugin::scriptGetFormat(int32 id, int32 channelsAddress, int32 rateAddress, int32 bitsAddress) {
	int32 entryIndex = findLoadedEntryById(id);

	if (entryIndex < 0)
		return 0;

	const WaveEntry &entry = _context->waves[entryIndex];

	_host->writeAddress(channelsAddress, entry.format.channels);
	_host->writeAddress(rateAddress, entry.format.sampleRate);
	_host->writeAddress(bitsAddress, entry.format.bitsPerSample);

	return 1;
}

int32 WavePlayPlugin::scriptGetFrequency(int32 id) {
	uint32 frequency;
	int32 slotIndex = findSlotById(id);

	if (slotIndex < 0)
		return 0;

	if (!_context->slots[slotIndex].buffer->getFrequency(frequency))
		return 0;

	return frequency;
}

int32 WavePlayPlugin::scriptGetFrequencyIndex(int32 index) {
	uint32 slotIndex = (uint32)index;
	uint32 frequency;

	if (_context->maxBuffers < slotIndex)
		return 0;

	if (slotIndex >= kWavePlayMaxBuffers || !_context->slots[slotIndex].buffer) {
		warning("WavePlayPlugin::scriptGetFrequencyIndex(): the slot %u has no buffer", slotIndex);
		return 0;
	}

	if (!_context->slots[slotIndex].buffer->getFrequency(frequency))
		return 0;

	return frequency;
}

int32 WavePlayPlugin::scriptSetFrequency(int32 id, int32 frequency) {
	int32 slotIndex = findSlotById(id);

	return (slotIndex >= 0 && _context->slots[slotIndex].buffer->setFrequency((uint32)frequency)) ? 1 : 0;
}

int32 WavePlayPlugin::scriptSetFrequencyIndex(int32 index, int32 frequency) {
	uint32 slotIndex = (uint32)index;

	if (_context->maxBuffers < slotIndex)
		return 0;

	if (slotIndex >= kWavePlayMaxBuffers || !_context->slots[slotIndex].buffer) {
		warning("WavePlayPlugin::scriptSetFrequencyIndex(): the slot %u has no buffer", slotIndex);
		return 0;
	}

	return _context->slots[slotIndex].buffer->setFrequency((uint32)frequency) ? 1 : 0;
}

int32 WavePlayPlugin::scriptGetMaxBuffers() {
	return _context->maxBuffers;
}

int32 WavePlayPlugin::scriptSetMaxBuffers(int32 count) {
	uint32 limit = (uint32)count;

	if (limit > kWavePlayMaxBuffers) {
		warning("WavePlayPlugin::scriptSetMaxBuffers(): %u buffers are more than the %u that exist", limit, (uint32)kWavePlayMaxBuffers);
		return 0;
	}

	if (_context->maxBuffers > limit) {
		for (uint32 i = limit - 1; _context->maxBuffers > i; i++)
			scriptStopWaveIndex(i);
	}

	_context->maxBuffers = limit;

	return limit;
}

int32 WavePlayPlugin::scriptPauseAudio(int32 pause, int32 cd) {
	_context->paused = pause;

	if (pause != 0) {
		for (uint32 i = 0; _context->maxBuffers > i; i++) {
			if (_context->slots[i].paused == 0 && _context->slots[i].buffer) {
				saveSlotCursors(i);
				_context->slots[i].buffer->stop();
			}
		}

		if (_context->cdLength != 0 && cd != 0) {
			uint32 now = g_system->getMillis();
			uint32 elapsed;

			if (_context->cdStartTime >= now)
				elapsed = now - 1 - _context->cdStartTime;
			else
				elapsed = now - _context->cdStartTime;

			if (_context->cdLength > elapsed) {
				_context->cdLength -= elapsed;
				_context->cdPausePosition = _host->audioCdPosition();
				_host->audioCdStop();
				return 0;
			}

			return scriptStopCDTrack();
		}

		return 0;
	}

	for (uint32 i = 0; _context->maxBuffers > i; i++) {
		if (_context->slots[i].paused != 0 && _context->slots[i].buffer) {
			_context->slots[i].buffer->setCurrentPosition(_context->slots[i].savedPlayCursor);
			_context->slots[i].paused = 0;
			_context->slots[i].buffer->play(_context->slots[i].loopPlay != 0);
		}
	}

	if (_context->cdLength != 0 && cd != 0) {
		_host->audioCdPlay(_context->cdPausePosition);
		_context->cdStartTime = g_system->getMillis();
	}

	return 0;
}

int32 WavePlayPlugin::scriptCheckCDIdentity(int32, int32) {
	warning("WavePlayPlugin::scriptCheckCDIdentity(): the function 'DSCheckCDIdentity' is not implemented");
	return 0;
}

int32 WavePlayPlugin::scriptPlayCDTrack(int32 track, int32 script) {
	_context->cdLength = _host->audioCdTrackLength(track);
	_context->cdStartTime = g_system->getMillis();
	_context->cdScript = script;

	if (_host->audioCdPlay((uint32)(track & 0xFF) << 24))
		return 0;

	return kWavePlayMciInvalidDevice;
}

int32 WavePlayPlugin::scriptStopCDTrack() {
	_context->cdLength = 0;
	_host->audioCdStop();

	return 0;
}

int32 WavePlayPlugin::scriptNumCDTracks() {
	return _host->audioCdTrackCount();
}

int32 WavePlayPlugin::scriptCDTrackLen(int32 track) {
	return _host->audioCdTrackLength(track);
}

int32 WavePlayPlugin::scriptSetCDVolume(int32 volume) {
	uint32 value = (uint32)volume;

	if (value > kWavePlayCdVolumeMaximum)
		return 0;

	byte level = (byte)(int64)((double)value / TG_WAVEPLAY_CD_VOLUME_STEP);
	uint32 channel = level | (level << 8);

	return _host->audioCdSetVolume((channel << 16) | channel) ? 1 : 0;
}

int32 WavePlayPlugin::scriptGetCDVolume() {
	uint32 volume = _host->audioCdGetVolume();

	return (int32)(int64)((double)(byte)volume * TG_WAVEPLAY_CD_VOLUME_STEP);
}

} // End of namespace Topgun
