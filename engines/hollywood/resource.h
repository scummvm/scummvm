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

#ifndef HOLLYWOOD_RESOURCE_H
#define HOLLYWOOD_RESOURCE_H

#include "common/array.h"
#include "common/file.h"
#include "common/path.h"
#include "common/types.h"

namespace Graphics {
class ManagedSurface;
}

namespace Hollywood {

// Bounded little-endian reads shared by the archive and scene-data decoders.
uint16 readUint16LE(const Common::Array<byte> &source, uint offset);
int16 readSint16LE(const Common::Array<byte> &source, uint offset);
uint32 readUint32LE(const Common::Array<byte> &source, uint offset);

enum {
	kResourceChunkCount = 40,
	kMaxResourceChunkCount = 168
};

struct ResourceChunkTable {
	uint32 offsets[kMaxResourceChunkCount];
	uint32 sizes[kMaxResourceChunkCount];
	uint count = 0;

	void clear();
	bool load(Common::SeekableReadStream &stream, uint chunkCount = kResourceChunkCount, uint tableOffset = 0);
	bool isValidChunk(uint index) const;
};

Common::SeekableReadStream *createResourceChunkReadStream(const Common::Path &fileName, uint index);

// Keeps a RESOURCE.* archive open and reads chunks through its parsed table.
class ChunkArchive {
public:
	ChunkArchive();

	bool open(const Common::Path &fileName, uint chunkCount = kResourceChunkCount, bool counted = false);
	void close();

	const Common::Path &fileName() const { return _fileName; }
	const ResourceChunkTable &chunkTable() const { return _chunkTable; }
	bool isValidChunk(uint index) const { return _chunkTable.isValidChunk(index); }
	uint32 chunkSize(uint index) const;
	uint32 totalChunkSize(uint firstChunk, uint lastChunk) const;

	bool readFixedChunk(uint index, Common::Array<byte> &destination, uint fixedSize,
		const char *debugName);
	bool readFixedChunk(uint index, Graphics::ManagedSurface &destination, uint fixedSize,
		const char *debugName);
	bool readFixedChunk(uint index, byte *destination, uint destinationSize,
		uint fixedSize, const char *debugName);
	bool readVariableChunk(uint index, Common::Array<byte> &destination);
	bool readChunkRange(uint index, uint32 start, uint32 size, Common::Array<byte> &destination);
	bool readChunkTo(uint index, Common::Array<byte> &destination, uint32 destinationOffset);

private:
	bool chunkBounds(uint index, uint32 &offset, uint32 &size) const;
	bool readChunkBytes(uint index, byte *destination, uint32 destinationSize);

	Common::File _file;
	Common::Path _fileName;
	ResourceChunkTable _chunkTable;
	bool _open;
};

} // End of namespace Hollywood

#endif // HOLLYWOOD_RESOURCE_H
