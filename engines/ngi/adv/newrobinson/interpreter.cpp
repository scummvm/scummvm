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

#include "common/system.h"
#include "common/textconsole.h"

#include "graphics/cursorman.h"

#include "ngi/ngi.h"
#include "ngi/adv/newrobinson/newrobinson.h"
#include "ngi/adv/newrobinson/reader.h"

namespace NGI {

namespace Newrobinson {

// object_create (41E9A0)
void Game::objectCreate(const Common::String &sceneName, const Common::String &object, const Common::String &person, int x, int y) {
	const int place = sceneFind(sceneName);

	if (!person.empty()) {
		const int owner = characterFind(person);

		// auto-accepted crash guard: the character is not tested in the original
		if (owner >= 0) {
			x += _characters[owner]._x;
			y += _characters[owner]._y;
		}
	}

	const int index = objectFind(sceneName, object);

	if (index == -1 || place < 0) {
		warning("Error: Can't find object \"%s\" in scene \"%s\".", object.c_str(), sceneName.c_str());

		return;
	}

	Object &thing = _scenes[place]._objects[index];

	thing._x = x;
	thing._y = y;
	thing._z = thing._zCoord + _scenes[place]._zPerGrid * y;
	thing._active = 1;
	thing._script._timed = false;
	thing._script._currentFrame = 0;
	thing._script._nextTime = _now;

	if (place == _sceneIndex)
		_redrawObjects.push_back(index);

	scene().buildDrawOrder(*this);
}

// object_delete (41EC90)
void Game::objectDelete(const Common::String &sceneName, const Common::String &object) {
	const int place = sceneFind(sceneName);
	const int index = objectFind(sceneName, object);

	if (place == -1 || index == -1)
		return;

	_scenes[place]._objects[index]._active = 0;
	_scenes[place]._objects[index].openGrid(_scenes[place]);
}

// scene_go (41ED60)
void Game::sceneGo(const Common::String &name, int x, int y) {
	scene().clearAndPresent(*this);

	const int index = sceneFind(name);

	// auto-accepted crash guard: the scene is not tested in the original
	if (index < 0) {
		warning("scene_go: no scene \"%s\"", name.c_str());

		return;
	}

	scene().stop(*this);
	_sceneIndex = index;
	scene().start(*this, name);

	Scene &place = scene();

	place._scrollX = 0;
	place._scrollY = 0;

	if (place._scrollableX)
		place._scrollX = place._gridSizeX * x - 320;

	if (place._scrollableY)
		place._scrollY = place._gridSizeY * y - 240;

	if (place._scrollX < 20)
		place._scrollX = 0;

	if (place._scrollY < 20)
		place._scrollY = 0;

	if (place._scrollX > place._screenWidth - 660)
		place._scrollX = place._screenWidth - 640;

	// the height bound is made from the width, as in the original
	if (place._scrollY > place._screenWidth - 500)
		place._scrollY = place._screenWidth - 480;

	place._targetX = place._scrollX;
	place._targetY = place._scrollY;

	const int frid = characterFind("Frid");

	if (frid >= 0 && _characters[frid]._hidden == 1)
		_otherChar = 2;
	else
		_otherChar = 1 - _currentChar;

	_barRedrawFlag = 1;
	_bar.update(*this);

	// the pending presses and releases of the left button are dropped
	for (int type = 0; type < 2; type++) {
		const Common::EventType kind = type == 0 ? Common::EVENT_LBUTTONDOWN : Common::EVENT_LBUTTONUP;

		for (Common::List<Common::Event>::iterator it = _events.begin(); it != _events.end();) {
			if (it->type == kind)
				it = _events.erase(it);
			else
				++it;
		}
	}
}

// the test of an If: the int variable has the number
static bool ifValue(const Game &game, const Common::String &name, int number) {
	const int index = game.intVarFind(name);

	// auto-accepted crash guard: the variable is not tested in the original
	if (index == -1)
		return false;

	return game._intVars[index]._value == number;
}

// script_runStatement (419FF0): the statements of a frame, keywords tested in the original order
void Game::runStatement(const Common::String &keywordIn, const Common::String &args, const char *owner) {
	Common::String keyword = keywordIn;
	const Common::String person = owner ? owner : "";

	if (keyword.empty())
		return;

	if (keyword.lastChar() == ';')
		keyword.deleteLastChar();

	Common::String section;
	Common::String first;
	Common::String second;
	Common::String third;
	int count;

	if (keyword.equalsIgnoreCase("If")) {
		bool condition = false;

		count = argsCount(args);

		if (count != 2 && count != 5)
			return;

		argsSection(args, 0, section, 100);

		if (count == 2) {
			argsGet(section, 0, first, 500);
			condition = ifValue(*this, first, argsGetInt(section, 1));
		} else {
			bool left;
			bool right = false;

			argsGet(section, 0, first, 100);
			left = ifValue(*this, first, argsGetInt(section, 1));
			argsGet(section, 2, second, 3);
			argsGet(section, 3, first, 100);

			if (ifValue(*this, first, argsGetInt(section, 4)))
				right = true;

			if (!second.empty() && second[0] == '&' && left && right)
				condition = true;
			else if (!second.empty() && second[0] == '|' && (left || right))
				condition = true;
		}

		// auto-accepted crash guard: the depth of the stack is not tested in the original
		if (_ifDepth < 50) {
			if (!_ifDepth || _ifCond[_ifDepth])
				_ifCond[++_ifDepth] = condition;
			else
				_ifCond[++_ifDepth] = 0;
		}

		return;
	}

	if (keyword.equalsIgnoreCase("EndIf")) {
		if (--_ifDepth < 0)
			_ifDepth = 0;

		return;
	}

	if (_ifDepth && !_ifCond[_ifDepth])
		return;

	if (keyword == "Set" || keyword == "Shift") {
		if (argsCount(args) != 3)
			return;

		argsSection(args, 0, section, 100);
		argsGet(section, 0, first, 100);
		argsGet(section, 1, second, 100);
		const int value = argsGetInt(section, 2);
		const int index = characterFind(first);

		// auto-accepted crash guard: the character is not tested in the original
		if (index >= 0) {
			Character &other = _characters[index];

			if (keyword == "Set") {
				if (second == "X")
					other._x = value;
				else if (second == "Y")
					other._y = value;
				else if (second == "Z")
					other._z = scene()._zPerGrid * other._y + value;
			} else {
				if (second == "X")
					other._x += value;
				else if (second == "Y")
					other._y += value;
				else if (second == "Z")
					other._z += value;
			}
		}

		scene().buildDrawOrder(*this);

		return;
	}

	if (keyword == "Aproach") {
		int object = -1;
		int x;
		int y;

		count = argsCount(args);

		if (count != 3 && count != 4)
			return;

		argsSection(args, 0, section, 100);
		argsGet(section, 0, first, 100);

		if (count == 4) {
			argsGet(section, 1, second, 100);
			x = argsGetInt(section, 2);
			y = argsGetInt(section, 3);
			object = objectFind(scene()._name, second);

			// auto-accepted crash guard: the object is not tested in the original
			if (object < 0)
				return;

			x += scene()._objects[object]._x;
			y += scene()._objects[object]._y;
		} else {
			x = argsGetInt(section, 1);
			y = argsGetInt(section, 2);
		}

		const int index = characterFind(first);

		// auto-accepted crash guard: the character is not tested in the original
		if (index < 0)
			return;

		Character &other = _characters[index];

		if (other._hasTarget != 1) {
			other._targetX = x;
			other._targetY = y;
			other._targetObject = object;
		}

		Scene &place = scene();

		x *= place._gridSizeX;
		y *= place._gridSizeY;
		x += place._leftTopGridX - place._scrollX;

		if (!other.walkTo(*this, x, place._leftTopGridY - place._scrollY + y))
			other.endScript();

		other._hasTarget = 1;

		return;
	}

	if (keyword == "CreateObject") {
		count = argsCount(args);

		if (count != 4 && count != 5)
			return;

		int x;
		int y;

		argsSection(args, 0, section, 100);
		argsGet(section, 0, first, 100);
		argsGet(section, 1, second, 100);

		if (count == 5) {
			argsGet(section, 2, third, 100);
			x = argsGetInt(section, 3);
			y = argsGetInt(section, 4);
		} else {
			x = argsGetInt(section, 2);
			y = argsGetInt(section, 3);
		}

		objectCreate(first, second, third, x, y);

		return;
	}

	if (keyword == "DelObject") {
		argsSection(args, 0, section, 100);
		argsGet(section, 0, first, 100);
		argsGet(section, 1, second, 100);
		objectDelete(first, second);

		return;
	}

	if (keyword == "GoScene") {
		count = argsCount(args);

		if (count < 3)
			return;

		_ifDepth = 0;

		const int pairs = (count - 3) / 2;

		argsSection(args, 0, section, 100);
		argsGet(section, 0, first, 100);
		setWaitCursor();
		_idleEnabled = false;
		sceneGo(first, 0, 0);
		_idleEnabled = true;
		scene().applySoundVolume(*this);
		_clickPending = 0;

		int at = 1;

		for (int i = 0; i < pairs; i++) {
			argsGet(section, at, second, 40);
			argsGet(section, at + 1, third, 40);
			at += 2;

			const int index = characterFind(second);

			// auto-accepted crash guard: the character is not tested in the original
			if (index < 0)
				continue;

			Character &other = _characters[index];

			if (other._hidden != 1) {
				other._x = 0;
				other._y = 0;
				other._z = 0;
				other.endScript();

				// auto-accepted crash guard: the script is not tested in the original
				if (other._currentFon >= 0 && other._currentFon < static_cast<int>(other._fonScripts.size())) {
					other._fonScripts[other._currentFon]._currentFrame = 0;
					other._fonScripts[other._currentFon]._timed = false;
				}

				other._walking = 0;
				other.playScript(*this, third, 0);
			}
		}

		Scene &place = scene();
		int x = argsGetInt(section, at);
		int y = argsGetInt(section, at + 1);

		if (place._scrollableX) {
			x = place._leftTopGridX + place._gridSizeX * x;

			if (x < 0)
				x = 0;

			if (x > place._screenWidth - 640)
				x = place._screenWidth - 640;
		}

		if (place._scrollableY) {
			y = place._leftTopGridY + place._gridSizeY * y;

			if (y < 0)
				y = 0;

			if (y > place._screenHeight - 480)
				y = place._screenHeight - 480;
		}

		place._scrollX = x;
		place._targetX = x;
		place._scrollY = y;
		place._targetY = y;
		place.scrollStep();
		_scriptAbort = 1;

		return;
	}

	if (keyword == "AddItem") {
		count = argsCount(args);
		argsSection(args, 0, section, 100);

		if (count != 1 && count != 2)
			return;

		argsGet(section, 0, first, 100);

		if (count == 1) {
			if (_bar.addItem(*this, first, person) == -1)
				warning("No such item ! (no such item defined)");
		} else {
			argsGet(section, 1, second, 100);

			if (_bar.addItem(*this, second, first) == -1)
				warning("No such item ! (no such item defined)");
		}

		return;
	}

	if (keyword == "DeleteItem") {
		count = argsCount(args);
		argsSection(args, 0, section, 100);

		if (count != 1 && count != 2)
			return;

		argsGet(section, 0, first, 100);

		if (count == 1) {
			_bar.removeItem(*this, first, person);
		} else {
			// the item is read from the first value twice, as in the original
			argsGet(section, 0, second, 100);
			_bar.removeItem(*this, second, first);
		}

		return;
	}

	if (keyword == "Text") {
		count = argsCount(args);

		if (count != 1 && count != 2) {
			warning("Error: to few params in \"%s\" command \"%s\" args", keyword.c_str(), args.c_str());

			return;
		}

		if (count == 1) {
			argsSection(args, 0, section, 100);

			const int index = textVarFind(section);

			// auto-accepted crash guard: the variable is not tested in the original
			if (index >= 0)
				_bar.setText(*this, scene()._textVars[index]._text, 0);
		} else {
			Common::String line;

			textReadLine(argsGetInt(args, 0), line, 500);
			_bar.setText(*this, line, 0);
		}

		return;
	}

	if (keyword == "Sound") {
		count = argsCount(args);

		if (count != 2 && count != 3)
			return;

		argsSection(args, 0, section, 100);
		argsGet(section, 0, first, 100);

		const int slot = argsGetInt(args, 1);

		if (!first.empty() && first[0] == '"') {
			// the closing quote is cut and the opening one is skipped
			Common::String wave = first.substr(1, first.size() > 1 ? first.size() - 2 : 0);

			// auto-accepted crash guard: the slot is not tested in the original
			if (slot < 0 || slot >= 16)
				return;

			SoundVariable &dynamic = scene()._dynamic[slot];

			if (dynamic._loaded && _soundOn) {
				if (dynamic._sound)
					dynamic._sound->stop();
			}

			dynamic._sound.reset();

			if (_soundOn) {
				dynamic._sound = loadSound(*this, wave, 1, Audio::Mixer::kSFXSoundType);

				if (!dynamic._sound)
					return;

				dynamic._loaded = true;
				dynamic._sound->setParams(0, sfxVolume(), speedFrequency(_speedIndex));
				dynamic._sound->play(0);
			}
		} else {
			const int index = soundVarFind(first);

			if (index == -1) {
				warning("Error: Can't find sound variable %s", first.c_str());

				return;
			}

			SoundVariable &var = scene()._soundVars[index];

			if (var._loaded && _soundOn && var._sound) {
				var._sound->setParams(0, sfxVolume(), speedFrequency(_speedIndex));
				var._sound->play(0);
			}
		}

		return;
	}

	if (keyword == "SetVert") {
		count = argsCount(args);

		if (count != 3 && count != 4)
			return;

		int x;
		int y;

		argsSection(args, 0, section, 100);

		if (count == 4) {
			argsGet(section, 0, first, 100);
			x = argsGetInt(section, 1);
			y = argsGetInt(section, 2);
			argsGet(section, 3, second, 100);
		} else {
			x = argsGetInt(section, 0);
			y = argsGetInt(section, 1);
			argsGet(section, 2, second, 100);
		}

		scene().setCellClosed(*this, first, x, y, second != "open");

		return;
	}

	if (keyword == "SetDir") {
		count = argsCount(args);

		if (count != 4 && count != 5)
			return;

		int x;
		int y;
		int dir;

		argsSection(args, 0, section, 100);

		if (count == 5) {
			argsGet(section, 0, first, 100);
			x = argsGetInt(section, 1);
			y = argsGetInt(section, 2);
			dir = argsGetInt(section, 3);
			argsGet(section, 4, second, 100);
		} else {
			x = argsGetInt(section, 0);
			y = argsGetInt(section, 1);
			dir = argsGetInt(section, 2);
			argsGet(section, 3, second, 100);
		}

		scene().setCellDirClosed(*this, first, x, y, dir, second != "open");

		return;
	}

	if (keyword == "ShiftScreen") {
		if (argsCount(args) != 2)
			return;

		argsSection(args, 0, section, 100);
		scene().shiftScreen(argsGetInt(section, 0), argsGetInt(section, 1));

		return;
	}

	if (keyword == "SetActive") {
		if (argsCount(args) != 1)
			return;

		argsSection(args, 0, section, 100);
		argsGet(section, 0, first, 500);

		int index = itemFind(first, 0);

		if (index == -1) {
			index = characterFind(first);

			if (index == -1) {
				warning("Error: Can't find character or item - \"%s\" in \"%s\" command ", args.c_str(), keyword.c_str());

				return;
			}

			_currentChar = index;
			_bar.layoutInventory(*this);

			const int frid = characterFind("Frid");

			if (frid >= 0 && _characters[frid]._hidden == 1)
				_otherChar = 2;
			else
				_otherChar = 1 - _currentChar;
		} else {
			_activeItem = index;

			if (index) {
				_barFirstItem = index - 1;
				_bar.scrollToItem(*this, index - 1);
			} else {
				_barFirstItem = 0;
				_bar.scrollToItem(*this, 0);
			}
		}

		_barRedrawFlag = 1;

		return;
	}

	if (keyword == "SetMouse") {
		if (argsCount(args) != 1)
			return;

		argsSection(args, 0, section, 100);
		argsGet(section, 0, first, 500);

		if (first.equalsIgnoreCase("on")) {
			_mouseOn = 1;
			_walkEnabled = 1;
		} else if (first.equalsIgnoreCase("off")) {
			_mouseOn = 0;
			_walkEnabled = 0;
		} else {
			warning("Error: in \"Mouse %s\"  command", first.c_str());
		}

		return;
	}

	if (keyword == "SetVar" || keyword == "AddVar") {
		if (argsCount(args) != 2)
			return;

		argsSection(args, 0, section, 100);
		argsGet(section, 0, first, 500);

		const int target = intVarFind(first);

		if (target == -1) {
			warning("Error: Can't find int variable \"%s\".", first.c_str());

			return;
		}

		argsGet(section, 1, first, 500);

		const int source = intVarFind(first);
		const int value = source == -1 ? argsGetInt(section, 1) : _intVars[source]._value;

		if (keyword == "SetVar")
			_intVars[target]._value = value;
		else
			_intVars[target]._value += value;

		return;
	}

	if (keyword == "SetCharVar") {
		if (argsCount(args) != 2)
			return;

		argsSection(args, 0, section, 100);
		argsGet(section, 0, first, 500);

		const int target = charVarFind(first);

		if (target == -1) {
			warning("Error: Can't find char variable \"%s\".", first.c_str());

			return;
		}

		argsGet(section, 1, first, 500);

		const int source = charVarFind(first);

		if (source == -1)
			_charVars[target]._text = unquote(first);
		else
			_charVars[target]._text = _charVars[source]._text;

		return;
	}

	if (keyword == "StartGame") {
		if (argsCount(args) != 3)
			return;

		argsSection(args, 0, section, 100);

		const int number = argsGetInt(section, 0);

		argsGet(section, 1, first, 500);

		const int result = intVarFind(first);

		if (result == -1) {
			warning("Error: Can't find int variable \"%s\".", first.c_str());

			return;
		}

		argsGet(section, 2, first, 500);

		if (intVarFind(first) == -1) {
			warning("Error: Can't find int variable \"%s\".", first.c_str());

			return;
		}

		warning("STUB/untested: StartGame %d: the mini games are not ported, the game counts as not won", number);

		_inMiniGame = 1;
		_idleEnabled = false;
		_intVars[result]._value = 0;
		_idleEnabled = true;
		_inMiniGame = 0;
		_barRedrawFlag = 1;
		_skipPresent = 1;

		return;
	}

	if (keyword == "HideChar" || keyword == "ShowChar") {
		if (argsCount(args) != 1)
			return;

		argsSection(args, 0, section, 100);
		argsGet(section, 0, first, 500);

		const int index = characterFind(first);

		if (index == -1) {
			warning("Error: Can't find character \"%s\".", first.c_str());

			return;
		}

		const int frid = characterFind("Frid");

		if (keyword == "HideChar") {
			_characters[index]._hidden = 1;

			if (index == frid)
				_otherChar = 2;
		} else {
			_characters[index]._hidden = 0;

			if (index == frid && _otherChar == 2)
				_otherChar = 0;
		}

		return;
	}

	if (keyword == "SetRest") {
		if (argsCount(args) != 3)
			return;

		argsSection(args, 0, section, 100);
		argsGet(section, 0, first, 500);

		const int index = characterFind(first);

		if (index == -1) {
			warning("Error: Can't find character \"%s\".", first.c_str());

			return;
		}

		const int slot = argsGetInt(section, 1);

		argsGet(section, 2, first, 500);

		Character &other = _characters[index];

		// auto-accepted crash guard: the slot is not tested in the original
		if (slot < 0 || slot >= static_cast<int>(other._fonScripts.size()))
			return;

		other._fonScripts[slot].stop();
		other._fonScripts[slot].unload();
		other._fonScripts[slot].load(*this, first, other._lib);
		other._fonScripts[slot].prepare(*this, first, true, other._lib);

		return;
	}

	if (keyword == "SetMusic") {
		if (argsCount(args) != 1)
			return;

		argsSection(args, 0, section, 100);
		argsGet(section, 0, first, 500);

		Common::String name = first;

		name.toLowercase();
		_musicName.toLowercase();

		if (name != _musicName && name != "continue") {
			if (name == "none") {
				if (_soundOn && _music)
					_music->stop();
			} else if (_soundOn) {
				if (_music && _musicName != "none") {
					_music->stop();
					_music.reset();
					_musicName = "none";
				}

				SoundPtr loaded = loadSound(*this, name + ".wav", 1, Audio::Mixer::kMusicSoundType);

				if (!loaded)
					return;

				_music = loaded;
				_music->setParams(0, musicVolume(), 0);
				_music->play(Sound::kLoop);
			}
		}

		if (name != "continue")
			_musicName = name;

		return;
	}

	if (keyword == "ShowNav") {
		if (argsCount(args) != 1)
			return;

		CursorMan.showMouse(false);
		argsSection(args, 0, section, 100);
		argsGet(section, 0, first, 500);
		warning("STUB/untested: ShowNav %s.avi: the movie is not played", first.c_str());
		scene().clearAndPresent(*this);
		_barRedrawFlag = 1;

		return;
	}

	if (keyword == "SetMap" || keyword == "SetBar" || keyword == "Interrupt" || keyword == "LockBar" || keyword == "ShowCursor") {
		if (argsCount(args) != 1)
			return;

		argsSection(args, 0, section, 100);
		argsGet(section, 0, first, 500);

		const bool on = first.equalsIgnoreCase("on");
		const bool off = first.equalsIgnoreCase("off");

		if (!on && !off) {
			// LockBar and ShowCursor are silent
			if (keyword == "SetMap")
				warning("Error: in \"Map %s\"  command", first.c_str());
			else if (keyword == "SetBar")
				warning("Error: in \"SetBar %s\"  command", first.c_str());
			else if (keyword == "Interrupt")
				warning("Error: in \"Mouse %s\"  command", first.c_str());

			return;
		}

		if (keyword == "SetMap") {
			_mapEnabled = on ? 1 : 0;
		} else if (keyword == "SetBar") {
			_bar._drawBar = on;

			if (on) {
				_barRedrawFlag = 1;
				_bar.update(*this);
			}
		} else if (keyword == "Interrupt") {
			_interrupt = on ? 1 : 0;
		} else if (keyword == "LockBar") {
			_barLocked = on ? 1 : 0;
		} else {
			CursorMan.showMouse(on);
		}

		return;
	}

	if (keyword == "EndGame") {
		_endGame = 1;

		return;
	}

	if (keyword == "ClearScreen")
		_clearScreen = 1;
}

} // End of namespace Newrobinson

} // End of namespace NGI
