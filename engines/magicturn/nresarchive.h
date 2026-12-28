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

#ifndef MAGICTURN_NRESARCHIVE_H
#define MAGICTURN_NRESARCHIVE_H

#include "common/archive.h"
#include "common/array.h"
#include "common/ptr.h"
#include "common/str.h"

namespace MagicTurn {

/**
 * An NRes archive, the container format of the Nikita 3D engine.
 *
 * The entries of the libraries (*.lib) are files with a unique name. A model (*.msh) has an entry
 * for each kind of data, identified by its type.
 */
class NResArchive : public Common::Archive {
public:
	struct Entry {
		uint32 type;
		uint32 attribute1; // Element count in the models, flags in the libraries
		uint32 attribute2;
		uint32 attribute3; // Element size in the models
		uint32 size;
		uint32 offset;
		Common::String name;
	};

	explicit NResArchive(const Common::Path &filename);

	// Common::Archive API
	bool hasFile(const Common::Path &path) const override;
	int listMembers(Common::ArchiveMemberList &list) const override;
	const Common::ArchiveMemberPtr getMember(const Common::Path &path) const override;
	Common::SeekableReadStream *createReadStreamForMember(const Common::Path &path) const override;

	const Common::Array<Entry> &getEntries() const { return _entries; }

	/** Find the first entry of a type, or return nullptr */
	const Entry *findEntry(uint32 type) const;

	Common::SeekableReadStream *createReadStreamForEntry(const Entry &entry) const;

	/** Create a stream for the first entry of a type, which must exist */
	Common::SeekableReadStream *createReadStreamForType(uint32 type) const;

private:
	const Entry *findEntry(const Common::Path &path) const;

	Common::Path _filename;
	Common::ScopedPtr<Common::SeekableReadStream> _stream;
	Common::Array<Entry> _entries;
};

} // End of namespace MagicTurn

#endif // MAGICTURN_NRESARCHIVE_H
