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

#include "common/file.h"

#include "common/debug.h"
#include "common/stream.h"

#include "comet/resource.h"
#include "comet/resourcemgr.h"
#include "comet/unpack.h"

namespace Comet {

// BaseResource

void BaseResource::load(Common::MemoryReadStream &stream) {
	free();
	internalLoad(stream);
}

// PakResourceLoader

PakResourceLoader::PakResourceLoader() {
}

PakResourceLoader::~PakResourceLoader() {
}

byte *PakResourceLoader::load(const char *filename, int index, uint32 &dataSize) {

	Common::File fd;
	PakEntry pakEntry;
	uint32 offset;
	byte *data = NULL;

	debugC(1, kDebugResource, "load('%s', %d)", filename, index);

	if (!fd.open(filename))
		error("PakResourceLoader::load() Could not open %s", filename);

	// The offset table starts after one dword and ends where the first entry begins
	fd.seek(4);
	const uint32 firstOffset = fd.readUint32LE();
	if (index < 0 || firstOffset < 8 || firstOffset > (uint32)fd.size() || (uint32)index >= (firstOffset - 4) / 4)
		error("PakResourceLoader::load() No entry %d in %s", index, filename);

	fd.seek((index + 1) * 4);
	offset = fd.readUint32LE();
	if (offset < firstOffset || offset >= (uint32)fd.size())
		error("PakResourceLoader::load() Invalid offset of entry %d in %s", index, filename);
	fd.seek(offset);

	// The first dword of an entry is the size of an optional extension block that comes before the
	// entry record: if it is not zero, that many bytes (the dword itself included) belong to the header.
	uint32 headerSize = fd.readUint32LE();
	if (headerSize > 4)
		fd.seek(headerSize - 4, SEEK_CUR);
	pakEntry.discSize = fd.readUint32LE();
	pakEntry.uncompressedSize = fd.readUint32LE();
	pakEntry.compressionType = fd.readByte();
	pakEntry.flags = fd.readByte();
	pakEntry.nameLen = fd.readUint16LE();
	// Skip filename which may or may not be present
	fd.seek(pakEntry.nameLen, SEEK_CUR);

	switch (pakEntry.compressionType) {
	case 0:
	{
		if (pakEntry.discSize > (uint32)(fd.size() - fd.pos()))
			error("PakResourceLoader::load('%s', %d) Entry is longer than the file", filename, index);
		dataSize = pakEntry.discSize;
		data = (byte*)malloc(dataSize);
		fd.read(data, dataSize);
		break;
	}
	case 1:
	{
		DecompressImplode dec;
		dataSize = pakEntry.uncompressedSize;
		data = (byte*)malloc(dataSize);
		dec.decompress(&fd, pakEntry.flags, pakEntry.uncompressedSize, data);
		break;
	}
	default:
		error("PakResourceLoader::load('%s', %d) Compression method %d not supported", filename, index, pakEntry.compressionType);
	}

	fd.close();

	return data;
}

// CC4ResourceLoader

CC4ResourceLoader::CC4ResourceLoader() {
}

CC4ResourceLoader::~CC4ResourceLoader() {
}

byte *CC4ResourceLoader::load(const char *filename, int index, uint32 &dataSize) {

	Common::File fd;
	uint32 offset, nextOffset, firstOffset;
	byte *data = NULL;

	if (!fd.open(filename))
		error("CC4ResourceLoader::load() Could not open %s", filename);

	firstOffset = fd.readUint32LE();
	if (index < 0 || firstOffset > (uint32)fd.size() || (uint32)index >= firstOffset / 4)
		error("CC4ResourceLoader::load() No entry %d in %s", index, filename);
	fd.seek(index * 4);
	offset = fd.readUint32LE();

	if ((uint32)fd.pos() < firstOffset)
		nextOffset = fd.readUint32LE();
	else
		nextOffset = fd.size();

	if (offset > nextOffset || nextOffset > (uint32)fd.size())
		error("CC4ResourceLoader::load() Invalid offset of entry %d in %s", index, filename);

	dataSize = nextOffset - offset;
	data = (byte*)malloc(dataSize);

	fd.seek(offset);
	fd.read(data, dataSize);

	return data;
}

// NarResourceLoader

NarResourceLoader::NarResourceLoader() {
}

NarResourceLoader::~NarResourceLoader() {
}

byte *NarResourceLoader::load(const char *filename, int index, uint32 &dataSize) {

	Common::File fd;
	uint32 offset, nextOffset = 0, firstOffset;
	byte *data = NULL;
	dataSize = 0;

	if (!fd.open(filename))
		error("NarResourceLoader::load() Could not open %s", filename);

	do {
		firstOffset = fd.readUint32LE();
	} while (firstOffset == 0 && !fd.eos());

	// A missing line is silent
	if (index < 0 || (uint32)index >= firstOffset / 4) {
		warning("NarResourceLoader::load() No entry %d in %s", index, filename);
		return NULL;
	}

	fd.seek(index * 4);
	offset = fd.readUint32LE();

	if (offset > 0) {

		if ((uint32)fd.pos() < firstOffset) {
			do {
				nextOffset = fd.readUint32LE();
			} while (nextOffset == 0 && (uint32)fd.pos() < firstOffset);
		}

		if (nextOffset == 0)
			nextOffset = fd.size();

		if (nextOffset <= offset || nextOffset > (uint32)fd.size()) {
			warning("NarResourceLoader::load() Invalid offset of entry %d in %s", index, filename);
			return NULL;
		}

		dataSize = nextOffset - offset - 1;
		data = (byte*)malloc(dataSize);

		fd.seek(offset);
		fd.read(data, dataSize);

	}

	return data;

}

// ResourceManager

ResourceManager::ResourceManager() {
}

ResourceManager::~ResourceManager() {
}

// An entry of a bundle that is already in memory: a table of offsets, the last entry ends with the bundle
static const byte *findRawEntry(const byte *rawData, uint32 rawDataSize, int maxCount, int index, uint32 &dataSize) {
	if (index < 0 || index > maxCount || (uint32)(index + (index < maxCount ? 2 : 1)) * 4 > rawDataSize)
		error("findRawEntry() No entry %d", index);
	const uint32 offset = READ_LE_UINT32(rawData + index * 4);
	const uint32 nextOffset = index < maxCount ? READ_LE_UINT32(rawData + index * 4 + 4) : rawDataSize;
	if (offset > nextOffset || nextOffset > rawDataSize)
		error("findRawEntry() Invalid offset of entry %d", index);
	dataSize = nextOffset - offset;
	return rawData + offset;
}

byte *ResourceManager::loadRawFromRaw(const byte *rawData, uint32 rawDataSize, int maxCount, int index) {
	uint32 dataSize;
	const byte *entry = findRawEntry(rawData, rawDataSize, maxCount, index, dataSize);
	byte *data = (byte*)malloc(dataSize);
	memcpy(data, entry, dataSize);
	return data;
}

void ResourceManager::loadFromRaw(BaseResource *resource, const byte *rawData, uint32 rawDataSize, int maxCount, int index) {
	uint32 dataSize;
	const byte *data = findRawEntry(rawData, rawDataSize, maxCount, index, dataSize);
	Common::MemoryReadStream stream(data, dataSize, DisposeAfterUse::NO);
	resource->load(stream);
}

// TextReader

TextReader::TextReader(CometEngine *vm)
	: _vm(vm), _cachedTextResource(NULL), _cachedTextResourceTableIndex(-1) {
}

TextReader::~TextReader() {
	delete _cachedTextResource;
}

void TextReader::setTextFilename(const char *filename) {
	_textFilename = filename;
	_cachedTextResourceTableIndex = -1;
	delete _cachedTextResource;
	_cachedTextResource = NULL;
}

TextResource *TextReader::loadTextResource(uint tableIndex) {
	TextResource *textResource = new TextResource();
	_vm->_res->loadFromCC4(textResource, _textFilename.c_str(), tableIndex);
	return textResource;
}

byte *TextReader::getString(uint tableIndex, uint stringIndex) {
	return getCachedTextResource(tableIndex)->getString(stringIndex);
}

void TextReader::loadString(uint tableIndex, uint stringIndex, byte *buffer, uint bufferSize) {
	getCachedTextResource(tableIndex)->loadString(stringIndex, buffer, bufferSize);
}

TextResource *TextReader::getCachedTextResource(uint tableIndex) {
	if ((uint)_cachedTextResourceTableIndex != tableIndex || !_cachedTextResource) {
		debugC(kDebugText, "\tloading table %d", tableIndex);
		delete _cachedTextResource;
		_cachedTextResource = loadTextResource(tableIndex);
		_cachedTextResourceTableIndex = tableIndex;
	}
	return _cachedTextResource;
}

} // End of namespace Prisoner
