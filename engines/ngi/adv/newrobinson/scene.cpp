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

// gridIndex (408D30): the bounds are inclusive and a cell outside is the first one
static int gridIndex(int x, int y, int columns, int rows) {
	if (x <= columns && y <= rows && x >= 0 && y >= 0)
		return x + columns * y;

	return 0;
}

// Scene_gridIndex (408CD0)
int Scene::gridIndex(int x, int y) const {
	return Newrobinson::gridIndex(x, y, _gridColumns, _gridRows);
}

// Scene_load (4119D0)
bool Scene::load(Game &game, const Common::String &name) {
	if (_loaded || _started)
		return false;

	_lib.reset(new NlLibrary(game._sceneDir.join(name + ".dan")));

	Common::Array<byte> file;

	if (!_lib->isOpen() || !_lib->loadByName(name + ".scn", file)) {
		warning("Scene::load: cannot find scene \"%s.scn\"", name.c_str());

		return false;
	}

	TextBuffer text;
	Common::String keyword;
	Common::String buffer;
	Common::String section;
	Common::String part;

	text.reset(file);

	if (!readStatement(text, keyword, kKeywordMax, buffer, 2500))
		return false;

	_name = name;

	if (!readStatement(text, keyword, kKeywordMax, buffer, 2500))
		return false;

	dropLast(buffer);

	if (keyword == "ScreenName")
		_screenName = buffer;

	if (!readStatement(text, keyword, kKeywordMax, buffer, 2500))
		return false;

	dropLast(buffer);

	if (keyword == "BarName")
		_barName = buffer;

	if (!readStatement(text, keyword, kKeywordMax, buffer, 2500))
		return false;

	if (keyword == "ScreenSize") {
		argsSection(buffer, 0, section, 2000);
		_screenWidth = argsGetInt(section, 0);
		_screenHeight = argsGetInt(section, 1);
	}

	if (!readStatement(text, keyword, kKeywordMax, buffer, 2500))
		return false;

	if (keyword == "ScrollPar") {
		argsSection(buffer, 0, section, 2000);
		_scrollParX = argsGetInt(section, 0);
		_scrollParY = argsGetInt(section, 1);
	}

	if (!readStatement(text, keyword, kKeywordMax, buffer, 2500))
		return false;

	if (keyword == "ScrollDesc") {
		argsSection(buffer, 0, section, 2000);
		_scrollDescX = argsGetInt(section, 0);
		_scrollDescY = argsGetInt(section, 1);
	}

	if (!readStatement(text, keyword, kKeywordMax, buffer, 2500))
		return false;

	if (keyword == "LeftTopGrid") {
		argsSection(buffer, 0, section, 2000);
		_leftTopGridX = argsGetInt(section, 0);
		_leftTopGridY = argsGetInt(section, 1);
	}

	if (!readStatement(text, keyword, kKeywordMax, buffer, 2500))
		return false;

	if (keyword == "GridSize") {
		argsSection(buffer, 0, section, 2000);
		_gridSizeX = argsGetInt(section, 0);
		_gridSizeY = argsGetInt(section, 1);
	}

	if (!readStatement(text, keyword, kKeywordMax, buffer, 2500))
		return false;

	if (keyword == "GridLength") {
		argsSection(buffer, 0, section, 2000);
		_gridColumns = argsGetInt(section, 0);
		_gridRows = argsGetInt(section, 1);
	}

	if (!readStatement(text, keyword, kKeywordMax, buffer, 2500))
		return false;

	if (keyword == "GridShift") {
		argsSection(buffer, 0, section, 2000);
		_gridShiftX = argsGetInt(section, 0);
		_gridShiftY = argsGetInt(section, 1);
	}

	if (!readStatement(text, keyword, kKeywordMax, buffer, 2500))
		return false;

	if (keyword == "ZPerGrid") {
		argsSection(buffer, 0, section, 2000);
		_zPerGrid = argsGetInt(section, 0);
	}

	// one cell more than the grid has, as the original
	_grid.resize(MAX(_gridColumns * _gridRows, 0) + 1);

	if (!readStatement(text, keyword, kKeywordMax, buffer, 2000))
		return false;

	if (keyword == "ClosedVert") {
		const int count = argsCountSections(buffer);

		for (int i = 0; i < count; i++) {
			argsSection(buffer, i, part, 2500);

			const uint cell = gridIndex(argsGetInt(part, 0), argsGetInt(part, 1));

			if (cell < _grid.size())
				_grid[cell]._closed = 1;
		}
	}

	if (!readStatement(text, keyword, kKeywordMax, buffer, 2000))
		return false;

	if (keyword == "ClosedDir") {
		const int count = argsCountSections(buffer);

		for (int i = 0; i < count; i++) {
			argsSection(buffer, i, part, 2500);

			const uint cell = gridIndex(argsGetInt(part, 0), argsGetInt(part, 1));
			const int dir = argsGetInt(part, 2);

			// auto-accepted crash guard: the original writes outside a cell for a bad direction
			if (cell < _grid.size() && dir >= 0 && dir < 10)
				_grid[cell]._dir[dir] = 1;
		}
	}

	if (!readStatement(text, keyword, kKeywordMax, buffer, 2000))
		return false;

	if (keyword == "ObjectList") {
		_objects.resize(argsCountSections(buffer));

		for (uint i = 0; i < _objects.size(); i++) {
			Object &object = _objects[i];
			Common::String objectName;
			Common::String flag;

			argsSection(buffer, i, part, 2500);
			argsGet(part, 0, objectName, 200);
			object._x = argsGetInt(part, 1);
			object._y = argsGetInt(part, 2);
			object._z = object._zCoord + _zPerGrid * object._y;

			object._preloadFrames = true;

			switch (argsCount(part)) {
			case 3:
				object._active = 0;
				break;

			case 4:
				argsGet(part, 3, flag, 1200);

				if (flag == "*") {
					object._active = 1;
				} else if (flag.equalsIgnoreCase("n")) {
					object._active = 0;
					object._preloadFrames = false;
				}

				break;

			case 5:
				object._preloadFrames = false;
				object._active = 1;
				break;

			default:
				break;
			}

			object.load(game, _lib, objectName, object._y, _zPerGrid);
		}
	}

	_soundStarts.clear();

	if (!readStatement(text, keyword, kKeywordMax, buffer, 20000))
		return false;

	if (keyword == "SoundVariables") {
		_soundVars.resize(argsCountSections(buffer));

		for (uint i = 0; i < _soundVars.size(); i++) {
			SoundVariable &var = _soundVars[i];
			Common::String wave;

			argsSection(buffer, i, part, 5000);
			argsGet(part, 0, section, 2000);
			var._name = section;

			const int count = argsCount(part);

			if (count >= 3) {
				argsGet(part, 1, wave, 2000);
				var._param = argsGetInt(part, 2);
				var._wave = unquote(wave);

				if (count == 4)
					_soundStarts.push_back(i);
			}
		}
	}

	if (!readStatement(text, keyword, kKeywordMax, buffer, 20000))
		return false;

	if (keyword == "TextVariables") {
		_textVars.resize(argsCountSections(buffer));

		for (uint i = 0; i < _textVars.size(); i++) {
			TextVariable &var = _textVars[i];

			argsSection(buffer, i, part, 10000);
			argsGet(part, 0, section, 2000);
			var._name = section;

			if (argsCount(part) == 2) {
				game.textReadLine(argsGetInt(part, 1), section, 2000);
				var._text = unquote(section);
			}
		}
	}

	if (!readStatement(text, keyword, kKeywordMax, buffer, 2000))
		return false;

	if (keyword == "Music") {
		argsCountSections(buffer);
		argsSection(buffer, 0, section, 2500);
		_music = section;
	} else {
		warning("Error in %s in \"Music\" command", _name.c_str());
	}

	_loaded = true;
	_started = false;

	return true;
}

// Object_load (40B550)
bool Object::load(Game &game, const LibraryPtr &lib, const Common::String &name, int y, int zPerGrid) {
	if (_started || _loaded)
		return false;

	Common::Array<byte> file;

	if (!lib->loadByName(name + ".OB", file)) {
		warning("Object::load: cannot find object \"%s.OB\"", name.c_str());

		return false;
	}

	TextBuffer text;
	Common::String keyword;
	Common::String args;
	Common::String section;
	Common::String part;

	text.reset(file);

	if (!readStatement(text, keyword, kKeywordMax, args, 500))
		return false;

	_name = name;

	if (!readStatement(text, keyword, kKeywordMax, args, 500))
		return false;

	dropLast(args);

	if (keyword == "FonScript") {
		_hasScript = args != "NULL";

		if (_hasScript) {
			argsGet(args, 0, section, 2000);

			if (!_script.load(game, section, lib))
				return false;
		}
	}

	if (!readStatement(text, keyword, kKeywordMax, args, 500))
		return false;

	if (keyword == "ZCoord") {
		argsSection(args, 0, section, 2000);
		_zCoord = argsGetInt(section, 0);
		_z = _zCoord + zPerGrid * y;
	}

	if (!readStatement(text, keyword, kKeywordMax, section, 2000))
		return false;

	if (keyword == "ClosedVert") {
		const int count = argsCountSections(section);

		_closedVert.resize(count);

		for (int i = 0; i < count; i++) {
			argsSection(section, i, args, 500);
			_closedVert[i]._x = argsGetInt(args, 0);
			_closedVert[i]._y = argsGetInt(args, 1);
		}
	}

	if (!readStatement(text, keyword, kKeywordMax, section, 2000))
		return false;

	if (keyword == "ClosedDir") {
		const int count = argsCountSections(section);

		_closedDir.resize(count);

		for (int i = 0; i < count; i++) {
			argsSection(section, i, args, 500);
			_closedDir[i]._x = argsGetInt(args, 0);
			_closedDir[i]._y = argsGetInt(args, 1);
			_closedDir[i]._dir = argsGetInt(args, 2);
		}
	}

	if (!readStatement(text, keyword, kKeywordMax, section, 2000))
		return false;

	if (keyword == "ActiveZone") {
		const int count = argsCountSections(section);

		_zones.resize(count);

		for (int i = 0; i < count; i++) {
			argsSection(section, i, args, 500);
			_zones[i]._a = argsGetInt(args, 0);
			_zones[i]._b = argsGetInt(args, 1);
			_zones[i]._c = argsGetInt(args, 2);
			_zones[i]._d = argsGetInt(args, 3);
		}
	}

	if (!readStatement(text, keyword, kKeywordMax, args, 500))
		return false;

	if (keyword == "Cursor") {
		argsSection(args, 0, section, 2000);
		_cursor = argsGetInt(section, 0);
	}

	if (!readStatement(text, keyword, kKeywordMax, args, 500))
		return false;

	if (keyword == "Text") {
		argsSection(args, 0, section, 2000);
		game.textReadLine(argsGetInt(section, 0), args, 500);
		_text = unquote(args);
	}

	_drawOwns = 0;
	_drawPending = 0;
	_loaded = true;
	_started = false;
	_finished = 0;

	return true;
}

} // End of namespace Newrobinson

} // End of namespace NGI
