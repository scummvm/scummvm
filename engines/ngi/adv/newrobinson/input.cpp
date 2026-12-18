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

#include "ngi/ngi.h"
#include "ngi/adv/newrobinson/newrobinson.h"

namespace NGI {

namespace Newrobinson {

// a click, a key and the right button stop the action that Roby plays when Interrupt is on
static void interruptAction(Game &game) {
	if (!game._interrupt)
		return;

	const int roby = game.characterFind("Roby");

	// auto-accepted crash guard: the character is not tested in the original
	if (roby >= 0)
		game._characters[roby]._action._currentFrame = game._characters[roby]._action._totalFrames - 2;
}

// CMainFrame_OnLButtonDown (402DF0)
void Game::onLButtonDown() {
	if (_inMiniGame)
		return;

	_mouseDown = 1;
	interruptAction(*this);

	if (_cursorPos.x > scene()._screenWidth || _cursorPos.y > scene()._screenHeight) {
		if (!_barLocked)
			_bar.updateHover(*this);
	}
}

// CMainFrame_OnLButtonUp (402A60)
void Game::onLButtonUp() {
	if (_inMiniGame)
		return;

	_mouseDown = 0;

	Scene &place = scene();
	Character &person = current();

	if (_cursorPos.x > place._screenWidth || _cursorPos.y > place._screenHeight) {
		if (!_barLocked)
			_bar.onClick(*this);

		_hoverCursor = 0;

		return;
	}

	if (!_mouseOn) {
		_clickWorldX = place._scrollX + _cursorPos.x;
		_clickWorldY = place._scrollY + _cursorPos.y;
		_clickPending = 1;

		return;
	}

	int object = 0;

	if (place.hitTest(*this, _cursorPos.x, _cursorPos.y, object)) {
		if (person._scriptActive <= 1) {
			person.endScript(*this);
			person.playScript(*this, objectActionScriptName(object), 1);
		}
	} else if (_walkEnabled) {
		if (person.walkTo(*this, _cursorPos.x, _cursorPos.y)) {
			_hoverCursor = 0;

			if (person._queuedAction != 1)
				person.endScript(*this);

			if (_activeItem) {
				person._queuedAction = 1;

				if (!person._walking) {
					Common::String name = person._name.substr(0, 2);

					if (_activeItem < static_cast<int>(_bar._shown.size()))
						name += _bar._shown[_activeItem]._name;

					name = name.substr(0, 5);

					if (!person.playScript(*this, name, 0)) {
						person._queuedAction = 0;
						person._scriptActive = 0;
					}

					person._queuedAction = 0;
				}
			}
		} else {
			_hoverCursor = 0;
			person.endScript(*this);
		}
	}
}

// CMainFrame_OnRButtonDown (403940)
void Game::onRButtonDown() {
	if (_barLocked || _inMiniGame)
		return;

	_activeItem = 0;
	_barRedrawFlag = 1;
	interruptAction(*this);
}

// CMainFrame_OnKeyDown (421DE0)
void Game::onKeyDown() {
	if (!_inMiniGame)
		interruptAction(*this);
}

// Object_actionScriptName (41E320): character 2 letters, item 3, object 3
Common::String Game::objectActionScriptName(int object) {
	Common::String name = current()._name.substr(0, 2);

	if (_activeItem < static_cast<int>(_bar._shown.size()))
		name += _bar._shown[_activeItem]._name;

	name = name.substr(0, 5);
	name += scene()._objects[object]._name;

	return name.substr(0, 8);
}

} // End of namespace Newrobinson

} // End of namespace NGI
