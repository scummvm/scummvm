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

#include "common/debug.h"
#include "common/file.h"
#include "common/memstream.h"
#include "common/textconsole.h"

#include "magicturn/detection.h"
#include "magicturn/nresarchive.h"

namespace MagicTurn {

NResArchive::NResArchive(const Common::Path &filename) : _filename(filename) {
	const uint32 kVersion = 0x100;
	const uint32 kHeaderSize = 16;
	const uint32 kEntrySize = 64;
	const uint32 kNameSize = 36;

	Common::File *file = new Common::File();
	_stream.reset(file);
	if (!file->open(filename))
		error("Could not open %s", filename.toString().c_str());

	const uint32 tag = file->readUint32BE();
	const uint32 version = file->readUint32LE();
	const uint32 count = file->readUint32LE();
	const uint32 size = file->readUint32LE();
	if (tag != MKTAG('N', 'R', 'e', 's') || version != kVersion || size != file->size() || count > (size - kHeaderSize) / kEntrySize)
		error("%s is not a valid NRes archive", filename.toString().c_str());

	// The directory is at the end of the file
	file->seek(size - count * kEntrySize);
	_entries.resize(count);
	for (Entry &entry : _entries) {
		entry.type = file->readUint32LE();
		entry.attribute1 = file->readUint32LE();
		entry.attribute2 = file->readUint32LE();
		entry.size = file->readUint32LE();
		entry.attribute3 = file->readUint32LE();
		entry.name = file->readString(0, kNameSize);
		entry.offset = file->readUint32LE();
		file->skip(4); // Index in alphabetical order
		if (entry.offset > size || entry.size > size - entry.offset)
			error("Invalid entry %s in %s", entry.name.c_str(), filename.toString().c_str());
	}
	debugC(kDebugLoading, "Opened archive %s, %d entries", filename.toString().c_str(), count);
}

const NResArchive::Entry *NResArchive::findEntry(uint32 type) const {
	for (const Entry &entry : _entries) {
		if (entry.type == type)
			return &entry;
	}
	return nullptr;
}

const NResArchive::Entry *NResArchive::findEntry(const Common::Path &path) const {
	const Common::String name = path.toString();
	for (const Entry &entry : _entries) {
		if (entry.name.equalsIgnoreCase(name))
			return &entry;
	}
	return nullptr;
}

bool NResArchive::hasFile(const Common::Path &path) const {
	return findEntry(path) != nullptr;
}

int NResArchive::listMembers(Common::ArchiveMemberList &list) const {
	for (const Entry &entry : _entries)
		list.push_back(Common::ArchiveMemberPtr(new Common::GenericArchiveMember(Common::Path(entry.name), *this)));
	return _entries.size();
}

const Common::ArchiveMemberPtr NResArchive::getMember(const Common::Path &path) const {
	if (!hasFile(path))
		return Common::ArchiveMemberPtr();
	return Common::ArchiveMemberPtr(new Common::GenericArchiveMember(path, *this));
}

Common::SeekableReadStream *NResArchive::createReadStreamForMember(const Common::Path &path) const {
	const Entry *entry = findEntry(path);
	return entry ? createReadStreamForEntry(*entry) : nullptr;
}

Common::SeekableReadStream *NResArchive::createReadStreamForEntry(const Entry &entry) const {
	if (entry.size == 0)
		return new Common::MemoryReadStream(nullptr, 0);
	_stream->seek(entry.offset);
	return _stream->readStream(entry.size);
}

Common::SeekableReadStream *NResArchive::createReadStreamForType(uint32 type) const {
	const Entry *entry = findEntry(type);
	if (!entry)
		error("Could not find an entry of type %d in %s", type, _filename.toString().c_str());
	return createReadStreamForEntry(*entry);
}

} // End of namespace MagicTurn
