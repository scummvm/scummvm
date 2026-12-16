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

#include "common/formats/c64_disk_image.h"

#include "common/endian.h"
#include "common/memstream.h"
#include "common/path.h"
#include "common/stream.h"
#include "common/textconsole.h"

namespace Common {

namespace {

enum {
	kSectorSize = 256,
	kBamTrack = 18,
	kEntriesPerSector = 8,
	kDirectoryEntrySize = 32,
	kNameOffset = 5,
	kNameLength = 16,
	kNamePadding = 0xa0,
	kBlockCountOffset = 30,
	kEntryClosedFlag = 0x80,
	kEntryTypeMask = 0x07,
	kEntryTypeSeq = 1,
	kEntryTypeUsr = 3,
	kDataBytesPerSector = 254,
	kSectorOk = 1
};

const uint kTrackCounts[] = { 35, 40, 42 };

// DOS error numbers of the error codes of an error table, as reported by the drive
uint dosErrorNumber(byte code) {
	switch (code) {
	case 0x02:
	case 0x03:
	case 0x04:
	case 0x05:
	case 0x06:
	case 0x07:
	case 0x08:
	case 0x09:
	case 0x0a:
	case 0x0b:
		return 18 + code;
	case 0x0f:
		return 74;
	default:
		return 0;
	}
}

} // End of anonymous namespace

uint C64DiskImage::sectorsOnTrack(uint track) {
	if (track <= 17)
		return 21;
	if (track <= 24)
		return 19;
	if (track <= 30)
		return 18;
	return 17;
}

String C64DiskImage::escapePetsciiName(const byte *name) {
	uint length = kNameLength;
	while (length && name[length - 1] == kNamePadding)
		--length;

	String result;
	for (uint i = 0; i < length; i++) {
		byte c = name[i];
		if (c >= 32 && c <= 126 && c != '/' && c != '\\' && c != ':' && c != '%')
			result += (char)c;
		else
			result += String::format("%%%02X", c);
	}
	return result;
}

void C64DiskImage::reportBadSector(byte track, byte sector, uint index, byte code) const {
	if (_reported[index])
		return;
	_reported[index] = 1;

	String cause = String::format("error code %u", code);
	if (uint dosError = dosErrorNumber(code))
		cause += String::format(", DOS error %u", dosError);
	warning("C64DiskImage: bad sector %u/%u (%s), %s", track, sector, cause.c_str(),
	        (_flags & kC64IgnoreBadSectors) ? "ignored" : "unreadable");
}

bool C64DiskImage::readSector(byte track, byte sector, const byte *&data, uint &index) const {
	if (!track || track > _tracks || sector >= sectorsOnTrack(track))
		return false;

	index = sector;
	for (uint t = 1; t < track; t++)
		index += sectorsOnTrack(t);

	// The error table follows the sectors, one byte each
	if (_hasErrorTable) {
		byte code = _image[_sectorCount * kSectorSize + index];
		if (code != kSectorOk) {
			reportBadSector(track, sector, index, code);
			if (!(_flags & kC64IgnoreBadSectors))
				return false;
		}
	}

	data = _image.data() + index * kSectorSize;
	return true;
}

bool C64DiskImage::load(SeekableReadStream &stream, uint32 flags) {
	_flags = flags;

	for (uint trackCount : kTrackCounts) {
		uint sectorCount = 0;
		for (uint t = 1; t <= trackCount; t++)
			sectorCount += sectorsOnTrack(t);

		int64 size = (int64)sectorCount * kSectorSize;
		if (stream.size() == size || stream.size() == size + (int64)sectorCount) {
			_tracks = trackCount;
			_sectorCount = sectorCount;
			_hasErrorTable = stream.size() != size;
			break;
		}
	}

	if (!_tracks || !stream.seek(0))
		return false;

	_image.resize(stream.size());
	if (stream.read(_image.data(), _image.size()) != _image.size())
		return false;

	_reported.resize(_sectorCount);

	const byte *bam;
	uint index;
	if (!readSector(kBamTrack, 0, bam, index))
		return false;

	// The BAM sector links to the first directory sector
	byte track = bam[0];
	byte sector = bam[1];
	Array<byte> visited;
	visited.resize(_sectorCount);

	while (track) {
		const byte *directory;
		if (!readSector(track, sector, directory, index) || visited[index])
			return false;
		visited[index] = 1;

		for (uint i = 0; i < kEntriesPerSector; i++) {
			const byte *record = directory + i * kDirectoryEntrySize;
			byte type = record[2];
			uint fileType = type & kEntryTypeMask;
			if (type & kEntryClosedFlag) {
				if (fileType < kEntryTypeSeq || fileType > kEntryTypeUsr)
					continue;
			} else if (!(_flags & kC64IncludeScratched) || !record[3]) {
				continue;
			}

			C64DiskEntry entry;
			entry._name = escapePetsciiName(record + kNameOffset);
			if (entry._name.empty())
				continue;

			entry._type = type;
			entry._track = record[3];
			entry._sector = record[4];
			entry._blocks = READ_LE_UINT16(record + kBlockCountOffset);
			_entries.push_back(entry);
		}

		track = directory[0];
		sector = directory[1];
	}

	return true;
}

const C64DiskEntry *C64DiskImage::findEntry(const Path &path) const {
	String name = path.toString('/');
	const C64DiskEntry *scratched = nullptr;
	for (const C64DiskEntry &entry : _entries) {
		if (!entry._name.equalsIgnoreCase(name))
			continue;
		if (entry.isClosed())
			return &entry;
		if (!scratched)
			scratched = &entry;
	}
	return scratched;
}

bool C64DiskImage::hasFile(const Path &path) const {
	return findEntry(path) != nullptr;
}

int C64DiskImage::listMembers(ArchiveMemberList &list) const {
	for (const C64DiskEntry &entry : _entries)
		list.push_back(ArchiveMemberPtr(new GenericArchiveMember(entry._name, *this)));
	return _entries.size();
}

const ArchiveMemberPtr C64DiskImage::getMember(const Path &path) const {
	if (!hasFile(path))
		return ArchiveMemberPtr();
	return ArchiveMemberPtr(new GenericArchiveMember(path, *this));
}

SeekableReadStream *C64DiskImage::createReadStreamForMember(const Path &path) const {
	const C64DiskEntry *entry = findEntry(path);
	if (!entry || !entry->_track)
		return nullptr;

	byte track = entry->_track;
	byte sector = entry->_sector;
	Array<byte> visited;
	visited.resize(_sectorCount);
	MemoryWriteStreamDynamic output(DisposeAfterUse::NO);

	while (track) {
		const byte *block;
		uint index;
		if (!readSector(track, sector, block, index) || visited[index]) {
			free(output.getData());
			return nullptr;
		}
		visited[index] = 1;

		// In the last sector, the second link byte is the index of the last used byte
		uint length = kDataBytesPerSector;
		if (!block[0])
			length = block[1] ? block[1] - 1 : kDataBytesPerSector + 1;
		if (length > kDataBytesPerSector) {
			free(output.getData());
			return nullptr;
		}

		output.write(block + 2, length);
		track = block[0];
		sector = block[1];
	}

	return new MemoryReadStream(output.getData(), output.size(), DisposeAfterUse::YES);
}

C64DiskImage *makeC64DiskImage(SeekableReadStream &stream, uint32 flags) {
	C64DiskImage *archive = new C64DiskImage();
	if (!archive->load(stream, flags)) {
		delete archive;
		return nullptr;
	}
	return archive;
}

} // End of namespace Common
