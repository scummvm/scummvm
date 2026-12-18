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

#ifndef NGI_MDREAM_LOOSE_H
#define NGI_MDREAM_LOOSE_H

#include "common/archive.h"
#include "common/fs.h"
#include "common/hash-str.h"
#include "common/hashmap.h"
#include "common/ptr.h"

namespace NGI {

namespace Mdream {

/** The files of the game folder by their path below it (lower case, '/'), as the exe opens them */
class LooseIndex {
public:
	explicit LooseIndex(const Common::FSNode &root);

	/** The file of the path: the folder of the name first, then the top level; null when none */
	const Common::FSNode *find(const Common::Path &path) const;
	void list(Common::Array<Common::String> &paths) const;
	uint size() const { return _files.size(); }

	/** The key of a name of the exe (the folder, a backslash, the file) */
	static Common::String key(const Common::Path &path);

private:
	typedef Common::HashMap<Common::String, Common::FSNode> FileMap;

	FileMap _files;

	void scan(const Common::FSNode &dir, const Common::String &prefix);
};

/** The library of a scene of the loose 2004 build: its members are the files of the game folder. */
class LooseArchive : public Common::Archive {
public:
	explicit LooseArchive(const Common::SharedPtr<LooseIndex> &index);
	~LooseArchive() override;

	// Archive implementation
	bool hasFile(const Common::Path &path) const override;
	int listMembers(Common::ArchiveMemberList &list) const override;
	const Common::ArchiveMemberPtr getMember(const Common::Path &path) const override;
	Common::SeekableReadStream *createReadStreamForMember(const Common::Path &path) const override;

private:
	Common::SharedPtr<LooseIndex> _index;
};

/** Self test: every file of the folder read through a library, the lookup rule */
bool selfTestLoose();
/** Self test: the files of the folder read with the loaders of the port */
bool selfTestLoad();
/** Self test: FADE.NL and the shade tables of the engine */
bool selfTestFade();

} // End of namespace Mdream

} // End of namespace NGI

#endif
