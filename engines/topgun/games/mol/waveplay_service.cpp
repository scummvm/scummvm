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

uint32 WavePlayPlugin::elapsedSince(uint32 now, uint32 then) const {
	if (then > now)
		return now - 1 - then;

	return now - then;
}

void WavePlayPlugin::tick() {
	if (_context->paused != 0)
		return;

	uint32 now = g_system->getMillis();

	if (elapsedSince(now, _lastServiceTime) < kWavePlayServiceInterval)
		return;

	_lastServiceTime = now;

	if (_context->cdLength != 0)
		serviceCdTrack();

	if (_context->cacheCount != 0)
		serviceCacheList();

	if (_context->activeSlots == 0)
		return;

	for (uint32 slot = 0; _context->maxBuffers > slot; slot++)
		serviceSlot(slot, now);
}

void WavePlayPlugin::serviceCdTrack() {
	uint32 elapsed = elapsedSince(g_system->getMillis(), _context->cdStartTime);

	if (_context->cdLength > elapsed)
		return;

	scriptStopCDTrack();

	if (_context->cdScript != 0) {
		_host->runMessage(_context->cdScript, nullptr, 0);
		_context->cdScript = 0;
	}
}

void WavePlayPlugin::serviceCacheList() {
	uint32 now = g_system->getMillis();
	uint32 expired = 0;

	for (uint32 i = 0; _context->cacheCount > i; i++) {
		if (elapsedSince(now, _context->cacheList[i].time) < kWavePlayCacheLifetime)
			break;

		int32 index = _context->cacheList[i].entry;
		WaveEntry *entry = findEntry(index);

		if (!entry) {
			warning("WavePlayPlugin::serviceCacheList(): the listed wave %d does not exist", index);
			expired++;
			continue;
		}

		for (uint32 j = 0; _context->maxBuffers > j; j++) {
			entry = findEntry(index);

			if (!entry)
				break;

			if (entry->id == _context->slots[j].id) {
				scriptStopWaveIndex(j);
				break;
			}
		}

		releaseEntryData(index);

		entry = findEntry(index);

		if (entry)
			*entry = WaveEntry();

		expired++;
	}

	if (expired == 0)
		return;

	uint32 remaining = _context->cacheCount - expired;
	uint32 i;

	for (i = 0; remaining > i; i++) {
		_context->cacheList[i].entry = _context->cacheList[i + expired].entry;
		_context->cacheList[i].time = _context->cacheList[i + expired].time;

		WaveEntry *moved = findEntry(_context->cacheList[i].entry);

		if (moved)
			moved->cachePosition = i;
	}

	for (uint32 j = i; j < i + expired; j++)
		_context->cacheList[j].entry = -1;

	_context->cacheCount -= expired;
}

void WavePlayPlugin::serviceSlot(uint32 slot, uint32 now) {
	WaveSlot &entry = _context->slots[slot];

	if (!entry.buffer || entry.paused != 0)
		return;

	uint32 staticSize;

	if (entry.fileHandle != 0)
		staticSize = entry.total;
	else
		staticSize = entry.total - kWavePlayHeaderSize;

	if (entry.bufferSize == staticSize) {
		uint32 status;

		if (!entry.buffer->getStatus(status))
			return;

		if (status != kMolSoundDriverStatusPlaying && entry.loop == 0)
			scriptStopWaveIndex(slot);

		return;
	}

	if (elapsedSince(now, entry.lastServiceTime) < kWavePlayStreamInterval)
		return;

	entry.lastServiceTime = now;

	serviceStreamSlot(slot);
}

void WavePlayPlugin::serviceStreamSlot(uint32 slot) {
	WaveSlot &entry = _context->slots[slot];
	uint32 playCursor;
	uint32 writeCursor;
	byte *first;
	byte *second;
	uint32 firstBytes;
	uint32 secondBytes;

	if (!entry.buffer->getCurrentPosition(playCursor, writeCursor))
		return;

	if (entry.writePosition == playCursor)
		return;

	uint32 freeBytes;

	if (entry.writePosition < playCursor)
		freeBytes = playCursor - entry.writePosition;
	else
		freeBytes = playCursor + entry.bufferSize - entry.writePosition;

	if (entry.draining != 0) {
		if (entry.buffer->lockRegion(entry.writePosition, freeBytes, first, firstBytes, second, secondBytes)) {
			if (firstBytes != 0)
				memset(first, 0, firstBytes);

			if (secondBytes != 0)
				memset(second, 0, secondBytes);

			entry.buffer->unlockRegion();
			entry.played += freeBytes;
			entry.writePosition = playCursor;

			if (entry.played >= entry.total)
				scriptStopWaveIndex(slot);
		}

		return;
	}

	if (entry.position < entry.total) {
		if (freeBytes < kWavePlayRingMinimum)
			return;

		uint32 count = entry.total - entry.position;

		if (count >= freeBytes)
			count = freeBytes;

		uint32 chunk = count;

		if (entry.streaming != 0 && (uint32)(kWavePlayStreamChunk << entry.shift) < count)
			chunk = kWavePlayStreamChunk << entry.shift;

		entry.played += chunk;

		if (entry.buffer->lockRegion(entry.writePosition, chunk, first, firstBytes, second, secondBytes)) {
			uint32 advanced = streamSegment(slot, first, firstBytes);

			entry.position += advanced;
			entry.writePosition += advanced;

			if (entry.bufferSize <= entry.writePosition)
				entry.writePosition = 0;

			if (secondBytes != 0) {
				advanced = streamSegment(slot, second, secondBytes);
				entry.position += advanced;
				entry.writePosition = secondBytes;
			}

			entry.buffer->unlockRegion();

			if (entry.position >= entry.total && entry.loop == 0)
				entry.draining = 1;
		} else {
			warning("WavePlayPlugin::serviceStreamSlot(): the sound buffer of the slot %u cannot be locked", slot);
		}

		return;
	}

	if (entry.loop != 0) {
		if (entry.fileHandle != 0) {
			WaveEntry *wave = findEntry(entry.tableIndex);

			if (wave) {
				_host->mmioSeek(entry.fileHandle, wave->consumed, SEEK_SET);
				entry.position = wave->consumed;
				entry.sourcePosition = wave->consumed;
			}
		} else {
			entry.position = kWavePlayHeaderSize;
			entry.sourcePosition = kWavePlayHeaderSize;
		}

		memset(entry.imaState, 0, sizeof(entry.imaState));
	}
}

uint32 WavePlayPlugin::streamSegment(uint32 slot, byte *destination, uint32 length) {
	WaveSlot &entry = _context->slots[slot];
	WaveEntry *wave = findEntry(entry.tableIndex);

	if (!wave) {
		warning("WavePlayPlugin::streamSegment(): the wave %d of the slot %u does not exist", entry.tableIndex, slot);
		return 0;
	}

	if (entry.streaming != 0) {
		uint32 count = length >> entry.shift;
		uint32 consumed;

		if (count > entry.temp.size()) {
			warning("WavePlayPlugin::streamSegment(): %u bytes do not fit in the %u byte staging block", count, entry.temp.size());
			count = entry.temp.size();
		}

		if (entry.preload != 0) {
			uint32 start = entry.sourcePosition - kWavePlayHeaderSize;

			if (start > wave->cache.size() || count > wave->cache.size() - start) {
				warning("WavePlayPlugin::streamSegment(): the wave %d holds %u bytes, %u are needed from %u", entry.tableIndex, wave->cache.size(), count, start);
				count = (start > wave->cache.size()) ? 0 : wave->cache.size() - start;
			}

			memcpy(entry.temp.data(), wave->cache.data() + start, count);
			consumed = decodeIma(entry.imaState, destination, length, entry.temp.data(), count, entry.stereo != 0);
		} else {
			int32 read;

			if (entry.fileHandle != 0) {
				_host->mmioSeek(entry.fileHandle, entry.sourcePosition + wave->consumed, SEEK_SET);
				read = _host->mmioRead(entry.fileHandle, entry.temp.data(), count);
			} else {
				read = _host->readResourceData(entry.id, entry.temp.data(), count, entry.sourcePosition + wave->reserved);
			}

			if (read < 0) {
				warning("WavePlayPlugin::streamSegment(): the wave %d could not be read", entry.tableIndex);
				read = 0;
			}

			consumed = decodeIma(entry.imaState, destination, length, entry.temp.data(), read, entry.stereo != 0);
		}

		entry.sourcePosition += consumed;

		return consumed << entry.shift;
	}

	if (entry.preload != 0) {
		uint32 start = entry.position - kWavePlayHeaderSize;

		if (start > wave->cache.size() || length > wave->cache.size() - start) {
			warning("WavePlayPlugin::streamSegment(): the wave %d holds %u bytes, %u are needed from %u", entry.tableIndex, wave->cache.size(), length, start);
			length = (start > wave->cache.size()) ? 0 : wave->cache.size() - start;
		}

		memcpy(destination, wave->cache.data() + start, length);

		return length;
	}

	if (entry.fileHandle != 0) {
		_host->mmioSeek(entry.fileHandle, entry.position + wave->consumed, SEEK_SET);

		int32 read = _host->mmioRead(entry.fileHandle, destination, length);

		if (read < 0) {
			warning("WavePlayPlugin::streamSegment(): the wave %d could not be read", entry.tableIndex);
			return 0;
		}

		return read;
	}

	return _host->readResourceData(entry.id, destination, length, entry.position + wave->reserved);
}

} // End of namespace Topgun
