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

// the mode of the draw of a script of a character: the hidden flag, and 2 more for Roby (R and r)
static int scriptMode(const Character &person) {
	int mode = person._hidden;

	if (!person._name.empty() && (person._name[0] == 'R' || person._name[0] == 'r'))
		mode += 2;

	return mode;
}

// the cell before the first step of the way is the z of the character, as in the original
int Character::pathAt(int index) const {
	if (index < 0)
		return _z;

	return index < 200 ? _path[index] : 0;
}

// auto-accepted crash guard: the index of the do table and the script are not tested
Script *Character::doScript(int index) {
	if (index < 0 || index >= 100)
		return nullptr;

	const int script = _doTable[index];

	if (script < 0 || script >= static_cast<int>(_doScripts.size()))
		return nullptr;

	return &_doScripts[script];
}

// Char_draw (40DD10)
void Character::draw(Game &game) {
	if (_draw._pending != true || _visible != 1)
		return;

	if (_draw._ngb)
		game.scene()._ctx->putNgbWithShadow(*_draw._ngb);

	_draw._ngb.reset();
	_draw._pending = false;
}

// Char_stop (40FF50)
void Character::stop() {
	if (!_loaded || !_started)
		return;

	_started = false;

	for (int i = 0; i < _fonCount; i++)
		_fonScripts[i].stop();

	for (uint i = 0; i < _doScripts.size(); i++)
		_doScripts[i].stop();
}

// Char_unload (410020)
void Character::unload() {
	if (_started)
		stop();

	if (!_loaded)
		return;

	_visible = 0;
	_started = false;
	_loaded = false;
	_walking = 0;
	_pathLen = 0;
	_pathPos = 0;

	for (int i = 0; i < _fonCount; i++)
		_fonScripts[i].unload();

	_fonScripts.clear();

	for (uint i = 0; i < _doScripts.size(); i++)
		_doScripts[i].unload();

	_doScripts.clear();
	_name = "Chr destroyed";
	_lib.reset();
}

// Char_playScript (4101D0): the name goes through the character variables
bool Character::playScript(Game &game, const Common::String &name, int approach) {
	if (!_loaded || !_started)
		return false;

	if (_action._name.equalsIgnoreCase(name) && _action._prepared)
		return true;

	Common::String script = name;
	int index = 0;

	while (index != -1) {
		index = game.charVarFind(script);

		if (index != -1) {
			if (script == game._charVars[index]._text)
				break;

			script = game._charVars[index]._text;
		}
	}

	if (!_action.load(game, script, game.scene()._lib))
		return false;

	if (!_action.prepare(game, script, false, game.scene()._lib))
		return false;

	_action._loop = false;
	_action._playing = true;
	_scriptActive = 1;
	_queuedAction = 0;
	_okClip = approach && !_walking;
	_hasTarget = 0;
	_targetObject = -1;

	int mode = _hidden;

	if (!script.empty() && (script[0] == 'R' || script[0] == 'r'))
		mode += 2;

	_action.update(game, _x, _y, mode, _draw);

	return true;
}

// Char_endScript (4104F0)
void Character::endScript() {
	if (!_loaded || !_started || !_action._parsed || !_action._prepared)
		return;

	_action.stop();
	_action.unload();
	_action._loop = false;
	_action._playing = false;
	_scriptActive = 0;
	_okClip = 0;
}

// the script of the item in hand: two letters of the character and the name of the item
Common::String Character::itemScriptName(const Game &game) const {
	Common::String name = _name.substr(0, 2);

	if (game._activeItem >= 0 && game._activeItem < static_cast<int>(game._bar._shown.size()))
		name += game._bar._shown[game._activeItem]._name;

	return name.substr(0, 5);
}

bool Character::currentDoPlaying() const {
	return _currentDo >= 0 && _currentDo < static_cast<int>(_doScripts.size()) && _doScripts[_currentDo]._playing;
}

// Char_update (40DDB0): the idle clips, the action script, the approach and the steps of the walk
void Character::update(Game &game) {
	if (_visible != 1 || _started != true)
		return;

	// auto-accepted crash guard: the scripts of the idle states are not tested in the original
	if (_fonScripts.size() < 3 || _currentFon < 0 || _currentFon >= static_cast<int>(_fonScripts.size()))
		return;

	_draw._pending = false;

	for (;;) {
		for (;;) {
			while (!_walking && !_scriptActive) {
				Scene &place = game.scene();
				const int cellX = place._gridSizeX * _x + place._gridShiftX + place._leftTopGridX - place._scrollX;
				const int cellY = place._gridSizeY * _y + place._gridShiftY + place._leftTopGridY - place._scrollY;
				const int left = cellX + _lookBox._a;
				const int top = cellY + _lookBox._b;
				const int right = cellX + _lookBox._c;
				const int bottom = cellY + _lookBox._d;
				const int mouseX = game._cursorPos.x;
				const int mouseY = game._cursorPos.y;
				int sector;

				if (mouseX > left) {
					if (mouseX >= right) {
						if (mouseY > top)
							sector = mouseY >= bottom ? 2 : 5;
						else
							sector = 8;
					} else if (mouseY > top) {
						sector = mouseY >= bottom ? 1 : 4;
					} else {
						sector = 7;
					}
				} else if (mouseY > top) {
					sector = mouseY >= bottom ? 0 : 3;
				} else {
					sector = 6;
				}

				if ((static_cast<int>(game._now) <= _idleTime && !_fonScripts[_currentFon]._playing) || _hidden) {
					_fonScripts[0].showFrame(game, _x, _y, sector, scriptMode(*this), _draw);
					_idleShown = 1;

					return;
				}

				if (_fonScripts[_currentFon]._playing != true && static_cast<int>(game._now) > _idleTime) {
					game.rand15();
					_currentFon = 2;
					_fonScripts[_currentFon]._playing = true;
					_fonScripts[_currentFon]._loop = false;
				}

				// the idle clip is drawn with the hidden flag alone, without the 2 of Roby
				_fonScripts[_currentFon].update(game, _x, _y, _hidden, _draw);

				if (_fonScripts[_currentFon]._playing) {
					_idleShown = 1;

					return;
				}

				_idleTime = game._now + 27000;
			}

			if (_walking && _okClip != 1 && (_moveType == 1 || _moveType == 0)) {
				game._mouseOn = 1;

				goto walk;
			}

			if (!_scriptActive)
				return;

			if (!_walking && game._walkEnabled != 1)
				game._mouseOn = 0;

			if ((!_walking && _idleShown) || _okClip)
				break;

			if (_action._currentFrame || _hasTarget != 1 || (_targetX == _x && _targetY == _y)) {
				_action.update(game, _x, _y, scriptMode(*this), _draw);

				if (_action._playing)
					return;

				game._mouseOn = 1;
				game._walkEnabled = 1;
				endScript();

				for (uint i = 0; i < game._characters.size(); i++)
					game._characters[i]._idleTime = game._now + 27000;
			} else {
				endScript();
				game._mouseOn = 1;
				game._walkEnabled = 1;
			}
		}

		if (_idleShown) {
			_idleShown = 0;
			_okClip = 1;
			game._mouseOn = 0;
			_fonScripts[1]._playing = true;
			_fonScripts[1]._loop = false;

			if (!_action.hasKeyword("Aproach")) {
				_fonScripts[1]._playing = false;
				_okClip = 0;
			}
		}

		_fonScripts[1].update(game, _x, _y, scriptMode(*this), _draw);

		if (_fonScripts[1]._playing)
			return;

		_okClip = 0;

		if (!_walking)
			break;

walk:
		_idleShown = 0;
		_fonScripts[_currentFon]._playing = false;

		if (!_pathPos && !_chain) {
			_currentDo = _doTable[50 + _path[_pathPos]];

			if (Script *current = doScript(50 + _path[_pathPos]))
				current->play(0, 0);

			_pathPos++;
		}

		if (_currentDo >= 0 && _currentDo < static_cast<int>(_doScripts.size()))
			_doScripts[_currentDo].update(game, _x, _y, scriptMode(*this), _draw);

		if (_chain == 1 && !currentDoPlaying()) {
			_currentDo = _doTable[50 + _path[_pathPos]];

			if (Script *current = doScript(50 + _path[_pathPos]))
				current->play(0, 0);

			_chain = 0;
			_pathPos++;

			if (_currentDo >= 0 && _currentDo < static_cast<int>(_doScripts.size()))
				_doScripts[_currentDo].update(game, _x, _y, scriptMode(*this), _draw);
		}

		if (currentDoPlaying())
			return;

		if (_pathPos <= _pathLen) {
			int index;

			if (_pathPos == _pathLen)
				index = 10 * pathAt(_pathPos - 1) + 5;
			else
				index = pathAt(_pathPos) + 10 * pathAt(_pathPos - 1);

			if (index >= 0 && index < 100)
				_currentDo = _doTable[index];

			if (Script *current = doScript(index))
				current->play(0, 0);

			_pathPos++;

			if (_currentDo >= 0 && _currentDo < static_cast<int>(_doScripts.size()))
				_doScripts[_currentDo].update(game, _x, _y, scriptMode(*this), _draw);

			return;
		}

		_pathPos = 0;
		_walking = 0;
		_pathLen = 0;
		_currentDo = 0;
		_hasTarget = 0;
		_targetObject = -1;

		if (_scriptActive) {
			_action._nextTime = game.timeNow();
			game._walkEnabled = 0;
		} else if (_queuedAction && game._activeItem) {
			game._walkEnabled = 0;
			endScript();

			if (!playScript(game, itemScriptName(game), 0)) {
				_queuedAction = 0;
				game._walkEnabled = 1;
				endScript();
			}

			_queuedAction = 0;
		}

		for (uint i = 0; i < game._characters.size(); i++)
			game._characters[i]._idleTime = game._now + 27000;
	}

	if (_scriptActive || _queuedAction) {
		_action._nextTime = game.timeNow();
		game._walkEnabled = 0;
	}

	_action.update(game, _x, _y, scriptMode(*this), _draw);

	if (!_action._playing) {
		game._mouseOn = 1;

		for (uint i = 0; i < game._characters.size(); i++)
			game._characters[i]._idleTime = game._now + 27000;
	}
}

} // End of namespace Newrobinson

} // End of namespace NGI
