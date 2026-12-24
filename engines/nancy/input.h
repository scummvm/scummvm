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

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef NANCY_INPUT_H
#define NANCY_INPUT_H

#include "engines/nancy/commontypes.h"

#include "common/rect.h"
#include "common/keyboard.h"

namespace Common {
class Keymap;
typedef class Array<Keymap *> KeymapArray;
}

namespace Nancy {

namespace State {
class State;
}

struct NancyInput {
	enum InputType : uint16 {
		kLeftMouseButtonDown	= 1 << 0,
		kLeftMouseButtonHeld	= 1 << 1,
		kLeftMouseButtonUp		= 1 << 2,
		kRightMouseButtonDown	= 1 << 3,
		kRightMouseButtonHeld	= 1 << 4,
		kRightMouseButtonUp		= 1 << 5,
		kMoveUp					= 1 << 6,
		kMoveDown				= 1 << 7,
		kMoveLeft				= 1 << 8,
		kMoveRight				= 1 << 9,
		kMoveFastModifier		= 1 << 10,
		kOpenMainMenu			= 1 << 11,
		kRaycastMap				= 1 << 12,
		kMouseWheelUp			= 1 << 13,
		kMouseWheelDown			= 1 << 14,

		kLeftMouseButton		= kLeftMouseButtonDown | kLeftMouseButtonHeld | kLeftMouseButtonUp,
		kRightMouseButton		= kRightMouseButtonDown | kRightMouseButtonHeld | kRightMouseButtonUp,
		kMouseWheel				= kMouseWheelUp | kMouseWheelDown
	};

	Common::Point mousePos;			// in game coordinates
	Common::Point screenMousePos;	// Nancy16: for what gets drawn at the screen's own resolution
	uint16 input;
	Common::Array<Common::KeyState> otherKbdInput;

	void eatMouseInput() { mousePos.x = -1; screenMousePos.x = -1; input &= ~(kLeftMouseButton | kRightMouseButton | kMouseWheel); }

	// Consumes just the wheel input, leaving the mouse position and buttons alone,
	// so a widget that scrolls can still keep updating its hover state
	void eatMouseWheelInput() { input &= ~kMouseWheel; }

	// Takes away the esc press, which comes both as the menu key and as a key
	void eatMainMenuKey();
};

// This class handles collecting events and translating them to a NancyInput object,
// which can then be pulled by interested classes through getInput()
class InputManager {

public:
	enum NancyAction {
		kNancyActionMoveUp,
		kNancyActionMoveDown,
		kNancyActionMoveLeft,
		kNancyActionMoveRight,
		kNancyActionMoveFast,
		kNancyActionLeftClick,
		kNancyActionRightClick,
		kNancyActionOpenMainMenu,
		kNancyActionShowRaycastMap
	};

	InputManager() :
		_inputs(0),
		_mouseEnabled(true),
		_isEscEaten(false),
		_inputBeginState(NancyState::kNone) {}

	void processEvents();

	NancyInput getInput() const;

	// Whether a key that isn't bound to an action is held down. Nancy32's scripts
	// ask for it, and the logos of The Vampire Diaries and Nancy1-18 for their
	// developer keys.
	bool isKeyHeld(Common::KeyCode key) const;
	void forceCleanInput();
	// Takes away an esc press that skipped something, so nothing else sees it,
	// in this frame or later ones, until the key gets pressed again
	void eatMainMenuKey();
	void setMouseInputEnabled(bool enabled) { _mouseEnabled = enabled; }
	void setKeymapEnabled(Common::String keymapName, bool enabled);
	void setVKEnabled(bool enabled);

	static void initKeymaps(Common::KeymapArray &keymaps, const char *target);

	static const char *_mazeKeymapID;

private:
	uint16 _inputs;
	Common::Array<Common::KeyState> _otherKbdInput;
	Common::Array<Common::KeyCode> _heldKeys;
	bool _mouseEnabled;
	bool _isEscEaten;
	NancyState::NancyState _inputBeginState;
};

} // End of namespace Nancy

#endif // NANCY_INPUT_H
