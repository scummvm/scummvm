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

#ifndef NGI_DT_ARCHIVES_DATA_H
#define NGI_DT_ARCHIVES_DATA_H

// The data layer of the Archives and Sounds tools: no ImGui here, plain data for the windows and
// for the self tests

#include "common/array.h"
#include "common/path.h"
#include "common/str.h"

namespace Common {
class SeekableReadStream;
}

namespace NGI {

class NGIArchive;

namespace DT {

/** What a file of an archive is, by its name (the survey: docs/debugtools-archives.md) */
enum FileKind {
	kFileOther,
	kFilePicture,		// .DIB, .TGA, .TG: a picture of the scene
	kFileBitmap,		// .NNN: one phase of a movement (a Bitmap record)
	kFileMovement,		// .MOV
	kFileStatics,		// .STA
	kFileAnimation,		// .ANI: the animated object
	kFileQueue,			// .QU: a message queue
	kFileScene,			// .SC: the scene
	kFileFont,			// .NFT
	kFilePalette,		// .COL
	kFileSound,			// .WAV, .OGG
	kFileText,			// .TXT, .XML
	kFileHitGrid,		// .GGG and .B to .J: the object ids of the pixels of a picture (the second file of a texture)
	kFileKindCount
};

const char *fileKindName(FileKind kind);
FileKind classifyFile(const Common::String &name);

/** One entry of the table of an archive (NgiHeader) */
struct ArchiveFile {
	Common::String _name;
	int32 _pos = 0;
	int32 _extVal = 0;
	int32 _flags = 0;
	int32 _size = 0;
	FileKind _kind = kFileOther;
	/** the file does not lie inside the archive file */
	bool _outside = false;
};

struct ArchiveInfo {
	/** the file name: 00170301.nl */
	Common::String _name;
	Common::Path _path;
	uint32 _diskSize = 0;
	/** the scene the archive belongs to, from its name (-1 when the name has no number) */
	int _sceneId = -1;
	/** a library of sounds, by the name (.nls, 0017NNNN.nl) or by the content (only waves) */
	bool _soundLib = false;
	Common::String _group;
	bool _indexed = false;
	/** the file did not open or its table is not valid */
	bool _broken = false;
	Common::Array<ArchiveFile> _files;
	uint64 _totalSize = 0;
	uint _kindCount[kFileKindCount] = {};
	uint64 _kindSize[kFileKindCount] = {};
	/** entries that reach over the end of the archive file */
	uint _outside = 0;
};

/** The NL and NLS archives of the game folder: the list is scanned, the tables are read once by
 * indexAll */
class ArchiveIndex {
public:
	ArchiveIndex();
	~ArchiveIndex();

	/** Lists the archives of the game folder (the path of the target), by name */
	void scan();
	/** Reads the table of every archive that was not read yet */
	void indexAll();
	void indexOne(uint idx);

	uint size() const { return _archives.size(); }
	const ArchiveInfo &at(uint idx) const { return _archives[idx]; }
	int find(const Common::String &name) const;
	/** The archive of the name that holds the member, the one of sceneId first; -1 when there
	 * is none */
	int findMember(const Common::String &member, int sceneId = -1) const;
	int findFile(uint archive, const Common::String &member) const;

	/** The bytes of a member (the whole file), null when the archive or the member is missing */
	Common::SeekableReadStream *openMember(uint archive, const Common::String &member);
	/** The member of the archive of this name in a buffer; false when it does not exist or is
	 * larger than maxSize */
	bool readMember(uint archive, const Common::String &member, Common::Array<byte> &data, uint maxSize = 64 * 1024 * 1024);
	void closeAll();

	/** Counts the scans: a tool that built a list from the index builds it again when this changes */
	uint generation() const { return _generation; }

	uint totalFiles() const;
	uint64 totalBytes() const;

private:
	NGIArchive *open(uint idx);

	Common::Array<ArchiveInfo> _archives;
	uint _generation = 0;
	/** the archives that are open right now, the last used first (an archive keeps its file open) */
	struct OpenArchive {
		uint _index;
		NGIArchive *_archive;
	};
	Common::Array<OpenArchive> _open;
};

/** The index of the game that the Archives and Sounds tools share: scanned and read on the
 * first call */
ArchiveIndex &sharedArchiveIndex();
void rescanSharedArchiveIndex();
/** Closes and frees it (the cleanup of a tool); the next sharedArchiveIndex makes a new one */
void releaseSharedArchiveIndex();

/** The group and the scene of an archive from its name (a game of the classic line names them
 * 0301.nl, 00170301.nl) */
void describeArchiveName(const Common::String &name, Common::String &group, int &sceneId, bool &soundLib);

/** A name of the table as text for the window: windows-1251 as UTF-8, control characters as ?,
 * "(no name)" for an empty one */
Common::String displayName(const Common::String &name);

/** The id of the scene that runs, -1 when there is none */
int currentSceneId();

/** The first bytes look like text (windows-1251 or UTF-8 without control characters) */
bool looksLikeText(const byte *data, uint size);
/** The header of a RIFF wave: the fields of the fmt chunk and the size of the data chunk */
struct WavInfo {
	bool _valid = false;
	uint _tag = 0;
	uint _channels = 0;
	uint _rate = 0;
	uint _bits = 0;
	uint32 _dataSize = 0;
	uint32 _lengthMs = 0;
};
bool parseWavHeader(const byte *data, uint size, WavInfo &info);
/** PCM, MS ADPCM ... of the format tag of a wave */
Common::String wavCodecName(uint tag);
/** A line for the log and the window: "PCM 2 ch 22050 Hz 16 bit 1234 ms" */
Common::String describeWav(const WavInfo &info);

} // namespace DT
} // namespace NGI

#endif
