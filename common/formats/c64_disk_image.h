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

#ifndef COMMON_C64_DISK_IMAGE_H
#define COMMON_C64_DISK_IMAGE_H

#include "common/archive.h"
#include "common/array.h"
#include "common/str.h"

namespace Common {

class SeekableReadStream;

/**
 * @defgroup common_formats_c64_disk_image Commodore 64 disk images
 * @ingroup common_formats
 *
 * @brief Read-only access to the files of a Commodore 64 disk image.
 *
 * Currently, D64 images of the Commodore 1541 drive are supported.
 *
 * @{
 */

/** Options for makeC64DiskImage(). */
enum C64DiskFlags {
	/**
	 * Read sectors that the image marks as bad. Without this flag, a bad
	 * sector makes the directory or the file that uses it unreadable. Either
	 * way, each bad sector is reported once with warning().
	 */
	kC64IgnoreBadSectors = 1 << 0,

	/**
	 * Also expose entries that are not closed but still point to data:
	 * scratched files (type byte $00) and unclosed "splat" files.
	 */
	kC64IncludeScratched = 1 << 1
};

/** A directory entry of a Commodore 64 disk image. */
struct C64DiskEntry {
	String _name;     ///< The name used by the archive, see makeC64DiskImage().
	byte _type;       ///< The raw file type byte of the directory entry.
	byte _track;      ///< Track of the first sector of the file.
	byte _sector;     ///< Sector of the first sector of the file.
	uint16 _blocks;   ///< Size in blocks, as recorded in the directory.

	/** False for scratched and unclosed files. */
	bool isClosed() const { return (_type & 0x80) != 0; }
};

/** An archive over the files of a Commodore 64 disk image. */
class C64DiskImage : public Archive {
public:
	/** Parse the image. Returns false if the image or its directory is invalid. */
	bool load(SeekableReadStream &stream, uint32 flags);

	/** The exposed directory entries, in directory order. */
	const Array<C64DiskEntry> &getEntries() const { return _entries; }

	bool hasFile(const Path &path) const override;
	int listMembers(ArchiveMemberList &list) const override;
	const ArchiveMemberPtr getMember(const Path &path) const override;
	SeekableReadStream *createReadStreamForMember(const Path &path) const override;

private:
	static uint sectorsOnTrack(uint track);
	static String escapePetsciiName(const byte *name);

	bool readSector(byte track, byte sector, const byte *&data, uint &index) const;
	void reportBadSector(byte track, byte sector, uint index, byte code) const;
	const C64DiskEntry *findEntry(const Path &path) const;

	Array<byte> _image;
	Array<C64DiskEntry> _entries;
	mutable Array<byte> _reported;
	uint32 _flags = 0;
	uint _tracks = 0;
	uint _sectorCount = 0;
	bool _hasErrorTable = false;
};

/**
 * Open the filesystem of a Commodore 64 disk image as an archive.
 *
 * The stream is read eagerly and remains owned by the caller. D64 images with
 * 35, 40 or 42 tracks are accepted, with or without the trailing per-sector
 * error table; a sector whose error byte is not 1 is bad, see
 * kC64IgnoreBadSectors.
 *
 * Closed SEQ, PRG and USR files are exposed under their PETSCII names, without
 * any invented extension. Printable ASCII characters are kept, except for
 * '/', '\\', ':' and '%'. Every other byte is escaped as %HH. Names are
 * matched case-insensitively. REL files are not exposed; scratched and
 * unclosed files only with kC64IncludeScratched. If a name is shared, the
 * closed file is found before a scratched one, otherwise the first in
 * directory order. File sector chains are validated when a member is opened.
 *
 * @param stream  The disk image.
 * @param flags   A combination of C64DiskFlags.
 * @return The archive, or nullptr if the image or its directory is invalid.
 *         The caller owns the returned archive.
 */
C64DiskImage *makeC64DiskImage(SeekableReadStream &stream, uint32 flags = 0);

/** @} */

} // End of namespace Common

#endif
