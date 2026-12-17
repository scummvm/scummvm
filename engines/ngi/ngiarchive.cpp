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

#include "ngi/ngi.h"
#include "common/archive.h"

#include "common/file.h"
#include "common/hash-str.h"
#include "common/memstream.h"
#include "common/bufferedstream.h"
#include "common/textconsole.h"

#include "ngi/ngiarchive.h"

namespace NGI {

NGIArchive::NGIArchive(const Common::Path &filename) : _ngiFile(new Common::File()) {
	if (!_ngiFile->open(filename)) {
		warning("NGIArchive::NGIArchive(): Could not find the archive file");
		delete _ngiFile;
		_ngiFile = nullptr;
		return;
	}

	_ngiFile->seek(4, SEEK_SET);

	unsigned int count = _ngiFile->readUint16LE(); // How many entries?

	_ngiFile->seek(20, SEEK_SET);

	unsigned int key = _ngiFile->readUint16LE();

	byte key1, key2;

	key1 = key & 0xff;
	key2 = (key >> 8) & 0xff;

	int fatSize = count * 32;

	_ngiFile->seek(32, SEEK_SET);

	byte *fat = (byte *)calloc(fatSize, 1);

	_ngiFile->read(fat, fatSize);

	for (int i = 0; i < fatSize; i++) {
		key1 = (key1 << 1) ^ key2;
		key2 = (key2 >> 1) ^ key1;

		fat[i] ^= key1;
	}

	NgiHeader header;

	for (uint i = 0; i < count; i++) {
		memcpy(header.filename, &fat[i * 32], 12);
		header.filename[12] = 0;
		header.flags = READ_LE_UINT32(&fat[i * 32 + 16]);
		header.extVal = READ_LE_UINT32(&fat[i * 32 + 20]);
		header.pos = READ_LE_UINT32(&fat[i * 32 + 24]);
		header.size = READ_LE_UINT32(&fat[i * 32 + 28]);

		debug(5, "file: %s  flags: %x  extVal: %d  pos: %d  size: %d", transCyrillic(header.filename), header.flags, header.extVal, header.pos, header.size);

		if (header.flags & 0x120) {
			warning("File has flags: %.8x\n", header.flags & 0x120);
		}

		_headers[header.filename].reset(new NgiHeader(header));
	}

	free(fat);

	g_ngi->_currArchive = this;

	debug(4, "NGIArchive::NGIArchive(%s): Located %d files", transCyrillic(filename.toString()), _headers.size());
}

NGIArchive::~NGIArchive() {
	debugC(0, kDebugLoading, "NGIArchive Destructor Called");
	g_ngi->_currArchive = nullptr;

	delete _ngiFile;
}

bool NGIArchive::hasFile(const Common::Path &path) const {
	return _headers.contains(path);
}

int NGIArchive::listMembers(Common::ArchiveMemberList &list) const {
	int matches = 0;

	NgiHeadersMap::const_iterator it = _headers.begin();
	for ( ; it != _headers.end(); ++it) {
		list.push_back(Common::ArchiveMemberList::value_type(new Common::GenericArchiveMember(Common::Path(it->_value->filename), *this)));
		matches++;
	}

	return matches;
}

const Common::ArchiveMemberPtr NGIArchive::getMember(const Common::Path &path) const {
	if (!hasFile(path))
		return Common::ArchiveMemberPtr();

	return Common::ArchiveMemberPtr(new Common::GenericArchiveMember(path, *this));
}

Common::SeekableReadStream *NGIArchive::createReadStreamForMember(const Common::Path &path) const {
	if (!_ngiFile || !_headers.contains(path)) {
		return nullptr;
	}

	NgiHeader *hdr = _headers[path].get();

	_ngiFile->seek(hdr->pos, SEEK_SET);

	byte *data = (byte *)malloc(hdr->size);
	assert(data);

	int32 len = _ngiFile->read(data, hdr->size);
	assert(len == hdr->size);

	if (hdr->flags & kPackedLzss) {
		// the member holds extVal bytes after the unpacking
		byte *unpacked = (byte *)malloc(hdr->extVal);
		assert(unpacked);

		ngiUnpackLzss(data, hdr->size, unpacked, hdr->extVal);
		free(data);

		return new Common::MemoryReadStream(unpacked, hdr->extVal, DisposeAfterUse::YES);
	}

	if (hdr->flags & kPackedMethod80) {
		Common::Array<byte> unpacked;

		if (!ngiUnpackMethod80(data, hdr->size, hdr->extVal, unpacked)) {
			free(data);
			return nullptr;
		}

		free(data);

		byte *copy = (byte *)malloc(unpacked.size());
		assert(copy);
		memcpy(copy, unpacked.data(), unpacked.size());

		return new Common::MemoryReadStream(copy, unpacked.size(), DisposeAfterUse::YES);
	}

	return new Common::MemoryReadStream(data, hdr->size, DisposeAfterUse::YES);
}

// ngiUnpack (Ngi32 #51): LZSS with a ring of 4096 bytes filled with spaces, written from 4078
void ngiUnpackLzss(const byte *src, uint32 srcSize, byte *dst, uint32 dstSize) {
	byte ring[4096];

	memset(ring, 0x20, sizeof(ring));

	uint32 ringPos = 4096 - 18;
	uint32 in = 0;
	uint32 out = 0;
	uint32 control = 0;

	while (in < srcSize && out < dstSize) {
		control >>= 1;

		if (!(control & 0x100)) {
			control = src[in++] | 0xff00;

			if (in >= srcSize)
				break;
		}

		if (control & 1) {
			const byte value = src[in++];

			dst[out++] = value;
			ring[ringPos] = value;
			ringPos = (ringPos + 1) & 0xfff;
		} else {
			if (in + 1 >= srcSize)
				break;

			const uint32 from = src[in] | ((src[in + 1] & 0xf0) << 4);
			const uint32 length = (src[in + 1] & 0x0f) + 3;

			in += 2;

			for (uint32 i = 0; i < length && out < dstSize; i++) {
				const byte value = ring[(from + i) & 0xfff];

				dst[out++] = value;
				ring[ringPos] = value;
				ringPos = (ringPos + 1) & 0xfff;
			}
		}
	}

	// what the stream does not reach stays 0
	if (out < dstSize)
		memset(dst + out, 0, dstSize - out);
}

// rsLoadPacked (Ngi32 #99), pack method 0x80 (BEAR19Z.MV, FADE.NL): the coding is not known
bool ngiUnpackMethod80(const byte *src, uint32 srcSize, uint32 dstSize, Common::Array<byte> &dst) {
	warning("STUB/untested: ngiUnpackMethod80: the pack method 0x80 is not decoded (%u bytes stored, %u unpacked)", srcSize, dstSize);

	dst.clear();

	return false;
}

NGIArchive *makeNGIArchive(const Common::Path &name) {
	return new NGIArchive(name);
}

} // End of namespace NGI
