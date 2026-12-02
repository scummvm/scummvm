/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
 *
 */

#include "comet/input.h"
#include "comet/comet.h"
#include "comet/actor.h"
#include "comet/animationmgr.h"
#include "comet/comet_gui.h"
#include "comet/dialog.h"
#include "comet/music.h"
#include "comet/resource.h"
#include "comet/resourcemgr.h"
#include "comet/scene.h"
#include "comet/screen.h"
#include "comet/talktext.h"

#include "common/stream.h"
#include "audio/audiostream.h"
#include "audio/decoders/raw.h"
#include "audio/decoders/voc.h"
#include "graphics/cursorman.h"
#include "graphics/primitives.h"
#include "graphics/surface.h"

namespace Comet {

Input::Input(CometEngine *vm)
	: _vm(vm), _mouseX(0), _mouseY(0), _keyCode(Common::KEYCODE_INVALID), _lastKey(Common::KEYCODE_INVALID), _spaceDown(false), _returnDispatched(false), _returnLatched(false), _debugAction(0),
	_keyDirection(0), _arrowDirection(0), _scriptKeybFlag(0),
	_mouseWalking(false), _mouseCursorDirection(0), _leftButton(false), _rightButton(false),
	_fastMode(0) {
}

Input::~Input() {
}

bool Input::leftButton() const {
	return _leftButton && !_vm->isFloppy();
}

bool Input::rightButton() const {
	return _rightButton && !_vm->isFloppy();
}

void Input::sync(Common::Serializer &s) {
	s.syncAsByte(_blockedInput);
}

void Input::blockInput(int flagIndex) {
	if (flagIndex == 0) {
		_blockedInput = 15;
		_vm->_actors->getActor(0)->stopWalking();
	} else {
		static const int kFlagsMap[5] = {0, 1, 8, 2, 4};
		_blockedInput |= kFlagsMap[flagIndex];
	}
}

void Input::unblockInput() {
	_blockedInput = 0;
	if (_vm->_actors->getActor(0)->_status == 2)
		_vm->_actors->getActor(0)->_status = 0;
}

int Input::mouseCalcCursorDirection(int fromX, int fromY, int toX, int toY) {
	// 16-bit arithmetic like the original: signed differences, unsigned distances
	const uint16 px = fromX, py = fromY, mx = toX, my = toY;
	const int16 deltaX = (int16)(mx - px);
	const int16 deltaY = (int16)(my - py);
	const int deltaXAbs = ABS((int)px - (int)mx);
	const int deltaYAbs = ABS((int)py - (int)my);
	int direction;
	if (deltaX == 0 && deltaY == 0)
		direction = 0;
	else if (deltaY > 0 && (uint16)deltaY > deltaXAbs && deltaYAbs > 2)
		direction = 3;
	else if (deltaY < 0 && (int16)(-deltaY) > (int16)deltaXAbs && deltaYAbs > 2)
		direction = 1;
	else if (deltaX > 0 && (uint16)deltaX > deltaYAbs && deltaXAbs > 2)
		direction = 2;
	else if (deltaX < 0 && (int16)(-deltaX) > (int16)deltaYAbs && deltaXAbs > 2)
		direction = 4;
	else
		direction = 0;
	return direction;
}

int Input::arrowDirectionToWalkDirection(int arrowDirection) {
	static const byte kWalkDirections[] = {
		0, 1, 3, 0, 4, 4, 4, 0, 2, 2, 2, 0, 0, 0, 0, 0
	};
	return kWalkDirections[arrowDirection & 0x0F];
}

void Input::handleEvents() {
	Common::Event event;
	while (_vm->_system->getEventManager()->pollEvent(event)) {
		handleEvent(event);
	}
}

int Input::directionKeyBits(Common::KeyCode code) const {
	switch (code) {
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
		return 1;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
		return 2;
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_KP4:
		return 4;
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_KP6:
		return 8;
	default:
		break;
	}
	if (_vm->isFloppy()) {
		// The floppy's key table also maps the diagonals and a second set of arrow keys
		switch (code) {
		case Common::KEYCODE_BACKQUOTE:
			return 1;
		case Common::KEYCODE_KP_MINUS:
			return 2;
		case Common::KEYCODE_BACKSLASH:
			return 4;
		case Common::KEYCODE_KP_PLUS:
			return 8;
		case Common::KEYCODE_HOME:
		case Common::KEYCODE_KP7:
			return 1 | 4;
		case Common::KEYCODE_PAGEUP:
		case Common::KEYCODE_KP9:
			return 1 | 8;
		case Common::KEYCODE_END:
		case Common::KEYCODE_KP1:
			return 2 | 4;
		case Common::KEYCODE_PAGEDOWN:
		case Common::KEYCODE_KP3:
			return 2 | 8;
		default:
			break;
		}
	}
	return 0;
}

bool Input::isModifierKey(Common::KeyCode code) const {
	return code == Common::KEYCODE_LCTRL || code == Common::KEYCODE_RCTRL || code == Common::KEYCODE_LSHIFT ||
		code == Common::KEYCODE_RSHIFT || code == Common::KEYCODE_LALT || code == Common::KEYCODE_RALT;
}

void Input::handleEvent(Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_KEYDOWN: {
		// Direction keys, and on the floppy the space bar and the modifiers, do not become the "last key"
		// that scripts see; every other key does
		const int bits = directionKeyBits(event.kbd.keycode);
		bool keepsLastKey = bits != 0;
		_keyDirection |= bits;
		if (_vm->isFloppy() && (event.kbd.keycode == Common::KEYCODE_SPACE || isModifierKey(event.kbd.keycode))) {
			keepsLastKey = true;
			if (event.kbd.keycode == Common::KEYCODE_SPACE)
				_spaceDown = true;
		}
		switch (event.kbd.keycode) {
		case Common::KEYCODE_d:
			if (event.kbd.hasFlags(Common::KBD_CTRL)) {
				_vm->openConsole();
				event.kbd.keycode = Common::KEYCODE_INVALID;
			}
			break;
		case Common::KEYCODE_f:
			if (event.kbd.hasFlags(Common::KBD_CTRL)) {
				_fastMode ^= 1;
				event.kbd.keycode = Common::KEYCODE_INVALID;
			}
			break;
		case Common::KEYCODE_g:
			if (event.kbd.hasFlags(Common::KBD_CTRL)) {
				_fastMode ^= 2;
				event.kbd.keycode = Common::KEYCODE_INVALID;
			}
			break;
		case Common::KEYCODE_RIGHTBRACKET:
		case Common::KEYCODE_LEFTBRACKET:
		case Common::KEYCODE_PERIOD:
		case Common::KEYCODE_COMMA:
			if (event.kbd.hasFlags(Common::KBD_CTRL)) {
				_debugAction = event.kbd.keycode == Common::KEYCODE_RIGHTBRACKET ? 1 : event.kbd.keycode == Common::KEYCODE_LEFTBRACKET ? 2 :
					event.kbd.keycode == Common::KEYCODE_PERIOD ? 3 : 4;
				event.kbd.keycode = Common::KEYCODE_INVALID;
			}
			break;
		default:
			break;
		}
		_keyCode = event.kbd.keycode;
		_keyAscii = event.kbd.ascii;
		if (!keepsLastKey)
			_lastKey = event.kbd.keycode;
		break;
	}
	case Common::EVENT_KEYUP: {
		const int bits = directionKeyBits(event.kbd.keycode);
		bool keepsLastKey = bits != 0;
		_keyDirection &= ~bits;
		if (_vm->isFloppy() && (event.kbd.keycode == Common::KEYCODE_SPACE || isModifierKey(event.kbd.keycode))) {
			keepsLastKey = true;
			if (event.kbd.keycode == Common::KEYCODE_SPACE)
				_spaceDown = false;
		}
		_keyCode = Common::KEYCODE_INVALID;
		if (!keepsLastKey)
			_lastKey = Common::KEYCODE_INVALID;
		break;
	}
	default:
		handleMouseEvent(event);
		break;
	}
}

void Input::handleMouseEvent(Common::Event &event) {
	if (!_vm->isFloppy()) {
		// Handle mouse-related events only in the CD version
		switch (event.type) {
		case Common::EVENT_MOUSEMOVE:
			_mouseX = event.mouse.x;
			_mouseY = event.mouse.y;
			break;
		case Common::EVENT_LBUTTONDOWN:
			_leftButton = true;
			break;
		case Common::EVENT_LBUTTONUP:
			_leftButton = false;
			break;
		case Common::EVENT_RBUTTONDOWN:
			_rightButton = true;
			break;
		case Common::EVENT_RBUTTONUP:
			_rightButton = false;
			break;
		default:
			break;
		}
	}
}

void Input::waitForKeys() {
	while ((_keyCode != Common::KEYCODE_INVALID || _keyDirection != 0 || _spaceDown || _leftButton || _rightButton) && !_vm->shouldQuit()) {
		handleEvents();
		_vm->delayMillis(20);
	}
}

void Input::waitForButtonRelease() {
	// Floppy: until Enter and space, the keys that act as the button, are released
	while ((_lastKey == Common::KEYCODE_RETURN || _spaceDown) && !_vm->shouldQuit()) {
		handleEvents();
		_vm->delayMillis(20);
	}
}

void Input::waitForLastKeyRelease() {
	// Direction keys and space never become the last key, so only the other keys are waited for
	while (_lastKey != Common::KEYCODE_INVALID && !_vm->shouldQuit()) {
		handleEvents();
		_vm->delayMillis(20);
	}
}

void Input::waitForKeyPress() {
	const bool wasBlocked = _vm->_saveBlocked;
	_vm->_saveBlocked = true;
	waitForKeys();
	while (_keyCode == Common::KEYCODE_INVALID && _keyDirection == 0 && !_spaceDown && !_leftButton && !_rightButton && !_vm->shouldQuit()) {
		handleEvents();
		_vm->delayMillis(20);
	}
	_vm->_saveBlocked = wasBlocked;
}

bool Input::isButtonPressed() {
	if (_vm->isFloppy())
		return _lastKey == Common::KEYCODE_RETURN || (_spaceDown && !isCurrentArrowKeyDirectionBlocked() && !_vm->_dialog->isRunning());
	// On the CD, Return counts if the in-game key handling took it, even when the key has been released since
	return _returnLatched || _leftButton || _rightButton;
}

int Input::getWalkDirection() {
	if (isCurrentArrowKeyDirectionBlocked() || _vm->_dialog->isRunning())
		return 0;
	return arrowDirectionToWalkDirection(_arrowDirection);
}

void Input::updateArrowDirection() {
	static const byte kCursorDirectionToKeyDirections[] = {
		0, 1, 8, 2, 4
	};
	_arrowDirection = _keyDirection;
	if (!_vm->isFloppy() && !_vm->_dialog->isRunning() && !_vm->_talkText->isActive() && _blockedInput != 0x0F) {
		const int keyWalkDirection = arrowDirectionToWalkDirection(_arrowDirection);
		if (!_mouseWalking && keyWalkDirection == 0) {
			Actor *mainActor = _vm->_actors->getActor(0);
			_mouseCursorDirection = mouseCalcCursorDirection(mainActor->_x, mainActor->_y - 14, _mouseX, _mouseY);
		} else if (keyWalkDirection != 0) {
			_mouseCursorDirection = keyWalkDirection;
		}
		_mouseWalking = _leftButton;
		if (_mouseWalking && _mouseCursorDirection >= 1 && _mouseCursorDirection <= 4) {
			_arrowDirection = kCursorDirectionToKeyDirections[_mouseCursorDirection];
		}
	}
}

} // End of namespace Comet
