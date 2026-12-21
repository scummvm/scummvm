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

#include "common/file.h"
#include "common/memstream.h"

#include "ngi/adv/anigames/inifile.h"

namespace NGI {

namespace AniGames {

bool IniFile::load(const Common::Path &path) {
	_loaded = _file.load(path);

	return _loaded;
}

void IniFile::setText(const Common::String &text) {
	Common::MemoryReadStream stream((const byte *)text.c_str(), text.size());

	_file.clear();
	_file.loadFromStream(stream);
	_loaded = true;
}

bool IniFile::findValue(const char *section, const char *key, Common::String &value) const {
	if (!_file.getKey(key, section, value))
		return false;

	// a value in matching quotes is returned without them
	if (value.size() >= 2 && (value[0] == '"' || value[0] == '\'') && value[value.size() - 1] == value[0])
		value = value.substr(1, value.size() - 2);

	return true;
}

Common::String IniFile::getString(const char *section, const char *key) const {
	Common::String value;

	if (!findValue(section, key, value))
		return Common::String();

	if (value.size() > 255)
		value = value.substr(0, 255);

	return _decode ? decodeCod(value) : value;
}

int IniFile::getInt(const char *section, const char *key) const {
	return atoi(getString(section, key).c_str());
}

float IniFile::getFloat(const char *section, const char *key) const {
	return (float)atof(getString(section, key).c_str());
}

void IniFile::getTriple(const char *section, const char *key, int *values) const {
	Common::Array<Common::String> tokens;

	splitTokens(getString(section, key), " ,", tokens);

	for (uint i = 0; i < 3; i++)
		values[i] = i < tokens.size() ? atoi(tokens[i].c_str()) : 0;
}

void IniFile::getPair(const char *section, const char *key, int *values) const {
	Common::Array<Common::String> tokens;

	splitTokens(getString(section, key), " ,", tokens);

	for (uint i = 0; i < 2; i++)
		values[i] = i < tokens.size() ? atoi(tokens[i].c_str()) : 0;
}

bool IniFile::hasKey(const char *section, const char *key) const {
	Common::String value;

	return findValue(section, key, value) && !value.empty();
}

void IniFile::getSection(const char *section, Common::Array<Common::String> &lines, uint size) const {
	const Common::INIFile::SectionKeyList keys = _file.getKeys(section);
	uint used = 0;

	lines.clear();

	const uint limit = size - 2;

	for (Common::INIFile::SectionKeyList::const_iterator it = keys.begin(); it != keys.end() && used < limit; ++it) {
		const Common::String line = ProfileFile::line(*it);

		if (used + line.size() + 1 <= limit) {
			lines.push_back(line);
			used += line.size() + 1;
		} else {
			lines.push_back(line.substr(0, limit - used));
			break;
		}
	}
}

void IniFile::getSectionNames(Common::Array<Common::String> &names) const {
	const Common::INIFile::SectionList sections = _file.getSections();

	names.clear();

	for (Common::INIFile::SectionList::const_iterator it = sections.begin(); it != sections.end(); ++it)
		names.push_back(it->name);
}

// IniFile_decode (45A890): an odd last letter is paired with the terminator
Common::String IniFile::decodeCod(const Common::String &value) {
	Common::String result;

	for (uint i = 0; i < value.size(); i += 2) {
		const byte first = value[i];
		const byte second = i + 1 < value.size() ? value[i + 1] : 0;

		result += (char)(byte)((second - 97) | (16 * first - 16));
	}

	return result;
}

void IniFile::splitTokens(const Common::String &text, const char *separators, Common::Array<Common::String> &tokens) {
	Common::String token;

	tokens.clear();

	for (uint i = 0; i <= text.size(); i++) {
		const bool end = i == text.size() || strchr(separators, text[i]);

		if (!end) {
			token += text[i];
		} else if (!token.empty()) {
			tokens.push_back(token);
			token.clear();
		}
	}
}

void FolderList::add(const Common::String &line) {
	Common::String folder = line.size() >= 2 ? line.substr(2) : line;

	// the original tests that the folder exists, the data folder of the game is always there
	if (folder.empty() || folder.lastChar() != '\\')
		folder += '\\';

	for (uint i = 0; i < folder.size(); i++) {
		if (folder[i] == '\\')
			folder.setChar('/', i);
	}

	_folders.push_back(folder);
}

bool FolderList::find(const Common::String &name, Common::Path &path) const {
	for (uint i = 0; i < _folders.size(); i++) {
		const Common::Path candidate(_folders[i] + name);

		if (Common::File::exists(candidate)) {
			path = candidate;

			return true;
		}
	}

	return false;
}

const Common::Array<Common::String> &TextPaks::get(const Common::String &key) {
	Common::HashMap<Common::String, Common::Array<Common::String> >::iterator cached = _cache.find(key);

	if (cached != _cache.end())
		return cached->_value;

	Common::Array<Common::String> section;

	// txt1.pak to txt4.pak in turn, the first one with the section wins
	for (uint i = 0; i < kPaks && section.empty(); i++) {
		if (!_opened[i]) {
			Common::Path path;

			_opened[i] = true;

			if (_folders && _folders->find(Common::String::format("txt%d.pak", i + 1), path))
				_paks[i].load(path);
		}

		_paks[i].getSection(key.c_str(), section);
	}

	Common::Array<Common::String> &lines = _cache[key];

	for (uint i = 0; i < section.size(); i++) {
		const Common::String &line = section[i];

		if (line.empty())
			continue;

		// the first and the last character are the quotes
		Common::String text = line.size() > 2 ? line.substr(1, line.size() - 2) : Common::String();

		for (int at = text.find("<br>"); at >= 0; at = text.find("<br>"))
			text.replace(at, 4, "\n");

		lines.push_back(text);
	}

	return lines;
}

} // End of namespace AniGames

} // End of namespace NGI
