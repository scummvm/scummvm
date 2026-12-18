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

#include "common/archive.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "ngi/adv/newrobinson/newrobinson.h"

namespace NGI {

namespace Newrobinson {

static const float kSpeedFactors[11] = { 0.5f, 1.0f, 1.4f, 1.6f, 1.8f, 2.0f, 2.5f, 3.0f, 3.5f, 4.0f, 6.0f };
static const int kSpeedFrequencies[11] = { 20000, 22050, 24000, 26000, 28000, 30000, 33000, 44000, 44000, 44000, 44000 };

float speedFactor(int speed) {
	return kSpeedFactors[CLIP(speed, 0, 10)];
}

int speedFrequency(int speed) {
	return kSpeedFrequencies[CLIP(speed, 0, 10)];
}

// Game_loadStartup (417480)
bool Game::loadStartup(const Common::String &dataDir, const Common::String &startupName) {
	_dataDir = Common::Path(dataDir, '\\');
	_startupLib.reset(new NlLibrary(_dataDir.join("startup.dan")));

	Common::Array<byte> file;

	if (!_startupLib->isOpen() || !_startupLib->loadByName(startupName, file)) {
		warning("Game::loadStartup: cannot find script \"%s\"", startupName.c_str());

		return false;
	}

	TextBuffer inf;
	Common::String keyword;
	Common::String value;
	Common::String buffer;
	Common::String section;
	Common::String name;

	inf.reset(file);

	if (!readStatement(inf, keyword, kKeywordMax, value, 300))
		return false;

	dropLast(value);

	if (keyword == "SceneDirectory")
		_sceneDir = Common::Path(dataDir + value, '\\');

	if (!readStatement(inf, keyword, kKeywordMax, value, 300))
		return false;

	dropLast(value);

	if (keyword == "MovieDirectory")
		_movieDir = Common::Path(dataDir + value, '\\');

	if (!readStatement(inf, keyword, kKeywordMax, value, 300))
		return false;

	dropLast(value);

	if (keyword == "WaveDirectory") {
		_waveDir = Common::Path(dataDir + value, '\\');
		_waveLib.reset(new NlLibrary(_waveDir.join("wave.dan")));
	}

	if (!readStatement(inf, keyword, kKeywordMax, value, 300))
		return false;

	dropLast(value);

	if (keyword == "CharacterDirectory")
		_charDir = Common::Path(dataDir + value, '\\');

	if (!readStatement(inf, keyword, kKeywordMax, value, 300))
		return false;

	dropLast(value);

	if (keyword == "BarDirectory")
		_barDir = Common::Path(dataDir + value, '\\');

	_bar.parse(*this, "bar");

	if (!readStatement(inf, keyword, kKeywordMax, value, 300))
		return false;

	dropLast(value);

	if (keyword == "Text") {
		Common::Array<byte> text;

		_startupLib->loadByName(value, text);
		_text.reset(text);
	}

	if (!readStatement(inf, keyword, kKeywordMax, buffer, 2000))
		return false;

	if (keyword == "Scenes") {
		_scenes.resize(argsCountSections(buffer));

		for (uint i = 0; i < _scenes.size(); i++) {
			argsSection(buffer, i, section, 500);

			if (argsCount(section) >= 2)
				_sceneIndex = i;

			argsGet(section, 0, name, 200);
			_scenes[i].load(*this, name);
		}
	}

	if (!readStatement(inf, keyword, kKeywordMax, buffer, 2000))
		return false;

	if (keyword == "Characters") {
		_characters.resize(argsCountSections(buffer));

		for (uint i = 0; i < _characters.size(); i++) {
			Character &person = _characters[i];

			argsSection(buffer, i, section, 500);
			argsGet(section, 0, name, 200);
			person.load(*this, name);

			if (argsCount(section) >= 5) {
				person.start(*this, Common::String());
				person._visible = 1;
				_currentChar = i;
			}

			person._x = argsGetInt(section, 1);
			person._y = argsGetInt(section, 2);
			person._z = argsGetInt(section, 3);

			if (_sceneIndex >= 0)
				person._z += _scenes[_sceneIndex]._zPerGrid * person._y;
		}
	}

	if (!readStatement(inf, keyword, kKeywordMax, buffer, 2000))
		return false;

	if (keyword == "IntVariables") {
		_intVars.resize(argsCountSections(buffer));

		for (uint i = 0; i < _intVars.size(); i++) {
			argsSection(buffer, i, section, 2000);
			argsGet(section, 0, name, 2000);
			_intVars[i]._name = name;

			if (argsCount(section) == 2)
				_intVars[i]._value = argsGetInt(section, 1);
			else
				_intVars[i]._value = 0;
		}
	}

	if (!readStatement(inf, keyword, kKeywordMax, buffer, 2000))
		return false;

	if (keyword == "CharVariables") {
		_charVars.resize(argsCountSections(buffer));

		for (uint i = 0; i < _charVars.size(); i++) {
			argsSection(buffer, i, section, 2000);
			argsGet(section, 0, name, 2000);
			_charVars[i]._name = name;

			if (argsCount(section) == 2) {
				argsGet(section, 1, name, 2000);
				_charVars[i]._text = unquote(name);
			} else {
				_charVars[i]._text = "Nothing";
			}
		}
	}

	if (!readStatement(inf, keyword, kKeywordMax, value, 500))
		return false;

	if (keyword == "GridDebug") {
		argsSection(value, 0, section, 10000);
		_gridDebug = argsGetInt(section, 0);
	}

	if (!readStatement(inf, keyword, kKeywordMax, value, 500))
		return false;

	// DelayFactor: the value is read and not used
	if (keyword == "DelayFactor")
		argsSection(value, 0, section, 10000);

	_loaded = true;

	return true;
}

// the names of the finders are compared without the case (the original makes both upper case)
int Game::sceneFind(const Common::String &name) const {
	for (uint i = 0; i < _scenes.size(); i++) {
		if (name.equalsIgnoreCase(_scenes[i]._name))
			return i;
	}

	return -1;
}

int Game::characterFind(const Common::String &name) const {
	for (uint i = 0; i < _characters.size(); i++) {
		if (name.equalsIgnoreCase(_characters[i]._name))
			return i;
	}

	return -1;
}

int Game::objectFind(const Common::String &sceneName, const Common::String &name) const {
	const int scene = sceneFind(sceneName);

	if (scene < 0)
		return -1;

	const Common::Array<Object> &objects = _scenes[scene]._objects;

	for (uint i = 0; i < objects.size(); i++) {
		if (name.equalsIgnoreCase(objects[i]._name))
			return i;
	}

	return -1;
}

int Game::itemFind(const Common::String &name, int list) const {
	if (list == 1) {
		for (uint i = 0; i < _bar._items.size(); i++) {
			if (name.equalsIgnoreCase(_bar._items[i]._name))
				return i;
		}
	} else if (list == 0) {
		for (uint i = 0; i < _bar._shown.size(); i++) {
			if (name.equalsIgnoreCase(_bar._shown[i]._name))
				return i;
		}
	}

	return -1;
}

int Game::intVarFind(const Common::String &name) const {
	for (uint i = 0; i < _intVars.size(); i++) {
		if (name.equalsIgnoreCase(_intVars[i]._name))
			return i;
	}

	return -1;
}

int Game::charVarFind(const Common::String &name) const {
	for (uint i = 0; i < _charVars.size(); i++) {
		if (name.equalsIgnoreCase(_charVars[i]._name))
			return i;
	}

	return -1;
}

int Game::textVarFind(const Common::String &name) const {
	if (_sceneIndex < 0)
		return -1;

	const Common::Array<TextVariable> &vars = _scenes[_sceneIndex]._textVars;

	for (uint i = 0; i < vars.size(); i++) {
		if (name.equalsIgnoreCase(vars[i]._name))
			return i;
	}

	return -1;
}

int Game::soundVarFind(const Common::String &name) const {
	if (_sceneIndex < 0)
		return -1;

	const Common::Array<SoundVariable> &vars = _scenes[_sceneIndex]._soundVars;

	for (uint i = 0; i < vars.size(); i++) {
		if (name.equalsIgnoreCase(vars[i]._name))
			return i;
	}

	return -1;
}

// text_readLine (41F3D0): the lines before it are read and dropped
void Game::textReadLine(int line, Common::String &out, int maxLen) {
	Common::String skipped;

	_text._pos = 0;

	for (int i = 0; i < line; i++)
		readLine(_text, skipped, 2000);

	readLine(_text, out, maxLen);
}

// Movie_openArchive (40A870): the library of a movie, shared by its scripts; null if missing
LibraryPtr Game::openMovie(const Common::String &name) {
	if (_movies.contains(name))
		return _movies[name];

	LibraryPtr lib;
	const Common::Path path = _movieDir.join(name);

	if (SearchMan.hasFile(path))
		lib.reset(new NlLibrary(path));

	if (lib && !lib->isOpen())
		lib.reset();

	_movies[name] = lib;

	return lib;
}

} // End of namespace Newrobinson

} // End of namespace NGI
