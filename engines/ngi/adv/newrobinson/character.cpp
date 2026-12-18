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

#include "common/textconsole.h"

#include "ngi/adv/newrobinson/newrobinson.h"

namespace NGI {

namespace Newrobinson {

enum {
	kDoMax = 100,
	kDoNameSize = 15
};

// lst_parse (419E10): the names of a list; the picture number comes from its first line
static int parseList(TextBuffer &text, Common::Array<Common::String> &names, int *table) {
	Common::String keyword;
	Common::String args;
	Common::Array<int> stars;

	readStatement(text, keyword, kKeywordMax, args, 500);

	for (uint i = 0; i < keyword.size(); i++) {
		if (keyword[i] == '*')
			stars.push_back(i);
	}

	int count = 0;

	for (; count < kDoMax && readStatement(text, keyword, kKeywordMax, args, 500); count++) {
		Common::String number;

		names.push_back(keyword.substr(0, kDoNameSize - 1));

		for (uint j = 0; j < stars.size(); j++) {
			if (stars[j] < static_cast<int>(keyword.size()))
				number += keyword[stars[j]];
		}

		const int index = atoi(number.c_str());

		if (index > kDoMax)
			return 0;

		// auto-accepted crash guard: index 100 is behind the table (the original reads the count)
		if (index >= 0 && index < kDoMax)
			table[index] = count;
	}

	return count;
}

// Char_load (40CA00)
bool Character::load(Game &game, const Common::String &name) {
	if (_loaded || _started)
		return false;

	_lib.reset(new NlLibrary(game._charDir.join(name + ".dan")));

	Common::Array<byte> file;

	if (!_lib->isOpen() || !_lib->loadByName(name + ".chr", file)) {
		warning("Character::load: cannot find char \"%s.chr\"", name.c_str());

		return false;
	}

	TextBuffer text;
	Common::String keyword;
	Common::String args;
	Common::String section;

	text.reset(file);

	if (!readStatement(text, keyword, kKeywordMax, args, 500))
		return false;

	_name = name;

	if (!readStatement(text, keyword, kKeywordMax, args, 500))
		return false;

	dropLast(args);

	if (keyword == "MoveType") {
		if (args == "NumPadGoing")
			_moveType = 0;
		else if (args == "ArrowGoing")
			_moveType = 1;
	}

	if (!readStatement(text, keyword, kKeywordMax, args, 500))
		return false;

	if (keyword == "FonScript") {
		const int count = argsCountSections(args);

		_fonCount = count;
		_fonScripts.resize(count + 1);

		for (int i = 0; i < count; i++) {
			argsSection(args, i, section, 2000);
			_fonScripts[i].load(game, section, _lib);
		}

		_currentFon = 0;
	}

	if (!readStatement(text, keyword, kKeywordMax, args, 500))
		return false;

	dropLast(args);

	if (keyword == "LookBox") {
		_lookBox._a = argsGetInt(args, 0);
		_lookBox._b = argsGetInt(args, 1);
		_lookBox._c = argsGetInt(args, 2);
		_lookBox._d = argsGetInt(args, 3);
	}

	_items.clear();

	if (!readStatement(text, keyword, kKeywordMax, args, 500))
		return false;

	dropLast(args);

	if (keyword == "Items") {
		const int count = argsCountSections(args);

		for (int i = 0; i < count; i++) {
			argsSection(args, i, section, 2000);
			_items.push_back(game.itemFind(section, 1));
		}
	}

	if (!readStatement(text, keyword, kKeywordMax, args, 500))
		return false;

	dropLast(args);

	if (keyword == "GridToClose") {
		const int count = argsCountSections(args);

		_gridToClose.resize(count);

		for (int i = 0; i < count; i++) {
			argsSection(args, i, section, 2000);
			_gridToClose[i]._x = argsGetInt(section, 0);
			_gridToClose[i]._y = argsGetInt(section, 1);
			_gridToClose[i]._dir = argsGetInt(section, 2);
		}
	}

	_walking = 0;
	_pathLen = 0;
	_pathPos = 0;
	_chain = 0;

	if (_moveType == 0 || _moveType == 1) {
		Common::Array<byte> list;

		if (!_lib->loadByName("do.lst", list)) {
			warning("Character::load: cannot find do_file \"%s\"", name.c_str());

			return false;
		}

		TextBuffer lst;
		Common::Array<Common::String> names;

		lst.reset(list);
		memset(_doTable, 0, sizeof(_doTable));

		const int count = parseList(lst, names, _doTable);

		_doScripts.resize(count);

		for (int i = 0; i < count; i++)
			_doScripts[i].load(game, names[i], _lib);
	}

	_hasTarget = 0;
	_targetX = 0;
	_targetY = 0;
	_targetObject = -1;
	_visible = 0;
	_started = false;
	_loaded = true;
	_scriptActive = 0;
	_queuedAction = 0;

	return true;
}

// Char_start (40DAC0)
bool Character::start(Game &game, const Common::String &name) {
	if (_started)
		return false;

	if (!_loaded && !load(game, name))
		return false;

	for (int i = 0; i < _fonCount; i++)
		_fonScripts[i].prepare(game, _fonScripts[i]._name, true, _lib);

	if (_moveType == 0 || _moveType == 1) {
		for (uint i = 0; i < _doScripts.size(); i++)
			_doScripts[i].prepare(game, _doScripts[i]._name, true, _lib);
	}

	_started = true;
	_loaded = true;
	_scriptActive = 0;
	_idleTime = game._now + 27000;
	_hidden = 0;
	_lastX = _x;
	_lastY = _y;
	_okClip = 0;

	return true;
}

} // End of namespace Newrobinson

} // End of namespace NGI
