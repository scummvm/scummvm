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

#ifndef NGI_SAVEFILES_H
#define NGI_SAVEFILES_H

#include "common/array.h"
#include "common/hash-str.h"
#include "common/hashmap.h"
#include "common/str.h"

namespace NGI {

// The files of the Saves folder in memory (D120): PP_App::FileOpen, FileOpenWritable, FileExist.
// The paths have no platform folder ("Saves/settings.sav", "Player/game.sav", "temp/game.sav").
class SaveFiles {
public:
	/** PP_App::FileExist (EB1F4) */
	bool exist(const Common::String &path) const;
	/** PP_App::FileOpen + read: false when the file is not there */
	bool read(const Common::String &path, Common::String &text) const;
	/** PP_App::FileOpenWritable + write: the file is replaced */
	void write(const Common::String &path, const Common::String &text);
	/** PP_DeleteDirectory: the files below the path */
	void deleteDirectory(const Common::String &path);
	/** The paths of the files below the directory, sorted */
	Common::Array<Common::String> list(const Common::String &directory) const;
	/** The paths of all files, sorted (the test mode compares the files of a save) */
	Common::Array<Common::String> listAll() const;
	/** The number of files */
	uint size() const { return _files.size(); }
	void clear() { _files.clear(); }

private:
	Common::HashMap<Common::String, Common::String> _files;
};

} // End of namespace NGI

#endif // NGI_SAVEFILES_H
