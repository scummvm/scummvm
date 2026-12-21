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

#include "common/algorithm.h"
#include "common/config-manager.h"
#include "common/file.h"
#include "common/fs.h"
#include "common/memstream.h"
#include "common/ptr.h"

#include "ngi/ngi.h"
#include "ngi/ngiarchive.h"
#include "ngi/scene.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/debugger/dt-archives-data.h"
#include "ngi/debugger/dt-internal.h"

namespace NGI {
namespace DT {

const char *fileKindName(FileKind kind) {
	static const char *const names[kFileKindCount] = {
		"other", "picture", "bitmap", "movement", "statics", "animation", "queue", "scene", "font", "palette", "sound", "text", "hit grid"
	};

	return names[kind];
}

static bool isDigits(const Common::String &text) {
	if (text.empty())
		return false;

	for (uint i = 0; i < text.size(); i++) {
		if (text[i] < '0' || text[i] > '9')
			return false;
	}

	return true;
}

FileKind classifyFile(const Common::String &name) {
	const int dot = name.findLastOf('.');
	if (dot == (int)Common::String::npos)
		return kFileOther;

	Common::String ext = name.substr(dot + 1);
	ext.toLowercase();

	if (isDigits(ext))
		return kFileBitmap;

	if (ext == "dib" || ext == "tga" || ext == "tg")
		return kFilePicture;
	if (ext == "mov")
		return kFileMovement;
	if (ext == "sta")
		return kFileStatics;
	if (ext == "ani")
		return kFileAnimation;
	if (ext == "qu")
		return kFileQueue;
	if (ext == "sc")
		return kFileScene;
	if (ext == "nft")
		return kFileFont;
	if (ext == "col")
		return kFilePalette;
	if (ext == "wav" || ext == "ogg")
		return kFileSound;
	if (ext == "txt" || ext == "xml" || ext == "ini")
		return kFileText;

	// the frames and shade tables of the games of the Ngi32 line
	if (g_ngi && (g_ngi->_game->hasScriptMembers() || g_ngi->_game->hasNgbMembers())) {
		if (ext == "ngb")
			return kFilePicture;
		if (ext == "fad")
			return kFilePalette;
	}

	// the libraries of the 2002 build: fonts in fnt.pak, palettes in gfx.pak
	if (g_ngi && g_ngi->usesEngine2002()) {
		if (ext == "eft")
			return kFileFont;
		if (ext == "pal")
			return kFilePalette;
	}

	// the hit tables of the pictures (the second file of a texture): .GGG and a letter b to j
	if (g_ngi && g_ngi->_game->hasNgbMembers() && (ext == "ggg" || (ext.size() == 1 && ext[0] >= 'b' && ext[0] <= 'j')))
		return kFileHitGrid;

	// the members of a script driven game (New Robinson)
	if (g_ngi && g_ngi->_game->hasScriptMembers()) {
		if (ext == "scn")
			return kFileScene;
		if (ext == "fs")
			return kFileAnimation;
		if (ext == "ob" || ext == "chr" || ext == "lst" || ext == "bar" || ext == "inf")
			return kFileText;
	}

	return kFileOther;
}

void describeArchiveName(const Common::String &name, Common::String &group, int &sceneId, bool &soundLib) {
	const int dot = name.findLastOf('.');
	const Common::String stem = dot == (int)Common::String::npos ? name : name.substr(0, dot);
	Common::String ext = dot == (int)Common::String::npos ? Common::String() : name.substr(dot + 1);
	ext.toLowercase();

	soundLib = false;
	sceneId = isDigits(stem) ? atoi(stem.c_str()) : -1;

	if (ext == "mv") {
		group = "Movies (NAME.mv)";
		sceneId = -1;
	} else if (ext == "nls") {
		group = "Sound libraries (NNNNNNNN.nls)";
		soundLib = true;
	} else if (isDigits(stem) && stem.size() == 8 && stem.hasPrefix("0017")) {
		// the classic line: 00170301.nl is the waves of the scene 0301
		group = "Sound libraries (0017NNNN.nl)";
		soundLib = true;
		sceneId = atoi(stem.c_str() + 4);
	} else if (isDigits(stem) && stem.size() == 4) {
		group = "Scene archives (NNNN.nl)";
	} else if (isDigits(stem) && stem.size() == 8) {
		group = "Scene archives (NNNNNNNN.nl)";
	} else {
		group = "Other archives";
	}
}

Common::String displayName(const Common::String &name) {
	if (name.empty())
		return "(no name)";

	Common::String clean = name;

	for (uint i = 0; i < clean.size(); i++) {
		if ((byte)clean[i] < 32 || clean[i] == 127)
			clean.setChar('?', i);
	}

	return toUtf8(clean);
}

int currentSceneId() {
	if (!g_ngi)
		return -1;

	// lostpilots and vladimir: the pack %08i.nl belongs to the repository of the scene, not to
	// the running scene
	if (g_ngi->_game->hasRepositoryScenes()) {
		Lostpilots::CProject *project = Lostpilots::getProject();
		const int id = project && project->_currentRepo ? project->_currentRepo->getId() : 0;

		return id ? id : -1;
	}

	const Scene *scene = g_ngi->_game->runningScene();

	return scene ? scene->_sceneId : -1;
}

bool looksLikeText(const byte *data, uint size) {
	if (!size)
		return false;

	const uint n = MIN<uint>(size, 2048);
	uint high = 0;

	for (uint i = 0; i < n; i++) {
		const byte c = data[i];

		if (c >= 128)
			high++;
		else if (c < 32 && c != '\t' && c != '\n' && c != '\r')
			return false;
		else if (c == 127)
			return false;
	}

	return high * 2 <= n;
}

bool parseWavHeader(const byte *data, uint size, WavInfo &info) {
	info = WavInfo();

	if (size < 12 || memcmp(data, "RIFF", 4) || memcmp(data + 8, "WAVE", 4))
		return false;

	bool haveFmt = false;
	uint pos = 12;

	while (pos + 8 <= size) {
		const uint32 length = READ_LE_UINT32(data + pos + 4);

		if (!memcmp(data + pos, "fmt ", 4) && length >= 16 && pos + 8 + 16 <= size) {
			info._tag = READ_LE_UINT16(data + pos + 8);
			info._channels = READ_LE_UINT16(data + pos + 10);
			info._rate = READ_LE_UINT32(data + pos + 12);
			info._bits = READ_LE_UINT16(data + pos + 22);
			haveFmt = true;
		} else if (!memcmp(data + pos, "data", 4)) {
			// a data chunk of a damaged header may claim more than the file has
			info._dataSize = MIN<uint32>(length, size - pos - 8);
			break;
		}

		pos += 8 + length + (length & 1);
	}

	if (!haveFmt)
		return false;

	const uint bytesPerSecond = info._rate * info._channels * (info._bits / 8);
	if (info._tag == 1 && bytesPerSecond)
		info._lengthMs = (uint32)((uint64)info._dataSize * 1000 / bytesPerSecond);

	info._valid = true;

	return true;
}

Common::String wavCodecName(uint tag) {
	switch (tag) {
	case 1:
		return "PCM";
	case 2:
		return "MS ADPCM";
	case 3:
		return "float";
	case 0x11:
		return "IMA ADPCM";
	case 0x55:
		return "MP3";
	default:
		return Common::String::format("tag 0x%x", tag);
	}
}

Common::String describeWav(const WavInfo &info) {
	if (!info._valid)
		return "no RIFF wave";

	return Common::String::format("%s %u ch %u Hz %u bit, %u bytes of data%s", wavCodecName(info._tag).c_str(), info._channels, info._rate, info._bits,
		info._dataSize, info._lengthMs ? Common::String::format(", %u ms", info._lengthMs).c_str() : "");
}

// the NGIArchive constructor and destructor set and clear g_ngi->_currArchive, the engine needs its
// own
namespace {
struct KeepCurrentArchive {
	Common::Archive *_saved;

	KeepCurrentArchive() : _saved(g_ngi ? g_ngi->_currArchive : nullptr) {}
	~KeepCurrentArchive() {
		if (g_ngi)
			g_ngi->_currArchive = _saved;
	}
};
}

ArchiveIndex::ArchiveIndex() {
}

ArchiveIndex::~ArchiveIndex() {
	closeAll();
}

void ArchiveIndex::closeAll() {
	KeepCurrentArchive keep;

	for (uint i = 0; i < _open.size(); i++)
		delete _open[i]._archive;

	_open.clear();
}

// the files of the folder and of those below it (up to the depth) that the game takes as NL files
static void scanFolder(const Common::FSNode &dir, const Common::Path &prefix, int depth, Common::Array<ArchiveInfo> &archives) {
	Common::FSList list;

	if (!dir.isDirectory() || !dir.getChildren(list, Common::FSNode::kListAll))
		return;

	for (uint i = 0; i < list.size(); i++) {
		Common::String name = list[i].getName();

		if (list[i].isDirectory()) {
			if (depth > 0)
				scanFolder(list[i], prefix.appendComponent(name), depth - 1, archives);

			continue;
		}

		Common::String lower = name;
		lower.toLowercase();

		if (!g_ngi->_game->isArchiveName(lower))
			continue;

		ArchiveInfo info;
		info._path = prefix.appendComponent(name);
		info._name = info._path.toString('/');

		Common::ScopedPtr<Common::SeekableReadStream> file(list[i].createReadStream());
		info._diskSize = file ? file->size() : 0;

		// a file with another name than .nl is taken when it has the signature of the NL files
		if (!lower.hasSuffix(".nl") && !lower.hasSuffix(".nls")) {
			byte signature[4] = {};

			if (!file || file->read(signature, 4) != 4 || memcmp(signature, "NL\0\1", 4))
				continue;
		}

		Common::String lowerPath = info._name;

		lowerPath.toLowercase();

		if (prefix.empty())
			describeArchiveName(name, info._group, info._sceneId, info._soundLib);
		else if (!g_ngi->_game->describeArchive(lowerPath, info._group, info._sceneId))
			info._group = Common::String("Archives in ") + prefix.toString('/');

		archives.push_back(info);
	}
}

void ArchiveIndex::scan() {
	closeAll();
	_archives.clear();
	_generation++;

	scanFolder(Common::FSNode(ConfMan.getPath("path")), Common::Path(), g_ngi->_game->archiveFolderDepth(), _archives);

	struct ByName {
		bool operator()(const ArchiveInfo &a, const ArchiveInfo &b) const {
			return a._name.compareToIgnoreCase(b._name) < 0;
		}
	};
	Common::sort(_archives.begin(), _archives.end(), ByName());
}

void ArchiveIndex::indexAll() {
	for (uint i = 0; i < _archives.size(); i++)
		indexOne(i);
}

void ArchiveIndex::indexOne(uint idx) {
	if (idx >= _archives.size() || _archives[idx]._indexed)
		return;

	ArchiveInfo &info = _archives[idx];
	info._indexed = true;

	// a private copy: the table is read here and the archive closed again
	KeepCurrentArchive keep;
	Common::ScopedPtr<NGIArchive> archive(makeNGIArchive(info._path));

	const NgiHeadersMap &headers = archive->getHeaders();

	for (NgiHeadersMap::const_iterator it = headers.begin(); it != headers.end(); ++it) {
		const NgiHeader &header = *it->_value;
		ArchiveFile file;

		file._name = header.filename;
		file._pos = header.pos;
		file._extVal = header.extVal;
		file._flags = header.flags;
		file._size = header.size;
		file._kind = classifyFile(file._name);
		file._outside = header.pos < 0 || header.size < 0 || (uint64)header.pos + (uint64)header.size > info._diskSize;

		info._files.push_back(file);
	}

	struct ByPos {
		bool operator()(const ArchiveFile &a, const ArchiveFile &b) const {
			return a._pos != b._pos ? a._pos < b._pos : a._name < b._name;
		}
	};
	Common::sort(info._files.begin(), info._files.end(), ByPos());

	uint sounds = 0;

	for (uint i = 0; i < info._files.size(); i++) {
		const ArchiveFile &file = info._files[i];

		info._kindCount[file._kind]++;
		if (file._size > 0) {
			info._kindSize[file._kind] += file._size;
			info._totalSize += file._size;
		}

		if (file._outside)
			info._outside++;
		if (file._kind == kFileSound)
			sounds++;
	}

	info._broken = info._files.empty();
	if (!info._files.empty() && sounds == info._files.size())
		info._soundLib = true;
}

int ArchiveIndex::find(const Common::String &name) const {
	for (uint i = 0; i < _archives.size(); i++) {
		if (!_archives[i]._name.compareToIgnoreCase(name))
			return i;
	}

	return -1;
}

int ArchiveIndex::findFile(uint archive, const Common::String &member) const {
	if (archive >= _archives.size())
		return -1;

	const Common::Array<ArchiveFile> &files = _archives[archive]._files;

	for (uint i = 0; i < files.size(); i++) {
		if (!files[i]._name.compareToIgnoreCase(member))
			return i;
	}

	return -1;
}

int ArchiveIndex::findMember(const Common::String &member, int sceneId) const {
	int found = -1;

	for (uint i = 0; i < _archives.size(); i++) {
		if (findFile(i, member) < 0)
			continue;

		if (sceneId < 0 || _archives[i]._sceneId == sceneId)
			return i;

		if (found < 0)
			found = i;
	}

	return found;
}

NGIArchive *ArchiveIndex::open(uint idx) {
	for (uint i = 0; i < _open.size(); i++) {
		if (_open[i]._index != idx)
			continue;

		const OpenArchive entry = _open[i];
		_open.remove_at(i);
		_open.insert_at(0, entry);

		return entry._archive;
	}

	KeepCurrentArchive keep;

	// an archive keeps its file open: a few at a time
	while (_open.size() >= 4) {
		delete _open.back()._archive;
		_open.pop_back();
	}

	OpenArchive entry;
	entry._index = idx;
	entry._archive = makeNGIArchive(_archives[idx]._path);
	_open.insert_at(0, entry);

	return entry._archive;
}

Common::SeekableReadStream *ArchiveIndex::openMember(uint archive, const Common::String &member) {
	indexOne(archive);

	const int file = findFile(archive, member);
	if (file < 0)
		return nullptr;

	const ArchiveFile &entry = _archives[archive]._files[file];

	// NGIArchive asserts on a table that reaches over the end of the file
	if (entry._outside)
		return nullptr;
	if (!entry._size)
		return new Common::MemoryReadStream(nullptr, 0);

	KeepCurrentArchive keep;

	return open(archive)->createReadStreamForMember(Common::Path(entry._name));
}

bool ArchiveIndex::readMember(uint archive, const Common::String &member, Common::Array<byte> &data, uint maxSize) {
	data.clear();

	indexOne(archive);

	const int file = findFile(archive, member);
	if (file < 0 || (uint)_archives[archive]._files[file]._size > maxSize)
		return false;

	Common::ScopedPtr<Common::SeekableReadStream> stream(openMember(archive, member));
	if (!stream)
		return false;

	data.resize(stream->size());
	if (!data.empty())
		stream->read(data.data(), data.size());

	return true;
}

static ArchiveIndex *g_shared = nullptr;

ArchiveIndex &sharedArchiveIndex() {
	if (!g_shared) {
		g_shared = new ArchiveIndex();
		g_shared->scan();
		g_shared->indexAll();
	}

	return *g_shared;
}

void rescanSharedArchiveIndex() {
	ArchiveIndex &index = sharedArchiveIndex();

	index.scan();
	index.indexAll();
}

void releaseSharedArchiveIndex() {
	delete g_shared;
	g_shared = nullptr;
}

uint ArchiveIndex::totalFiles() const {
	uint count = 0;

	for (uint i = 0; i < _archives.size(); i++)
		count += _archives[i]._files.size();

	return count;
}

uint64 ArchiveIndex::totalBytes() const {
	uint64 size = 0;

	for (uint i = 0; i < _archives.size(); i++)
		size += _archives[i]._totalSize;

	return size;
}

} // namespace DT
} // namespace NGI
