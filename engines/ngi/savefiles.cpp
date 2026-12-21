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
#include "common/array.h"

#include "ngi/savefiles.h"

namespace NGI {

// PP_App::FileExist (EB1F4)
bool SaveFiles::exist(const Common::String &path) const {
	return _files.contains(path);
}

bool SaveFiles::read(const Common::String &path, Common::String &text) const {
	Common::HashMap<Common::String, Common::String>::const_iterator file = _files.find(path);
	if (file == _files.end())
		return false;

	text = file->_value;
	return true;
}

void SaveFiles::write(const Common::String &path, const Common::String &text) {
	_files.setVal(path, text);
}

void SaveFiles::deleteDirectory(const Common::String &path) {
	Common::Array<Common::String> removed;
	const Common::String prefix = path + "/";

	for (Common::HashMap<Common::String, Common::String>::const_iterator file = _files.begin(); file != _files.end(); ++file) {
		if (file->_key.hasPrefix(prefix))
			removed.push_back(file->_key);
	}
	for (uint i = 0; i < removed.size(); i++)
		_files.erase(removed[i]);
}

Common::Array<Common::String> SaveFiles::list(const Common::String &directory) const {
	Common::Array<Common::String> paths;
	const Common::String prefix = directory + "/";

	for (Common::HashMap<Common::String, Common::String>::const_iterator file = _files.begin(); file != _files.end(); ++file) {
		if (file->_key.hasPrefix(prefix))
			paths.push_back(file->_key);
	}
	Common::sort(paths.begin(), paths.end());
	return paths;
}

Common::Array<Common::String> SaveFiles::listAll() const {
	Common::Array<Common::String> paths;

	for (Common::HashMap<Common::String, Common::String>::const_iterator file = _files.begin(); file != _files.end(); ++file)
		paths.push_back(file->_key);
	Common::sort(paths.begin(), paths.end());
	return paths;
}

} // End of namespace NGI
