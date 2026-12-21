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
#include "common/compression/deflate.h"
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
		header.index = i;
		header.flags = READ_LE_UINT32(&fat[i * 32 + 16]);
		header.extVal = READ_LE_UINT32(&fat[i * 32 + 20]);
		header.pos = READ_LE_UINT32(&fat[i * 32 + 24]);
		header.size = READ_LE_UINT32(&fat[i * 32 + 28]);

		debug(5, "file: %s  flags: %x  extVal: %d  pos: %d  size: %d", transCyrillic(header.filename), header.flags, header.extVal, header.pos, header.size);

		if (header.flags & 0x20) {
			warning("File has flags: %.8x\n", header.flags & 0x20);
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

	// rsLoad of the 1999 build reads what the file has: the last member of FADE.NL ends one byte early
	int32 len = _ngiFile->read(data, hdr->size);
	assert(len <= hdr->size);

	if (len < hdr->size)
		memset(data + len, 0, hdr->size - len);

	if (hdr->flags & kPackedLzss) {
		// the member holds extVal bytes after the unpacking
		byte *unpacked = (byte *)malloc(hdr->extVal);
		assert(unpacked);

		ngiUnpackLzss(data, hdr->size, unpacked, hdr->extVal);
		free(data);

		return new Common::MemoryReadStream(unpacked, hdr->extVal, DisposeAfterUse::YES);
	}

	if (hdr->flags & kPackedMethod80) {
		byte *unpacked = (byte *)malloc(hdr->extVal);
		assert(unpacked);

		ngiUnpackLzhuf(data, hdr->size, unpacked, hdr->extVal);
		free(data);

		return new Common::MemoryReadStream(unpacked, hdr->extVal, DisposeAfterUse::YES);
	}

	if ((hdr->flags & kPackedMask) == kPackedInflate) {
		// rsLoad (Ngi32 #82) of the 1999 build: raw deflate without a zlib header
		byte *unpacked = (byte *)malloc(hdr->extVal);
		assert(unpacked);

		memset(unpacked, 0, hdr->extVal);

		if (!Common::inflateZlibHeaderless(unpacked, hdr->extVal, data, hdr->size))
			warning("NGIArchive: cannot inflate %s", transCyrillic(hdr->filename));

		free(data);

		return new Common::MemoryReadStream(unpacked, hdr->extVal, DisposeAfterUse::YES);
	}

	return new Common::MemoryReadStream(data, hdr->size, DisposeAfterUse::YES);
}

// rsOpenLib: the engine keeps the archive that is current, the library does not take its place
NlLibrary::NlLibrary(const Common::Path &path) {
	Common::Archive *current = g_ngi->_currArchive;

	_archive.reset(new NGIArchive(path));

	if (!_archive->isOpen()) {
		_archive.reset();
		g_ngi->_currArchive = current;

		return;
	}

	const NgiHeadersMap &headers = _archive->getHeaders();

	_members.resize(headers.size());

	for (NgiHeadersMap::const_iterator it = headers.begin(); it != headers.end(); ++it) {
		const NgiHeader *header = it->_value.get();

		if (header->index >= 0 && static_cast<uint>(header->index) < _members.size())
			_members[header->index] = header;
	}

	g_ngi->_currArchive = current;
}

NlLibrary::~NlLibrary() {
	Common::Archive *current = g_ngi->_currArchive;

	_archive.reset();
	g_ngi->_currArchive = current;
}

// rsFind (the DLL 10023AF0): FAT names are 12 characters, the name is cut at 15
int NlLibrary::find(const Common::String &name) const {
	if (!_archive || name.size() > 12)
		return -1;

	const NgiHeadersMap &headers = _archive->getHeaders();
	NgiHeadersMap::const_iterator it = headers.find(Common::Path(name));

	return it == headers.end() ? -1 : it->_value->index;
}

bool NlLibrary::getInfo(int index, uint32 &size, Common::String &name) const {
	if (index < 0 || static_cast<uint>(index) >= _members.size() || !_members[index])
		return false;

	size = _members[index]->extVal;
	name = _members[index]->filename;

	return true;
}

uint32 NlLibrary::packMethod(int index) const {
	if (index < 0 || static_cast<uint>(index) >= _members.size() || !_members[index])
		return 0;

	return _members[index]->flags & kPackedMask;
}

bool NlLibrary::load(int index, Common::Array<byte> &data) const {
	data.clear();

	if (index < 0 || static_cast<uint>(index) >= _members.size() || !_members[index])
		return false;

	Common::Archive *current = g_ngi->_currArchive;
	Common::ScopedPtr<Common::SeekableReadStream> stream(_archive->createReadStreamForMember(Common::Path(_members[index]->filename)));

	g_ngi->_currArchive = current;

	if (!stream)
		return false;

	data.resize(stream->size());

	if (!data.empty())
		stream->read(data.data(), data.size());

	return true;
}

bool NlLibrary::loadByName(const Common::String &name, Common::Array<byte> &data) const {
	return load(find(name), data);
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

namespace {

// rsUnpackBuffer (Ngi32 1000D49E): the adaptive Huffman coder of the pack method 0x80
class LzhufDecoder {
public:
	LzhufDecoder(const byte *src, uint32 srcSize) : _src(src), _size(srcSize) {
		for (int i = 0; i < kChars; i++) {
			_freq[i] = 1;
			_son[i] = i + kNodes;
			_prnt[i + kNodes] = i;
		}

		for (int i = 0, j = kChars; j <= kRoot; i += 2, j++) {
			_freq[j] = _freq[i] + _freq[i + 1];
			_son[j] = i;
			_prnt[i] = _prnt[i + 1] = j;
		}

		_freq[kNodes] = 0xFFFF;
		_prnt[kRoot] = 0;

		// the static code of the match position: six groups of values, each repeated 32 >> group times
		static const int kCodeCount[6] = {1, 3, 8, 12, 24, 16};
		static const int kByteCount[6] = {32, 48, 64, 48, 48, 16};
		int code = 0;
		int pos = 0;

		for (int group = 0; group < 6; group++) {
			for (int k = 0; k < kCodeCount[group]; k++, code++) {
				for (int r = 0; r < (32 >> group); r++)
					_dCode[pos++] = code;
			}
		}

		pos = 0;

		for (int group = 0; group < 6; group++) {
			for (int k = 0; k < kByteCount[group]; k++)
				_dLen[pos++] = 3 + group;
		}
	}

	void unpack(byte *dst, uint32 dstSize) {
		byte ring[kRing];
		uint32 r = kRing - kLookahead;
		uint32 out = 0;

		memset(ring, 0x20, sizeof(ring));

		while (out < dstSize) {
			const int c = decodeChar();

			if (c < 256) {
				dst[out++] = c;
				ring[r] = c;
				r = (r + 1) & (kRing - 1);
				continue;
			}

			const uint32 start = (r - decodePosition() - 1) & (kRing - 1);
			const int length = c - 255 + 2;

			for (int k = 0; k < length && out < dstSize; k++) {
				const byte value = ring[(start + k) & (kRing - 1)];

				dst[out++] = value;
				ring[r] = value;
				r = (r + 1) & (kRing - 1);
			}
		}
	}

private:
	enum {
		kRing = 4096,
		kLookahead = 60,
		kChars = 314,
		kNodes = 627,
		kRoot = 626,
		kMaxFreq = 0x8000
	};

	const byte *_src;
	uint32 _size;
	uint32 _pos = 0;
	uint32 _buffer = 0;
	int _bits = 0;
	uint16 _freq[kNodes + 1];
	int16 _prnt[kNodes + kChars];
	int16 _son[kNodes];
	byte _dCode[256];
	byte _dLen[256];

	void fill() {
		while (_bits <= 8) {
			const uint32 value = _pos < _size ? _src[_pos] : 0;

			_pos++;
			_buffer |= value << (8 - _bits);
			_bits += 8;
		}
	}

	int getBit() {
		fill();

		const int bit = (_buffer >> 15) & 1;

		_buffer = (_buffer << 1) & 0xFFFF;
		_bits--;

		return bit;
	}

	int getByte() {
		fill();

		const int value = _buffer >> 8;

		_buffer = (_buffer << 8) & 0xFFFF;
		_bits -= 8;

		return value;
	}

	void rebuild() {
		int j = 0;

		for (int i = 0; i < kNodes; i++) {
			if (_son[i] >= kNodes) {
				_freq[j] = (_freq[i] + 1) >> 1;
				_son[j] = _son[i];
				j++;
			}
		}

		for (int i = 0, node = kChars; node < kNodes; i += 2, node++) {
			const uint16 f = _freq[node] = _freq[i] + _freq[i + 1];
			int k = node - 1;

			while (f < _freq[k])
				k--;

			k++;

			const int count = node - k;

			memmove(&_freq[k + 1], &_freq[k], count * sizeof(uint16));
			_freq[k] = f;
			memmove(&_son[k + 1], &_son[k], count * sizeof(int16));
			_son[k] = i;
		}

		for (int i = 0; i < kNodes; i++) {
			const int k = _son[i];

			_prnt[k] = i;

			if (k < kNodes)
				_prnt[k + 1] = i;
		}
	}

	void update(int c) {
		if (_freq[kRoot] == kMaxFreq)
			rebuild();

		c = _prnt[c + kNodes];

		do {
			const uint16 k = ++_freq[c];
			int l = c + 1;

			if (k > _freq[l]) {
				while (k > _freq[l + 1])
					l++;

				_freq[c] = _freq[l];
				_freq[l] = k;

				const int i = _son[c];

				_prnt[i] = l;

				if (i < kNodes)
					_prnt[i + 1] = l;

				const int j = _son[l];

				_son[l] = i;
				_prnt[j] = c;

				if (j < kNodes)
					_prnt[j + 1] = c;

				_son[c] = j;
				c = l;
			}

			c = _prnt[c];
		} while (c != 0);
	}

	int decodeChar() {
		int c = _son[kRoot];

		while (c < kNodes)
			c = _son[c + getBit()];

		c -= kNodes;
		update(c);

		return c;
	}

	int decodePosition() {
		int i = getByte();
		const int c = _dCode[i] << 6;

		for (int j = _dLen[i] - 2; j > 0; j--)
			i = (i << 1) + getBit();

		return c | (i & 0x3F);
	}
};

} // End of anonymous namespace

// rsLoad (Ngi32 #82) for the pack method 0x80 (movie BEAR19Z.MV, FADE.NL)
void ngiUnpackLzhuf(const byte *src, uint32 srcSize, byte *dst, uint32 dstSize) {
	LzhufDecoder decoder(src, srcSize);

	decoder.unpack(dst, dstSize);
}

NGIArchive *makeNGIArchive(const Common::Path &name) {
	return new NGIArchive(name);
}

} // End of namespace NGI
