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

#ifndef NGI_ANIGAMES_INIFILE_H
#define NGI_ANIGAMES_INIFILE_H

#include "common/array.h"
#include "common/hash-str.h"
#include "common/hashmap.h"
#include "common/path.h"
#include "common/str.h"

#include "ngi/adv/anigames/profile.h"

namespace NGI {

namespace AniGames {

// The GetPrivateProfile* calls of Leo.exe on a file kept in memory (the wrapper of 459FE0)
class IniFile {
public:
	// the file is read from the game folder; false when it is not there
	bool load(const Common::Path &path);
	// the file is the text of a stream
	void setText(const Common::String &text);
	// the values are .cod letters (45A150)
	void setDecode(bool decode) { _decode = decode; }
	bool isLoaded() const { return _loaded; }

	// IniFile_getString (45A3C0): a 256 byte buffer, the default is empty
	Common::String getString(const char *section, const char *key) const;
	// IniFile_getInt (45A190)
	int getInt(const char *section, const char *key) const;
	// IniFile_getFloat (45A230)
	float getFloat(const char *section, const char *key) const;
	// IniFile_getTriple (45A640): three numbers separated by commas or spaces, 0 for the missing ones
	void getTriple(const char *section, const char *key, int *values) const;
	// IniFile_getPair (45A510)
	void getPair(const char *section, const char *key, int *values) const;
	// IniFile_hasKey (45A320): the value is not empty (a 128 byte buffer, not decoded)
	bool hasKey(const char *section, const char *key) const;
	// GetPrivateProfileSectionA (45A370): the lines of a section, cut by the buffer size
	void getSection(const char *section, Common::Array<Common::String> &lines, uint size = 0x1000) const;
	// the [enum] list and GetPrivateProfileSectionNames
	void getSectionNames(Common::Array<Common::String> &names) const;

	// IniFile_decode (45A890): every two letters a..p are one byte
	static Common::String decodeCod(const Common::String &value);
	// String_split (45ADF0): strtok with a set of separators, no empty parts
	static void splitTokens(const Common::String &text, const char *separators, Common::Array<Common::String> &tokens);

private:
	bool findValue(const char *section, const char *key, Common::String &value) const;

	ProfileFile _file;
	bool _decode = false;
	bool _loaded = false;
};

// The folders of the data files, Leo.ini [folders] (459390, 459570)
class FolderList {
public:
	// a line of [folders] is ".\data\": the first two characters are the current folder
	void add(const Common::String &line);
	// FolderList_find: the first folder that has the file
	bool find(const Common::String &name, Common::Path &path) const;
	bool empty() const { return _folders.empty(); }

private:
	Common::Array<Common::String> _folders;
};

// The text of txt1.pak to txt4.pak (Resources_loadText 4048E0): INI sections of quoted lines
class TextPaks {
public:
	explicit TextPaks(const FolderList *folders) : _folders(folders) {}

	// the lines of the section of the first pak that has it, without quotes, <br> is a line feed
	const Common::Array<Common::String> &get(const Common::String &key);
	// Resources_eraseText (404E00)
	void erase(const Common::String &key) { _cache.erase(key); }

private:
	enum {
		kPaks = 4
	};

	const FolderList *_folders;
	IniFile _paks[kPaks];
	bool _opened[kPaks] = { false, false, false, false };
	Common::HashMap<Common::String, Common::Array<Common::String> > _cache;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
