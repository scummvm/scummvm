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
#include "common/textconsole.h"
#include "common/util.h"

#include "topgun/games/mol/waveplay.h"

namespace Topgun {

WaveEntry *WavePlayPlugin::findEntry(int32 index) {
	if (index < 0 || (uint32)index >= _context->waves.size())
		return nullptr;

	return &_context->waves[index];
}

int32 WavePlayPlugin::findLoadedEntryById(int32 id) {
	for (uint32 i = 0; _context->waves.size() > i; i++) {
		if (_context->waves[i].fileHandle == 0 && _context->waves[i].id == id)
			return i;
	}

	return kWavePlayNoEntry;
}

int32 WavePlayPlugin::allocWaveEntry() {
	for (uint32 i = 0; _context->waves.size() > i; i++) {
		if (_context->waves[i].id == 0 && _context->waves[i].fileHandle == 0)
			return i;
	}

	_context->waves.push_back(WaveEntry());

	return _context->waves.size() - 1;
}

void WavePlayPlugin::releaseEntryData(uint32 index) {
	WaveEntry *entry = findEntry(index);

	if (!entry)
		return;

	entry->cache.clear();

	if (entry->fileHandle != 0) {
		_host->mmioClose(entry->fileHandle);
		entry->fileHandle = 0;
	}
}

int32 WavePlayPlugin::scriptLoadWave(int32 id, int32 preDecode) {
	int32 index = findLoadedEntryById(id);

	if (index >= 0)
		return index;

	index = allocWaveEntry();

	if (index < 0)
		return -1;

	_context->waves[index].reserved = 0;

	byte header[kWavePlayHeaderSize];

	if (_host->readResourceData(id, header, kWavePlayHeaderSize, 0) == 0)
		return -1;

	uint32 sourceSize = READ_LE_UINT32(header);
	byte preload = header[4];
	byte adpcm = header[6];
	uint16 priority = READ_LE_UINT16(header + 8);
	WaveFormat format;

	format.tag = READ_LE_UINT16(header + 16);
	format.channels = READ_LE_UINT16(header + 18);
	format.sampleRate = READ_LE_UINT32(header + 20);
	format.averageBytesPerSecond = READ_LE_UINT32(header + 24);
	format.blockAlign = READ_LE_UINT16(header + 28);
	format.bitsPerSample = READ_LE_UINT16(header + 30);

	uint32 shift = (format.bitsPerSample == 16) ? 2 : 1;
	uint32 limit;

	if (preload != 0) {
		if (adpcm != 0)
			limit = sourceSize << shift;
		else
			limit = sourceSize;
	} else {
		limit = ((uint32)(format.bitsPerSample >> 3) * format.sampleRate * 2) & 0xFFFFE000;
	}

	if (adpcm != 0) {
		if ((sourceSize << shift) < limit)
			limit = sourceSize << shift;

		limit >>= shift;
	} else if (sourceSize < limit) {
		limit = sourceSize;
	}

	WaveEntry &entry = _context->waves[index];

	entry.id = id;
	entry.fileHandle = 0;

	if (adpcm != 0)
		entry.size = sourceSize << shift;
	else
		entry.size = sourceSize;

	bool decodeWhole = (preload != 0 && adpcm != 0 && preDecode != 0);

	if (decodeWhole) {
		entry.cacheSize = entry.size;
		entry.streaming = 0;
	} else {
		entry.cacheSize = limit;
		entry.streaming = adpcm;
	}

	entry.preload = preload;
	entry.priority = priority;
	entry.format = format;
	entry.consumed = kWavePlayHeaderSize;

	uint32 twoSeconds = ((uint32)(format.bitsPerSample >> 3) * format.sampleRate * 2) & 0xFFFFE000;

	if (entry.streaming != 0) {
		if (preload != 0 && preDecode != 0) {
			entry.bufferSize = twoSeconds;

			if (entry.bufferSize >= entry.cacheSize)
				entry.bufferSize = entry.cacheSize;
		} else {
			uint32 cachedBytes = entry.cacheSize << shift;

			entry.bufferSize = twoSeconds;

			if (entry.bufferSize >= cachedBytes)
				entry.bufferSize = cachedBytes;
		}
	} else {
		entry.bufferSize = twoSeconds;

		if (entry.bufferSize >= entry.cacheSize)
			entry.bufferSize = entry.cacheSize;
	}

	entry.cache.resize(entry.cacheSize);

	uint32 read;

	if (decodeWhole) {
		uint32 count = entry.cacheSize >> shift;
		Common::Array<byte> source;
		byte state[kWavePlayImaStateSize] = {};

		source.resize(count);
		read = _host->readResourceData(id, source.data(), count, kWavePlayHeaderSize);
		decodeIma(state, entry.cache.data(), entry.cacheSize, source.data(), count, entry.format.channels == 2);
	} else {
		read = _host->readResourceData(id, entry.cache.data(), entry.cacheSize, kWavePlayHeaderSize);
	}

	if (read == 0) {
		entry = WaveEntry();
		return -1;
	}

	if (entry.streaming != 0)
		entry.consumed += entry.bufferSize >> shift;
	else
		entry.consumed += entry.bufferSize;

	entry.cachePosition = -1;

	return index;
}

int32 WavePlayPlugin::scriptLoadWaveFile(int32 nameId) {
	const char *fileName = _host->getString(nameId);

	if (!fileName)
		return 0;

	return openWaveFileEntry(fileName);
}

bool WavePlayPlugin::descendChunk(uint32 handle, WaveChunk &chunk, uint32 flags) {
	int32 start = _host->mmioSeek(handle, 0, SEEK_CUR);
	int32 position = start;

	if (start < 0)
		return false;

	uint32 searchId = chunk.id;
	uint32 searchType = chunk.formType;

	while (true) {
		byte header[12];

		memset(header, 0, sizeof(header));
		_host->mmioSeek(handle, position, SEEK_SET);

		if (_host->mmioRead(handle, header, 8) < 8) {
			_host->mmioSeek(handle, start, SEEK_SET);
			return false;
		}

		uint32 id = READ_LE_UINT32(header);
		uint32 size = READ_LE_UINT32(header + 4);
		uint32 formType = 0;
		bool container = (id == kWavePlayChunkRiff || id == kWavePlayChunkList);

		if (container && _host->mmioRead(handle, header + 8, 4) == 4)
			formType = READ_LE_UINT32(header + 8);

		bool match = true;

		if ((flags & kWavePlayFindChunk) != 0)
			match = (id == searchId);
		else if ((flags & kWavePlayFindRiff) != 0)
			match = (id == kWavePlayChunkRiff && formType == searchType);
		else if ((flags & kWavePlayFindList) != 0)
			match = (id == kWavePlayChunkList && formType == searchType);

		if (match) {
			chunk.id = id;
			chunk.size = size;
			chunk.formType = formType;
			chunk.dataOffset = position + 8;
			_host->mmioSeek(handle, position + 8 + (container ? 4 : 0), SEEK_SET);
			return true;
		}

		position += 8 + ((size + 1) & ~1);
	}
}

int32 WavePlayPlugin::openWaveFileEntry(const char *fileName) {
	int32 index = allocWaveEntry();

	if (index < 0)
		return -1;

	uint32 handle = _host->mmioOpen(fileName, kMmioRead);

	_context->waves[index].fileHandle = handle;

	if (handle == 0)
		return -1;

	WaveChunk chunk;

	if (descendChunk(handle, chunk, kWavePlayFindRiff) && chunk.formType != kWavePlayChunkWave && chunk.formType != kWavePlayChunkWaveSeven) {
		_host->mmioClose(handle);
		_context->waves[index].fileHandle = 0;
		return -1;
	}

	chunk = WaveChunk();
	chunk.id = kWavePlayChunkFormat;

	byte format[kWavePlayFormatChunkSize];

	if (!descendChunk(handle, chunk, kWavePlayFindChunk) || chunk.size != kWavePlayFormatChunkSize ||
		_host->mmioRead(handle, format, kWavePlayFormatChunkSize) != kWavePlayFormatChunkSize || READ_LE_UINT16(format) != 1) {
		_host->mmioClose(handle);
		_context->waves[index].fileHandle = 0;
		return -1;
	}

	WaveEntry &entry = _context->waves[index];

	entry.format.tag = READ_LE_UINT16(format);
	entry.format.channels = READ_LE_UINT16(format + 2);
	entry.format.sampleRate = READ_LE_UINT32(format + 4);
	entry.format.averageBytesPerSecond = READ_LE_UINT32(format + 8);
	entry.format.blockAlign = READ_LE_UINT16(format + 12);
	entry.format.bitsPerSample = READ_LE_UINT16(format + 14);

	chunk = WaveChunk();
	chunk.id = kWavePlayChunkData;

	if (!descendChunk(handle, chunk, kWavePlayFindChunk)) {
		_host->mmioClose(handle);
		entry = WaveEntry();
		return -1;
	}

	entry.consumed = chunk.dataOffset;
	entry.reserved = 0;

	uint32 limit = ((uint32)(entry.format.bitsPerSample >> 3) * entry.format.sampleRate * 2) & 0xFFFFE000;

	if (chunk.size < limit)
		limit = chunk.size;

	entry.id = 0;
	entry.size = chunk.size;
	entry.cacheSize = limit;
	entry.streaming = 0;
	entry.preload = 0;
	entry.priority = 0;

	uint32 twoSeconds = ((uint32)(entry.format.bitsPerSample >> 3) * entry.format.sampleRate * 2) & 0xFFFFE000;

	entry.bufferSize = twoSeconds;

	if (entry.bufferSize >= entry.cacheSize)
		entry.bufferSize = entry.cacheSize;

	entry.cachePosition = -1;
	entry.cache.clear();

	return index;
}

int32 WavePlayPlugin::scriptUnloadWave(int32 id) {
	if (id != 0) {
		int32 index = findLoadedEntryById(id);

		if (index < 0)
			return 0;

		for (uint32 i = 0; _context->maxBuffers > i; i++) {
			WaveEntry *entry = findEntry(index);

			if (!entry)
				break;

			if (entry->id == _context->slots[i].id)
				scriptStopWaveIndex(i);
		}

		WaveEntry *entry = findEntry(index);

		if (entry) {
			entry->cache.clear();
			*entry = WaveEntry();
		}

		uint32 position;

		for (position = 0; _context->cacheCount > position; position++) {
			if (_context->cacheList[position].entry == index) {
				for (uint32 k = position; _context->cacheCount - 1 > k; k++) {
					_context->cacheList[position].entry = _context->cacheList[position + 1].entry;
					_context->cacheList[position].time = _context->cacheList[position + 1].time;

					WaveEntry *moved = findEntry(_context->cacheList[position].entry);

					if (moved)
						moved->cachePosition = position;
				}

				break;
			}
		}

		if (_context->cacheCount != position) {
			_context->cacheList[_context->cacheCount - 1].entry = -1;
			_context->cacheCount--;
		}

		return 1;
	}

	for (uint32 i = 0; _context->cacheCount > i; i++)
		_context->cacheList[i].entry = -1;

	_context->cacheCount = 0;

	for (uint32 n = 0; _context->waves.size() > n; n++) {
		WaveEntry *entry = findEntry(n);

		if (entry->fileHandle != 0) {
			for (uint32 i = 0; _context->maxBuffers > i; i++) {
				entry = findEntry(n);

				if (!entry)
					break;

				if (entry->fileHandle == _context->slots[i].fileHandle)
					scriptStopWaveIndex(i);
			}
		} else {
			for (uint32 i = 0; _context->maxBuffers > i; i++) {
				entry = findEntry(n);

				if (!entry)
					break;

				if (entry->id == _context->slots[i].id)
					scriptStopWaveIndex(i);
			}
		}

		releaseEntryData(n);
	}

	_context->waves.clear();

	return 1;
}

int32 WavePlayPlugin::scriptUnloadWaveFile(int32 index) {
	if (index < 0) {
		for (uint32 i = 0; _context->waves.size() > i; i++) {
			WaveEntry *entry = findEntry(i);

			if (entry->fileHandle != 0) {
				for (uint32 j = 0; _context->maxBuffers > j; j++) {
					entry = findEntry(i);

					if (!entry)
						break;

					if (_context->slots[j].fileHandle == entry->fileHandle)
						scriptStopWaveIndex(j);
				}

				releaseEntryData(i);

				entry = findEntry(i);

				if (entry)
					*entry = WaveEntry();
			}
		}

		return 1;
	}

	if (_context->waves.size() <= (uint32)index || _context->waves[index].fileHandle == 0)
		return 0;

	for (uint32 k = 0; _context->maxBuffers > k; k++) {
		WaveEntry *entry = findEntry(index);

		if (!entry)
			break;

		if (entry->fileHandle == _context->slots[k].fileHandle)
			scriptStopWaveIndex(k);
	}

	releaseEntryData(index);

	WaveEntry *entry = findEntry(index);

	if (entry)
		*entry = WaveEntry();

	return 1;
}

} // End of namespace Topgun
