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

#include "common/memstream.h"
#include "common/savefile.h"

#include "common/macresman.h"
#include "common/memstream.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/util.h"

#include "director/castmember/castmember.h"

namespace Director {

static const uint32 kMovieChunkId = 1024;	// The owner of the chunks of the movie, but there can also be a chunk with this number

struct SavedKey {
	uint32 child;
	uint32 parent;
	uint32 tag;
};

// The original looks them up by a binary search
static bool compareKeys(const SavedKey &a, const SavedKey &b) {
	if (a.parent != b.parent)
		return a.parent < b.parent;
	if (a.tag != b.tag)
		return a.tag < b.tag;
	return a.child < b.child;
}

static bool isMediaOfMember(uint32 tag) {
	switch (tag) {
	case MKTAG('A', 'L', 'F', 'A'):
	case MKTAG('B', 'I', 'T', 'D'):
	case MKTAG('C', 'L', 'U', 'T'):
	case MKTAG('D', 'I', 'B', ' '):
	case MKTAG('P', 'I', 'C', 'T'):
	case MKTAG('R', 'T', 'E', '0'):
	case MKTAG('R', 'T', 'E', '1'):
	case MKTAG('R', 'T', 'E', '2'):
	case MKTAG('S', 'C', 'V', 'W'):
	case MKTAG('S', 'N', 'D', ' '):
	case MKTAG('S', 'T', 'X', 'T'):
	case MKTAG('T', 'h', 'u', 'm'):
	case MKTAG('X', 'M', 'E', 'D'):
	case MKTAG('c', 'u', 'p', 't'):
	case MKTAG('e', 'd', 'i', 'M'):
	case MKTAG('s', 'n', 'd', ' '):
	case MKTAG('s', 'n', 'd', 'H'):
	case MKTAG('s', 'n', 'd', 'S'):
		return true;
	default:
		return false;
	}
}

// The contents of a movie or cast file while it is saved. The places of the chunks
// do not change, because some chunks contain the numbers of others.
struct SavedFile {
	Common::Array<SavedChunk> chunks;
	Common::Array<SavedKey> keys;

	uint32 addChunk(const SavedChunk &chunk) {
		if (chunks.size() == kMovieChunkId)
			chunks.push_back(SavedChunk());
		chunks.push_back(chunk);
		return chunks.size() - 1;
	}

	void addChild(uint32 parent, const SavedChunk &chunk) {
		SavedKey key = { addChunk(chunk), parent, chunk.tag };
		keys.push_back(key);
	}

	// 0 if there is none
	uint32 findChild(uint32 parent, uint32 tag) const {
		for (const auto &key : keys)
			if (key.parent == parent && key.tag == tag)
				return key.child;
		return 0;
	}

	// Without a member all of its chunks
	void removeMedia(uint32 parent, CastMember *member = nullptr) {
		for (uint i = 0; i < keys.size();) {
			const SavedKey key = keys[i];
			const bool isOwn = parent != kMovieChunkId || isMediaOfMember(key.tag);
			if (key.parent == parent && isOwn && (!member || member->isMediaTag(key.tag) || key.tag == MKTAG('T', 'h', 'u', 'm'))) {
				chunks[key.child] = SavedChunk();
				keys.remove_at(i);
			} else {
				i++;
			}
		}
	}

	Common::Array<byte> getData(uint32 index) const {
		const SavedChunk &chunk = chunks[index];
		if (!chunk.source)
			return chunk.data;

		Common::SeekableReadStreamEndian *stream = chunk.source->getResource(chunk.tag, chunk.sourceIndex);
		Common::Array<byte> data(stream->size());
		stream->read(data.data(), data.size());
		delete stream;
		return data;
	}

	void setData(uint32 index, const Common::Array<byte> &data) {
		chunks[index].source = nullptr;
		chunks[index].data = data;
	}
};

// Sets the numbers of the first and the last member in the list of the cast libraries
static bool setCastRange(Common::Array<byte> &list, uint castLib, uint16 first, uint16 last) {
	if (list.size() < 10)
		return false;

	const uint32 tableStart = READ_BE_UINT32(&list[0]);
	const uint32 item = (castLib - 1) * READ_BE_UINT16(&list[8]) + 4;
	if (tableStart + 2 > list.size())
		return false;

	const uint32 count = READ_BE_UINT16(&list[tableStart]);
	if (item >= count || tableStart + 6 + count * 4 > list.size())
		return false;

	const uint32 pos = tableStart + 6 + count * 4 + READ_BE_UINT32(&list[tableStart + 2 + item * 4]);
	if (pos + 4 > list.size())
		return false;

	WRITE_BE_UINT16(&list[pos], first);
	WRITE_BE_UINT16(&list[pos + 2], last);

	return true;
}

static void insertUint32(Common::Array<byte> &data, uint32 pos, uint32 value) {
	byte bytes[4];
	WRITE_BE_UINT32(bytes, value);
	data.insert_at(pos, Common::Array<byte>(bytes, 4));
}

// A list with the number, platform and place of the name of each font, then the names
// Before D7 the names have to be sorted
static bool addFont(Common::Array<byte> &map, uint16 id, uint16 platform, const Common::String &name, bool isSorted) {
	const uint32 kHeaderSize = 36, kNamesHeaderSize = 18;
	if (map.empty()) {
		map.resize(kHeaderSize + kNamesHeaderSize);
		WRITE_BE_UINT32(&map[0], kHeaderSize - 8);
		WRITE_BE_UINT32(&map[4], kNamesHeaderSize);
		WRITE_BE_UINT32(&map[kHeaderSize + 8], kNamesHeaderSize);
		WRITE_BE_UINT32(&map[kHeaderSize + 12], kNamesHeaderSize);
	}

	if (map.size() < kHeaderSize)
		return false;

	uint32 namesStart = 8 + READ_BE_UINT32(&map[0]);
	const uint32 used = READ_BE_UINT32(&map[16]), total = READ_BE_UINT32(&map[20]);
	if (used > total || kHeaderSize + total * 8 > namesStart || namesStart + kNamesHeaderSize > map.size())
		return false;

	if (used == total) {
		insertUint32(map, namesStart, 0);
		insertUint32(map, namesStart, 0);
		namesStart += 8;
		WRITE_BE_UINT32(&map[0], namesStart - 8);
		WRITE_BE_UINT32(&map[20], total + 1);
	}

	uint32 offset = READ_BE_UINT32(&map[namesStart + 8]);
	if (namesStart + offset > map.size() || offset < kNamesHeaderSize)
		return false;

	uint32 index = used;
	for (; isSorted && index > 0; index--) {
		const uint32 other = namesStart + READ_BE_UINT32(&map[kHeaderSize + (index - 1) * 8]);
		if (other + 4 > map.size() || READ_BE_UINT32(&map[other]) > map.size() - other - 4)
			return false;
		if (Common::String((const char *)&map[other] + 4, READ_BE_UINT32(&map[other])).compareToIgnoreCase(name) <= 0)
			break;
	}

	WRITE_BE_UINT32(&map[16], used + 1);
	byte *entry = &map[kHeaderSize + index * 8];
	memmove(entry + 8, entry, (used - index) * 8);
	WRITE_BE_UINT32(entry, offset);
	WRITE_BE_UINT16(entry + 4, platform);
	WRITE_BE_UINT16(entry + 6, id);

	map.resize(namesStart + offset);
	insertUint32(map, map.size(), name.size());
	for (uint i = 0; i < ((name.size() + 3) & ~3); i++)
		map.push_back(i < name.size() ? name[i] : 0);
	offset = map.size() - namesStart;
	WRITE_BE_UINT32(&map[4], offset);
	WRITE_BE_UINT32(&map[namesStart + 8], offset);
	WRITE_BE_UINT32(&map[namesStart + 12], offset);

	return true;
}

static Common::Array<Cast *> getCastsOfArchive(Movie *movie, const Archive *archive) {
	Common::Array<Cast *> casts;
	for (auto &it : *movie->getCasts()) {
		if (it._value->getArchive().get() == archive)
			casts.push_back(it._value);
	}

	if (movie->getSharedCast() && movie->getSharedCast()->getArchive().get() == archive)
		casts.push_back(movie->getSharedCast());
	return casts;
}

// Rather nothing than a movie without some of the changes
static bool canSaveCasts(const Common::Array<Cast *> &casts, const Common::String &filename) {
	for (Cast *cast : casts) {
		if (cast->hasUnsavableChanges()) {
			warning("Archive::writeToFile(): not saving '%s': modified cast members would lose their changes", filename.c_str());
			return false;
		}
	}
	return true;
}

static Common::OutSaveFile *openSaveFile(const Common::String &filename, Common::String &saveFileName) {
	// Normalise the name the same way the movie loader does, so the key
	// the save is stored under matches the one used when the movie is later loaded by fileName.
	// Otherwise e.g. saving "C:\SCORES.DXR" and loading it back (which resolves
	// to "SCORES.DXR") would not find the saved file.
	saveFileName = g_director->getTargetName() + "-" + convertPath(filename);

	// Don't open the save file as compressed which doesn't support seeking
	Common::OutSaveFile *saveFile = g_engine->getSaveFileManager()->openForSaving(saveFileName, false);
	if (!saveFile)
		warning("Archive::writeToFile(): Failed to open file %s for saving", saveFileName.c_str());

	return saveFile;
}

static bool closeSaveFile(Common::OutSaveFile *saveFile, const Common::String &saveFileName, bool result) {
	saveFile->finalize();
	result = result && !saveFile->err();
	delete saveFile;
	if (!result) {
		warning("Archive::writeToFile(): Error saving the file %s", saveFileName.c_str());
		return false;
	}

	debugC(3, kDebugSaving, "Archive::writeToFile(): Saved as file %s", saveFileName.c_str());

	// Add to search index
	((SavedArchive *)SearchMan.getArchive(kSavedFilesArchive))->_addFile(saveFileName);
	return true;
}

bool Movie::save(const Common::String &filename) {
	bool result = getArchive()->writeToFile(filename, this);

	// The external casts are saved, too
	for (const auto &it : _casts) {
		Cast *cast = it._value;
		if (cast->_isExternal && cast->_loadedCast && cast->getArchive() && cast->isEdited())
			result &= cast->getArchive()->writeToFile("", this, cast);
	}

	// saveMovie of Director 4 leaves the shared cast alone, before there was no such command
	if (g_director->getVersion() < 400 && _sharedCast && _sharedCast->_loadedCast && _sharedCast->getArchive() && _sharedCast->isEdited())
		result &= _sharedCast->getArchive()->writeToFile("", this, _sharedCast);

	return result;
}

// Movies before Director 4 have no table which connects the resources: those of a member have its number
bool Archive::writeToFile(Common::String filename, Movie *movie, Cast *cast) {
	if (filename.empty())
		filename = cast ? getFileName() : movie->getMacName();

	const Common::Array<Cast *> casts = getCastsOfArchive(movie, this);
	if (!canSaveCasts(casts, filename))
		return false;

	if (!cast && movie->getScore()->isRecorded()) {
		warning("STUB: Archive::writeToFile(): not saving '%s': no writer for a recorded score before Director 5", filename.c_str());
		return false;
	}

	SavedResources resources;
	collectResources(resources);
	for (Cast *it : casts) {
		if (!saveOldCast(resources, it))
			return false;
	}

	Common::String saveFileName;
	Common::OutSaveFile *saveFile = openSaveFile(filename, saveFileName);
	return saveFile && closeSaveFile(saveFile, saveFileName, writeResources(resources, *saveFile));
}

static Common::Array<byte> readAll(Common::SeekableReadStream *stream) {
	Common::Array<byte> data(stream->size());
	if (!data.empty())
		stream->read(data.data(), data.size());
	delete stream;
	return data;
}

static int findResource(const SavedResources &resources, uint32 type, int id = -1) {
	for (uint i = 0; i < resources.size(); i++) {
		if (resources[i].type == type && (id == -1 || resources[i].id == (uint32)id))
			return i;
	}
	return -1;
}

static void setResource(SavedResources &resources, uint32 type, uint32 id, const Common::Array<byte> &data) {
	int index = findResource(resources, type, id);
	if (index == -1) {
		SavedResource res;
		res.type = res.tag = type;
		res.id = id;
		index = resources.size();
		resources.push_back(res);
	}

	resources[index].data = data;
}

static void removeMedia(SavedResources &resources, uint32 id, CastMember *member = nullptr) {
	for (uint i = 0; i < resources.size();) {
		const SavedResource &res = resources[i];
		if (res.id == id && isMediaOfMember(res.type) && (!member || member->isMediaTag(res.type)))
			resources.remove_at(i);
		else
			i++;
	}
}

// The numbers of the fonts, then their names
static void addOldFont(Common::Array<byte> &map, uint16 id, const Common::String &name) {
	if (map.size() < 2)
		map.resize(2);
	const uint16 count = READ_BE_UINT16(&map[0]);
	const byte number[] = { (byte)(id >> 8), (byte)id };
	map.insert_at(MIN<uint32>(2 + count * 2, map.size()), Common::Array<byte>(number, 2));
	WRITE_BE_UINT16(&map[0], count + 1);

	const Common::String text = name.substr(0, 255);
	map.push_back(text.size());
	for (uint i = 0; i < text.size(); i++)
		map.push_back(text[i]);
}

bool Archive::saveOldCast(SavedResources &resources, Cast *cast) {
	if (!cast->_loadedCast || !cast->isEdited())
		return true;

	const int table = findResource(resources, MKTAG('V', 'W', 'C', 'R'));
	const int config = findResource(resources, MKTAG('V', 'W', 'C', 'F'));
	if (table == -1 || config == -1 || resources[config].data.size() < 16) {
		warning("STUB: Archive::saveOldCast(): '%s' has no table of the cast members", getFileName().c_str());
		return false;
	}

	// Each member has its size and that many bytes, an empty place has the size 0
	Common::HashMap<int, Common::Array<byte> > entries;
	int first = cast->_castArrayStart, last = cast->_castArrayEnd;
	uint32 pos = 0;
	for (int id = first; id <= last && pos < resources[table].data.size(); id++) {
		const Common::Array<byte> &data = resources[table].data;
		const uint32 size = MIN<uint32>(1 + data[pos], data.size() - pos);
		entries[id] = Common::Array<byte>(&data[pos], size);
		pos += size;
	}

	for (const auto &it : *cast->_loadedCast) {
		CastMember *member = it._value;
		const uint32 resourceId = it._key + cast->_castIDoffset;
		if (member->_index == (int32)resourceId && !member->isEdited())
			continue;

		first = MIN(first, it._key);
		last = MAX(last, it._key);
		saveOldMember(resources, member, resourceId);
		Common::MemoryWriteStreamDynamic entry(DisposeAfterUse::YES);
		member->writeVWCREntry(&entry);
		entries[it._key] = Common::Array<byte>(entry.getData(), entry.size());
	}

	for (const auto &it : cast->_erasedMembers) {
		const int id = it._key;
		if (cast->_loadedCast->contains(id))
			continue;

		removeMedia(resources, id + cast->_castIDoffset);
		const int info = findResource(resources, MKTAG('V', 'W', 'C', 'I'), id + cast->_castIDoffset);
		if (info != -1)
			resources.remove_at(info);
		entries.erase(id);
	}

	Common::Array<byte> data;
	for (int id = first; id <= last; id++) {
		if (entries.contains(id))
			data.push_back(entries[id]);
		else
			data.push_back(0);
	}

	setResource(resources, MKTAG('V', 'W', 'C', 'R'), cast->_castIDoffset, data);

	SavedResource &settings = resources[findResource(resources, MKTAG('V', 'W', 'C', 'F'))];
	cast->updateConfig(settings.data, first, last);

	if (!cast->_newFonts.empty()) {
		const int fonts = findResource(resources, MKTAG('V', 'W', 'F', 'M'));
		const uint32 id = fonts == -1 ? cast->_castIDoffset : resources[fonts].id;
		data.clear();

		if (fonts != -1)
			data = resources[fonts].data;
		for (const auto &font : cast->_newFonts)
			addOldFont(data, font._key, font._value);
		setResource(resources, MKTAG('V', 'W', 'F', 'M'), id, data);
	}

	return true;
}

void Archive::saveOldMember(SavedResources &resources, CastMember *member, uint32 id) {
	debugC(5, kDebugSaving, "Archive::saveOldMember(): %s member %d", castType2str(member->_type), member->getID());

	Common::MemoryWriteStreamDynamic info(DisposeAfterUse::YES);
	member->getCast()->writeCastInfo(&info, member->getID());
	if (info.size())
		setResource(resources, MKTAG('V', 'W', 'C', 'I'), id, Common::Array<byte>(info.getData(), info.size()));

	bool hasMedia = !member->isMediaChanged();
	if (member->_index != (int32)id) {
		removeMedia(resources, id);
		Archive *source = member->_mediaArchive ? member->_mediaArchive.get() : this;
		const bool isKept = hasMedia;
		hasMedia = false;

		for (const auto &child : member->_mediaArchive ? member->_mediaChildren : member->_children) {
			if (!isKept || !isMediaOfMember(child.tag) || !source->hasResource(child.tag, child.index))
				continue;

			hasMedia = true;
			setResource(resources, child.tag, id, readAll(source->getResource(child.tag, child.index)));
		}
	} else if (!hasMedia) {
		removeMedia(resources, id, member);
	}

	if (!hasMedia) {
		Common::Array<SavedChunk> media;
		member->writeMedia(media);
		for (const auto &it : media)
			setResource(resources, it.tag, id, it.data);
	}
}

void MacArchive::collectResources(SavedResources &resources) {
	for (uint32 type : _resFork->getResTagArray()) {
		for (uint16 id : _resFork->getResIDArray(type)) {
			SavedResource res;
			res.type = res.tag = type;
			res.id = id;
			res.attributes = _resFork->getResAttributes(type, id);
			res.name = _resFork->getResName(type, id);
			if (Common::SeekableReadStream *stream = _resFork->getResource(type, id))	// There is none for an empty one
				res.data = readAll(stream);

			resources.push_back(res);
		}
	}
}

// MacBinary, because the files of the host system have no resources
bool MacArchive::writeResources(const SavedResources &resources, Common::SeekableWriteStream &stream) {
	Common::Array<Common::MacResManager::NewResource> list(resources.size());
	for (uint i = 0; i < resources.size(); i++) {
		list[i].type = resources[i].tag;
		list[i].id = resources[i].id;
		list[i].attributes = resources[i].attributes;
		list[i].name = resources[i].name;
		list[i].data = resources[i].data;
	}

	Common::MemoryWriteStreamDynamic fork(DisposeAfterUse::YES);
	if (!list.empty() && !Common::MacResManager::writeResFork(fork, list)) {
		warning("MacArchive::writeResources(): '%s' is too large for a resource fork", getFileName().c_str());
		return false;
	}

	Common::MemoryReadStream forkData(fork.getData(), fork.size());

	Common::MacFinderInfo info;
	if (!Common::MacResManager::getFileFinderInfo(_resFork->getBaseFileName(), info)) {
		info.type = g_director->getVersion() < 300 ? MKTAG('V', 'W', 'P', 'R') : MKTAG('V', 'W', 'M', 'D');
		info.creator = MKTAG('M', 'M', 'D', 'R');
	}

	// VideoWorks has its movies there. For a file which is nothing but the resources, this is the same again
	Common::ScopedPtr<Common::SeekableReadStream> dataFork(getDataFork());
	if (dataFork && _resFork->hasResFork() && dataFork->size() == (int64)_resFork->getResForkSize())
		dataFork.reset();

	Common::MacResManager::writeMacBinary(&stream, dataFork.get(), &forkData, getFileName(), info);
	return true;
}

static bool compareOffsets(const Resource &a, const Resource &b) {
	return a.offset < b.offset;
}

void RIFFArchive::collectResources(SavedResources &resources) {
	Common::Array<Resource> list;
	for (const auto &type : _types) {
		for (const auto &it : type._value)
			list.push_back(it._value);
	}
	Common::sort(list.begin(), list.end(), compareOffsets);

	for (const auto &it : list) {
		if (it.tag == MKTAG('C', 'F', 'T', 'C'))	// The table itself
			continue;

		SavedResource res;
		res.type = it.tag;
		_stream->seek(_startOffset + it.offset);

		res.tag = _stream->readUint32BE();
		res.id = it.index;
		res.name = it.name;
		res.data = readAll(getResource(it.tag, it.index));
		resources.push_back(res);
	}
}

// Brings the data to an even place
static bool hasPadding(const SavedResource &res) {
	return !(res.name.size() & 1);
}

// The tag of sounds is in lower case as on the Mac, in some files all are
static uint32 getFileTag(const SavedResource &res, bool isLowerCase) {
	if (!isLowerCase && res.type != MKTAG('S', 'N', 'D', ' '))
		return res.tag;
	uint32 tag = 0;
	for (int shift = 24; shift >= 0; shift -= 8)
		tag |= (uint32)tolower((res.tag >> shift) & 0xff) << shift;
	return tag;
}

bool RIFFArchive::writeResources(const SavedResources &resources, Common::SeekableWriteStream &stream) {
	const uint32 kNumFreeEntries = 15, kEntrySize = 16;
	const uint32 tableSize = 4 + (1 + resources.size() + kNumFreeEntries) * kEntrySize;

	const int config = findResource(resources, MKTAG('V', 'W', 'C', 'F'));
	const bool isLowerCase = config != -1 && resources[config].tag == MKTAG('v', 'w', 'c', 'f');

	// The number, the name with its length, the padding and the data
	Common::Array<uint32> sizes;
	uint32 fileSize = 20 + tableSize;
	for (const auto &res : resources) {
		sizes.push_back(4 + 1 + res.name.size() + hasPadding(res) + res.data.size());
		fileSize += (8 + sizes.back() + 1) & ~1;
	}

	stream.writeUint32BE(MKTAG('R', 'I', 'F', 'F'));
	stream.writeUint32LE(fileSize);
	stream.writeUint32BE(MKTAG('R', 'M', 'M', 'P'));
	stream.writeUint32BE(MKTAG('C', 'F', 'T', 'C'));
	stream.writeUint32LE(tableSize);
	stream.writeUint32LE(0);

	stream.writeUint32BE(MKTAG('C', 'F', 'T', 'C'));
	stream.writeUint32LE(tableSize);
	stream.writeUint32LE(0);
	stream.writeUint32LE(12);

	uint32 offset = 20 + tableSize;
	for (uint i = 0; i < resources.size(); i++) {
		stream.writeUint32BE(getFileTag(resources[i], isLowerCase));
		stream.writeUint32LE(sizes[i]);
		stream.writeUint32LE(resources[i].id);
		stream.writeUint32LE(offset);
		offset += (8 + sizes[i] + 1) & ~1;
	}

	for (uint i = 0; i < kNumFreeEntries * kEntrySize; i++)
		stream.writeByte(0);

	for (uint i = 0; i < resources.size(); i++) {
		const SavedResource &res = resources[i];
		stream.writeUint32BE(getFileTag(res, isLowerCase));
		stream.writeUint32LE(sizes[i]);
		stream.writeUint32LE(res.id);
		stream.writeByte(res.name.size());
		stream.writeString(res.name);

		if (hasPadding(res))
			stream.writeByte(0);
		if (!res.data.empty())
			stream.write(res.data.data(), res.data.size());
		if (sizes[i] & 1)
			stream.writeByte(0);
	}

	return true;
}

bool RIFXArchive::writeToFile(Common::String filename, Movie *movie, Cast *cast) {
	if (_rifxType == MKTAG('F', 'G', 'D', 'M') || _rifxType == MKTAG('F', 'G', 'D', 'C')) {
		// Neither can Director
		warning("RIFXArchive::writeToFile(): '%s' is compressed and cannot be saved", getFileName().c_str());
		return false;
	}

	if (filename.empty())
		filename = cast ? getFileName() : movie->getMacName();

	const Common::Array<Cast *> casts = getCastsOfArchive(movie, this);
	if (!canSaveCasts(casts, filename))
		return false;

	SavedFile file;
	collectChunks(file);
	for (Cast *it : casts)
		saveCast(file, it);
	if (movie->getArchive().get() == this)
		saveSettings(file, movie);
	if (!cast && !saveScore(file, movie->getScore()))
		return false;

	Common::String saveFileName;
	Common::OutSaveFile *saveFile = openSaveFile(filename, saveFileName);
	return saveFile && closeSaveFile(saveFile, saveFileName, writeChunks(file, saveFile));
}

void RIFXArchive::collectChunks(SavedFile &file) {
	file.chunks.resize(_resources.size());
	for (const auto &res : _resources) {
		if (res->tag != MKTAG('f', 'r', 'e', 'e') && res->tag != MKTAG('j', 'u', 'n', 'k'))
			file.chunks[res->index] = SavedChunk(res->tag, this, res->index);
	}

	for (const auto &tag : _keyData) {
		for (const auto &parent : tag._value) {
			for (const auto &child : parent._value) {
				SavedKey key = { child, parent._key, tag._key };
				if (child < file.chunks.size())
					file.keys.push_back(key);
			}
		}
	}
}

void RIFXArchive::saveSettings(SavedFile &file, Movie *movie) {
	Cast *cast = movie->getCast();
	if (!cast || !cast->_hasChangedSettings)
		return;

	const uint32 config = file.findChild(kMovieChunkId, MKTAG('D', 'R', 'C', 'F'));
	if (config) {
		Common::Array<byte> data = file.getData(config);
		cast->updateSettings(data);
		file.setData(config, data);
	}

	if (movie->_isWindowTitleChanged)
		warning("STUB: RIFXArchive::saveSettings(): The title and the tooltip of the display template are not saved");
}

void RIFXArchive::saveCast(SavedFile &file, Cast *cast) {
	if (!cast->_loadedCast || !cast->isEdited())
		return;

	const uint32 listTag = MKTAG('C', 'A', 'S', '*');
	uint32 owner = cast->_libResourceId;
	uint32 listIndex = file.findChild(owner, listTag);
	if (cast->_isExternal) {
		// The only one of its file
		owner = kMovieChunkId;

		for (const auto &key : file.keys) {
			if (key.tag == listTag) {
				owner = key.parent;
				listIndex = key.child;
				break;
			}
		}
	}

	// The numbers of the chunks of all members, 0 for an empty place
	Common::Array<uint32> members;
	if (listIndex) {
		const Common::Array<byte> list = file.getData(listIndex);
		for (uint i = 0; i + 4 <= list.size(); i += 4)
			members.push_back(READ_BE_UINT32(&list[i]));
	}

	int first = cast->_castArrayStart;
	int last = first + (int)members.size() - 1;
	for (const auto &it : *cast->_loadedCast) {
		if (members.empty()) {
			first = last = it._key;
			members.push_back(0);
		}

		while (it._key < first) {
			members.insert_at(0, 0);
			first--;
		}

		while (it._key > last) {
			members.push_back(0);
			last++;
		}
	}

	for (uint i = 0; i < members.size(); i++) {
		const int id = first + i;
		CastMember *member = cast->_loadedCast->getValOrDefault(id, nullptr);
		if (member) {
			if (!members[i] || member->_index != (int32)members[i] || member->isEdited())
				saveMember(file, member, members[i]);
		} else if (members[i] && cast->_erasedMembers.contains(id)) {
			file.removeMedia(members[i]);
			file.chunks[members[i]] = SavedChunk();
			members[i] = 0;
		}
	}

	if (cast->hasUncompiledScripts())
		warning("STUB: RIFXArchive::saveCast(): Changed scripts are saved without compiled ones: Director compiles them when it plays the movie, a projector cannot");

	const uint32 fileInfo = file.findChild(kMovieChunkId, MKTAG('V', 'W', 'F', 'I'));
	if (cast->_version < kFileVer700 && !cast->_isExternal && fileInfo && cast->hasUncompiledScripts()) {
		Common::Array<byte> data = file.getData(fileInfo);
		if (data.size() >= 16)
			WRITE_BE_UINT32(&data[12], READ_BE_UINT32(&data[12]) | kMovieFlagScriptsChanged);
		file.setData(fileInfo, data);
	}

	if (!cast->_newFonts.empty()) {
		const uint32 fontMap = file.findChild(owner, MKTAG('F', 'm', 'a', 'p'));
		Common::Array<byte> data;
		if (fontMap)
			data = file.getData(fontMap);
		for (const auto &font : cast->_newFonts) {
			if (!addFont(data, font._key, g_director->getPlatform() == Common::kPlatformWindows ? 2 : 1, font._value, cast->_version < kFileVer700))
				warning("STUB: RIFXArchive::saveCast(): Cannot add the font '%s' to the file", font._value.c_str());
		}

		if (fontMap) {
			file.setData(fontMap, data);
		} else {
			SavedChunk chunk;
			chunk.tag = MKTAG('F', 'm', 'a', 'p');
			chunk.data = data;
			file.addChild(owner, chunk);
		}
	}

	Common::Array<byte> list(members.size() * 4);
	for (uint i = 0; i < members.size(); i++)
		WRITE_BE_UINT32(&list[i * 4], members[i]);

	if (listIndex) {
		file.setData(listIndex, list);
	} else {
		SavedChunk chunk;
		chunk.tag = listTag;
		chunk.data = list;
		file.addChild(owner, chunk);
	}

	// The end of the original can be behind its last member
	last = MAX<int>(last, cast->_castArrayEnd);
	if (first == cast->_castArrayStart && last == cast->_castArrayEnd)
		return;

	if (cast->_isExternal || cast->_castLibID == DEFAULT_CAST_LIB) {
		uint32 config = file.findChild(kMovieChunkId, MKTAG('D', 'R', 'C', 'F'));
		if (!config)
			config = file.findChild(kMovieChunkId, MKTAG('V', 'W', 'C', 'F'));

		if (config) {
			Common::Array<byte> data = file.getData(config);
			cast->updateConfig(data, first, last);
			file.setData(config, data);
		}
	}

	const uint32 castLibs = cast->_isExternal ? 0 : file.findChild(kMovieChunkId, MKTAG('M', 'C', 's', 'L'));
	if (castLibs) {
		Common::Array<byte> data = file.getData(castLibs);
		if (!setCastRange(data, cast->_castLibID, first, last))
			warning("RIFXArchive::saveCast(): Cannot change the size of cast library %d", cast->_castLibID);
		file.setData(castLibs, data);
	}
}

void RIFXArchive::saveMember(SavedFile &file, CastMember *member, uint32 &index) {
	const bool isNew = !index || member->_index != (int32)index;
	debugC(5, kDebugSaving, "RIFXArchive::saveMember(): %s member %d, chunk %d", castType2str(member->_type), member->getID(), index);

	Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
	member->writeCAStResource(&stream);
	const SavedChunk chunk(MKTAG('C', 'A', 'S', 't'), stream);
	if (index)
		file.chunks[index] = chunk;
	else
		index = file.addChunk(chunk);

	bool hasMedia = !member->isMediaChanged();
	if (isNew) {
		file.removeMedia(index);

		Archive *source = member->_mediaArchive ? member->_mediaArchive.get() : this;
		const bool isKept = hasMedia;
		hasMedia = false;

		for (const auto &child : member->_mediaArchive ? member->_mediaChildren : member->_children) {
			const bool isMedia = member->isMediaTag(child.tag);
			if ((isMedia || child.tag == MKTAG('T', 'h', 'u', 'm')) && !isKept)
				continue;
			if (!isMediaOfMember(child.tag) || !source->hasResource(child.tag, child.index))
				continue;

			hasMedia |= isMedia;
			file.addChild(index, SavedChunk(child.tag, source, child.index));
		}
	} else if (!hasMedia) {
		file.removeMedia(index, member);
	}

	if (!hasMedia) {
		Common::Array<SavedChunk> media;
		member->writeMedia(media);
		for (const auto &it : media)
			file.addChild(index, it);
	}
}

bool RIFXArchive::saveScore(SavedFile &file, Score *score) {
	if (!score->isRecorded())
		return true;

	Common::MemoryWriteStreamDynamic frames(DisposeAfterUse::YES);
	if (!score->writeFrames(frames)) {
		warning("RIFXArchive::saveScore(): Cannot save the recorded score");
		return false;
	}

	Common::MemoryWriteStreamDynamic labels(DisposeAfterUse::YES);
	score->writeLabels(labels);

	const SavedChunk chunks[] = {
		SavedChunk(MKTAG('V', 'W', 'S', 'C'), frames),
		SavedChunk(MKTAG('V', 'W', 'L', 'B'), labels)
	};

	for (const auto &chunk : chunks) {
		const uint32 index = file.findChild(kMovieChunkId, chunk.tag);
		if (index)
			file.chunks[index] = chunk;
		else if (score->_labels && !score->_labels->empty())
			file.addChild(kMovieChunkId, chunk);
	}

	return true;
}

bool RIFXArchive::writeChunks(SavedFile &file, Common::SeekableWriteStream *stream) {
	auto write32 = [&](uint32 value) {
		if (_isBigEndian)
			stream->writeUint32BE(value);
		else
			stream->writeUint32LE(value);
	};

	auto write16 = [&](uint16 value) {
		if (_isBigEndian)
			stream->writeUint16BE(value);
		else
			stream->writeUint16LE(value);
	};

	const uint32 count = file.chunks.size();
	if (count > 0xffff) {
		warning("RIFXArchive::writeChunks(): Too many chunks: %d", count);
		return false;
	}

	Common::sort(file.keys.begin(), file.keys.end(), compareKeys);

	const uint32 mapOffset = 12 + 8 + _imapLength;
	const uint32 mapSize = 24 + 20 * count;
	Common::Array<uint32> offsets(count), sizes(count);

	// The headers and the map follow at the end
	for (uint32 i = 0; i < mapOffset + 8 + mapSize; i++)
		stream->writeByte(0);

	for (uint32 i = 0; i < count; i++) {
		const SavedChunk &chunk = file.chunks[i];
		offsets[i] = stream->pos();
		switch (chunk.tag) {
		case MKTAG('R', 'I', 'F', 'X'):
		case MKTAG('f', 'r', 'e', 'e'):
			offsets[i] = 0;
			continue;

		case MKTAG('i', 'm', 'a', 'p'):
			offsets[i] = 12;
			sizes[i] = _imapLength;
			continue;

		case MKTAG('m', 'm', 'a', 'p'):
			offsets[i] = mapOffset;
			sizes[i] = mapSize;
			continue;

		case MKTAG('K', 'E', 'Y', '*'):
			sizes[i] = 12 + 12 * file.keys.size();
			write32(chunk.tag);
			write32(sizes[i]);
			write16(12);
			write16(12);
			write32(file.keys.size());
			write32(file.keys.size());

			for (const auto &key : file.keys) {
				write32(key.child);
				write32(key.parent);
				write32(key.tag);
			}
			break;

		default: {
				const Common::Array<byte> data = file.getData(i);
				sizes[i] = data.size();
				write32(chunk.tag);
				write32(sizes[i]);
				if (!data.empty())
					stream->write(data.data(), data.size());
			}
			break;
		}

		// Odd offsets are an error in the original
		if (stream->pos() & 1)
			stream->writeByte(0);
	}

	const uint32 size = stream->pos() - 8;
	stream->seek(0);
	write32(MKTAG('R', 'I', 'F', 'X'));
	write32(size);
	write32(_rifxType);

	write32(MKTAG('i', 'm', 'a', 'p'));
	write32(_imapLength);
	write32(_mapversion);
	write32(mapOffset);
	write32(_version);

	// The free places are a list
	Common::Array<int32> nextFree(count);
	int32 firstFree = -1;
	for (int i = count - 1; i >= 0; i--) {
		if (file.chunks[i].tag == MKTAG('f', 'r', 'e', 'e')) {
			nextFree[i] = firstFree;
			firstFree = i;
		}
	}

	stream->seek(mapOffset);
	write32(MKTAG('m', 'm', 'a', 'p'));
	write32(mapSize);
	write16(24);
	write16(20);

	write32(count);
	write32(count);
	write32(0xffffffff);	// No junk
	write32(0xffffffff);	// No older map
	write32(firstFree);

	for (uint32 i = 0; i < count; i++) {
		const uint32 tag = file.chunks[i].tag;
		write32(tag);
		write32(tag == MKTAG('R', 'I', 'F', 'X') ? size : sizes[i]);
		write32(offsets[i]);

		write16(tag == MKTAG('R', 'I', 'F', 'X') ? 1 : tag == MKTAG('f', 'r', 'e', 'e') ? 12 : 0);
		write16(0);
		write32(nextFree[i]);
	}

	return true;
}

SavedArchive::SavedArchive(const Common::String &target) {
	_target = target;
	Common::StringArray saveFileList = g_engine->getSaveFileManager()->listSavefiles(target + "-*");

	debugC(3, kDebugLoading, "DirectorEngine:: loadSaveFiles: Loading save files");
	for (auto &saveFileName : saveFileList) {
		if (saveFileName != target + "-" + kSavedPaths)
			_addFile(saveFileName);
	}
}

bool SavedArchive::hasFile(const Common::Path &path) const {
	return (_files.find(path.toString()) != _files.end());
}

int SavedArchive::listMembers(Common::ArchiveMemberList &list) const {
	int count = 0;

	for (FileMap::const_iterator i = _files.begin(); i != _files.end(); ++i) {
		list.push_back(Common::ArchiveMemberList::value_type(new Common::GenericArchiveMember(i->_key, *this)));
		++count;
	}

	return count;
}

const Common::ArchiveMemberPtr SavedArchive::getMember(const Common::Path &path) const {
	if (!hasFile(path))
		return Common::ArchiveMemberPtr();

	return Common::ArchiveMemberPtr(new Common::GenericArchiveMember(path, *this));
}

Common::SeekableReadStream *SavedArchive::createReadStreamForMember(const Common::Path &path) const {
	FileMap::const_iterator fDesc = _files.find(path.toString());
	if (fDesc == _files.end())
		return nullptr;

	// Buffer the save file data into memory.
	// We have to do this because openForLoading will return a stream backed by a
	// FSNode, and subsequently calling openForSaving on the same file will cause
	// that stream to become completely empty. RIFXArchive::writeToFile needs to
	// be able to read from that stream while saving!
	Common::SeekableReadStream *stream = g_engine->getSaveFileManager()->openForLoading(fDesc->_value);
	if (!stream)
		return nullptr;

	byte *data = (byte *)calloc(stream->size(), sizeof(byte));
	stream->read(data, stream->size());
	Common::MemoryReadStream *result = new Common::MemoryReadStream(data, stream->size(), DisposeAfterUse::YES);
	delete stream;
	return result;
}

bool SavedArchive::_addFile(const Common::String &fileName) {
	// Derive the original file name from the save file name
	// Save files are named target_name-save_filename
	// Normalise it with convertPath.
	Common::String origFileName = convertPath(fileName.substr(_target.size() + 1));
	if (!_files.contains(origFileName)) {
		debugC(3, kDebugLoading, "Found save file: %s -> %s", fileName.c_str(), fileName.c_str());

		_files[origFileName] = fileName;
		return true;
	}
	return false;
}

void SavedArchive::_removeFile(const Common::String &fileName) {
	_files.erase(convertPath(fileName.substr(_target.size() + 1)));
}

} // End of namespace Director
