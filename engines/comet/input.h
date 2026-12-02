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

#ifndef COMET_INPUT_H
#define COMET_INPUT_H

#include "comet/console.h"
#include "common/events.h"
#include "common/serializer.h"

namespace Comet {

class CometEngine;

class Input {
public:
	Input(CometEngine *vm);
	~Input();
	void handleEvents();
	void handleEvent(Common::Event &event);
	void handleMouseEvent(Common::Event &event);
	void waitForKeys();
	void waitForLastKeyRelease();
	void waitForButtonRelease();
	void waitForKeyPress();
	void updateArrowDirection();
	void blockInput(int flagIndex);
	void unblockInput();
	bool leftButton() const;
	bool rightButton() const;
	Common::KeyCode getKeyCode() const { return _keyCode; }
	Common::KeyCode getLastKey() const { return _lastKey; }
	// Developer shortcuts (Ctrl + ] / [ for the next / previous scene, Ctrl + . / , for the next / previous chapter): 1 to 4, taken once
	int takeDebugAction() { int a = _debugAction; _debugAction = 0; return a; }
	int getKeyDirection() const { return _keyDirection; }
	bool isCursorDirection(int flag) const { return (_arrowDirection & flag) != 0;}
	int getBlockedInput() const { return _blockedInput; }
	void setBlockedInput(int value) { _blockedInput = value; }
	int getMouseX() const { return _mouseX; }
	int getMouseY() const { return _mouseY; }
	void clearKeyDirection() { _keyDirection = 0; }
	void clearKeyCode() { _keyCode = Common::KEYCODE_INVALID; }
	int getMouseCursorDirection() const { return _mouseCursorDirection; }
	bool isCurrentArrowKeyDirectionBlocked() const { return (_blockedInput & _arrowDirection) != 0; }
	bool isButtonPressed();
	void dispatchReturnKey() { _returnDispatched = true; }
	void latchDispatchedKey() { _returnLatched = _returnDispatched; _returnDispatched = false; }
	int getWalkDirection();
	void sync(Common::Serializer &s);
public:
	int16 _arrowDirection;
	int16 _scriptKeybFlag;
	uint8 getFastMode() const { return _fastMode; }
protected:
	CometEngine *_vm;
	Common::KeyCode _keyCode;
	Common::KeyCode _lastKey;
	bool _spaceDown;
	bool _returnDispatched, _returnLatched;
	int _debugAction;
	char _keyAscii;
	int _keyDirection;
	int _mouseX, _mouseY;
	bool _leftButton, _rightButton;
	byte _blockedInput;
	bool _mouseWalking;
	int _mouseCursorDirection;
	int mouseCalcCursorDirection(int fromX, int fromY, int toX, int toY);
	int arrowDirectionToWalkDirection(int arrowDirection);
	int directionKeyBits(Common::KeyCode code) const;
	bool isModifierKey(Common::KeyCode code) const;
	byte _fastMode;
};

} // End of namespace Comet

#endif
