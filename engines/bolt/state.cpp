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

#include "common/config-manager.h"

#include "bolt/bolt.h"

namespace Bolt {

bool BoltEngine::initCRS(int16 poolSize) {
	bool success = false;

	_curErrorCode = 1;
	if (initVRam(poolSize)) {
		success = true;
		_curErrorCode = 0;
	}

	return success;
}

bool BoltEngine::initVRam(int16 poolSize) {
	_vramRecordCount = 0;
	_vramUsedBytes = 0;

	_allocatedMemPool = (byte *)_xp->allocMem(poolSize);
	if (!_allocatedMemPool) {
		_curErrorCode = 1;
		return false;
	}

	_allocatedMemPoolSize = poolSize;
	_curErrorCode = 0;
	return true;
}

void BoltEngine::freeVRam() {
	if (_allocatedMemPool) {
		_xp->freeMem(_allocatedMemPool);
		_allocatedMemPool = 0;
	}
}

bool BoltEngine::vLoad(void *dest, const char *name) {
	char localName[82];
	int16 recordOffset;

	Common::strcpy_s(localName, name);
	uint32 nameLen = strlen(name);
	if (!(nameLen & 1)) {
		localName[nameLen] = ' ';
		nameLen++;
		localName[nameLen] = '\0';
	}

	if (!findRecord(localName, &recordOffset)) {
		_curErrorCode = 3;
		return false;
	}

	int16 size = dataSize(recordOffset);
	byte *addr = dataAddress(recordOffset);

	memcpy(dest, addr, size);

	_curErrorCode = 0;
	return true;
}

bool BoltEngine::vSave(void *src, uint16 srcSize, const char *name) {
	char localName[82];

	Common::strcpy_s(localName, name);
	uint32 nameLen = strlen(name);
	if (!(nameLen & 1)) {
		localName[nameLen] = ' ';
		nameLen++;
		localName[nameLen] = '\0';
	}

	uint32 nameStorageLen = nameLen + 1;
	uint32 entrySize = nameStorageLen + srcSize + 4;

	vDelete(localName);

	if (entrySize + _vramUsedBytes > _allocatedMemPoolSize) {
		_curErrorCode = 4;
		return 0;
	}

	byte *writePtr = &_allocatedMemPool[_vramUsedBytes];

	WRITE_UINT16(writePtr, (uint16)entrySize);
	WRITE_UINT16(writePtr + 2, (uint16)nameStorageLen);
	writePtr += 4;

	memcpy(writePtr, localName, nameStorageLen);
	writePtr += nameStorageLen;

	memcpy(writePtr, src, srcSize);

	_vramUsedBytes += entrySize;
	_vramRecordCount++;
	_curErrorCode = 0;
	return true;
}

bool BoltEngine::vDelete(const char *name) {
	char localName[82];
	int16 recordOffset;

	Common::strcpy_s(localName, name);
	uint32 nameLen = strlen(name);
	if (!(nameLen & 1)) {
		localName[nameLen] = ' ';
		nameLen++;
		localName[nameLen] = '\0';
	}

	_curErrorCode = 3;

	if (_vramRecordCount == 0)
		return 0;

	if (!findRecord(localName, &recordOffset))
		return 0;

	int16 entrySize = (int16)READ_UINT16(&_allocatedMemPool[recordOffset]);

	if (recordOffset + entrySize < _vramUsedBytes) {
		memmove(_allocatedMemPool + recordOffset,
				_allocatedMemPool + recordOffset + entrySize,
				_vramUsedBytes - (recordOffset + entrySize));
	}

	_vramUsedBytes -= entrySize;
	_vramRecordCount--;
	_curErrorCode = 0;
	return true;
}

byte *BoltEngine::dataAddress(int16 recordOffset) {
	byte *entry = &_allocatedMemPool[recordOffset];

	int16 nameStorageLen = (int16)READ_UINT16(entry + 2);
	return &_allocatedMemPool[recordOffset + 4 + nameStorageLen];
}

uint16 BoltEngine::dataSize(int16 recordOffset) {
	byte *entry = _allocatedMemPool + recordOffset;

	int16 entrySize = (int16)READ_UINT16(entry);
	int16 nameStorageLen = (int16)READ_UINT16(entry + 2);
	return entrySize - 4 - nameStorageLen;
}

bool BoltEngine::findRecord(const char *name, int16 *outOffset) {
	int16 offset = 0;
	byte *ptr = _allocatedMemPool;

	for (int16 i = 0; i < _vramRecordCount; i++) {
		char *entryName = (char *)&ptr[4];
		if (strcmp(name, entryName) == 0) {
			*outOffset = offset;
			return true;
		}

		offset += (int16)READ_UINT16(ptr);
		ptr = &_allocatedMemPool[offset];
	}

	return false;
}

bool BoltEngine::nvLoad(void *dest, const char *name, uint16 size) {
	Common::String key = Common::String::format("nvram_%s", name);
	if (!ConfMan.hasKey(key, _targetName))
		return false;

	Common::String text = ConfMan.get(key, _targetName);
	uint32 length = text.size();

	if (length != (uint32)size * 2) {
		warning("BoltEngine::nvLoad(): The data for \"%s\" has the wrong size", name);
		return false;
	}

	bool valid = (length & 1) == 0;
	for (uint32 i = 0; valid && i < length; i++)
		valid = Common::isXDigit(text[i]);

	if (!valid) {
		warning("BoltEngine::nvLoad(): Invalid data for \"%s\"", name);
		return false;
	}

	byte *out = (byte *)dest;
	for (uint32 i = 0; i < length; i += 2) {
		int high = Common::isDigit(text[i]) ? text[i] - '0' : (text[i] | 0x20) - 'a' + 10;
		int low = Common::isDigit(text[i + 1]) ? text[i + 1] - '0' : (text[i + 1] | 0x20) - 'a' + 10;
		out[i / 2] = (byte)((high << 4) | low);
	}

	return true;
}

bool BoltEngine::nvSave(const void *src, const char *name, uint16 size) {
	const byte *data = (const byte *)src;
	Common::String text;

	for (uint16 i = 0; i < size; i++)
		text += Common::String::format("%02x", data[i]);

	ConfMan.set(Common::String::format("nvram_%s", name), text, _targetName);
	ConfMan.flushToDisk();
	return true;
}

} // End of namespace Bolt
