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

#include "common/array.h"
#include "common/debug.h"
#include "common/memstream.h"

#include "ngi/ngi.h"
#include "ngi/adv/mdream/loose.h"

namespace NGI {

namespace Mdream {

LooseIndex::LooseIndex(const Common::FSNode &root) {
	scan(root, Common::String());

	debug(4, "LooseIndex: %u files", _files.size());
}

void LooseIndex::scan(const Common::FSNode &dir, const Common::String &prefix) {
	Common::FSList children;

	if (!dir.getChildren(children, Common::FSNode::kListAll))
		return;

	for (uint i = 0; i < children.size(); i++) {
		Common::String name = children[i].getName();

		name.toLowercase();

		if (children[i].isDirectory())
			scan(children[i], prefix + name + "/");
		else
			_files[prefix + name] = children[i];
	}
}

Common::String LooseIndex::key(const Common::Path &path) {
	Common::String name = path.toString();

	for (uint i = 0; i < name.size(); i++) {
		if (name[i] == '\\')
			name.setChar('/', i);
	}

	name.toLowercase();

	return name;
}

// the folder of the name first (CFile::Open of the exe), then the top level
const Common::FSNode *LooseIndex::find(const Common::Path &path) const {
	Common::String name = key(path);
	FileMap::const_iterator it = _files.find(name);

	if (it != _files.end())
		return &it->_value;

	const char *slash = strrchr(name.c_str(), '/');

	if (!slash)
		return nullptr;

	it = _files.find(Common::String(slash + 1));

	return it != _files.end() ? &it->_value : nullptr;
}

void LooseIndex::list(Common::Array<Common::String> &paths) const {
	for (FileMap::const_iterator it = _files.begin(); it != _files.end(); ++it)
		paths.push_back(it->_key);
}

LooseArchive::LooseArchive(const Common::SharedPtr<LooseIndex> &index) : _index(index) {
	g_ngi->_currArchive = this;
}

LooseArchive::~LooseArchive() {
	g_ngi->_currArchive = nullptr;
}

bool LooseArchive::hasFile(const Common::Path &path) const {
	return _index->find(path) != nullptr;
}

int LooseArchive::listMembers(Common::ArchiveMemberList &list) const {
	Common::Array<Common::String> paths;

	_index->list(paths);

	for (uint i = 0; i < paths.size(); i++)
		list.push_back(Common::ArchiveMemberList::value_type(new Common::GenericArchiveMember(Common::Path(paths[i]), *this)));

	return paths.size();
}

const Common::ArchiveMemberPtr LooseArchive::getMember(const Common::Path &path) const {
	if (!hasFile(path))
		return Common::ArchiveMemberPtr();

	return Common::ArchiveMemberPtr(new Common::GenericArchiveMember(path, *this));
}

// the file is read whole, as the members of the NL archives are
Common::SeekableReadStream *LooseArchive::createReadStreamForMember(const Common::Path &path) const {
	const Common::FSNode *node = _index->find(path);

	if (!node)
		return nullptr;

	Common::ScopedPtr<Common::SeekableReadStream> file(node->createReadStream());

	if (!file)
		return nullptr;

	const int32 size = file->size();
	byte *data = (byte *)malloc(size > 0 ? size : 1);

	assert(data);

	const int32 len = file->read(data, size);

	return new Common::MemoryReadStream(data, len, DisposeAfterUse::YES);
}

} // End of namespace Mdream

} // End of namespace NGI
