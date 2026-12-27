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

#ifndef SCOOBY_INPUT_CONTROLLER_INPUT_H
#define SCOOBY_INPUT_CONTROLLER_INPUT_H

#include "common/keyboard.h"
#include "scooby/input/controller_buttons.h"
#include "scooby/input/mouse.h"
#include "scooby/runtime/runtime_state.h"

namespace Scooby {

class ControllerInput {
public:
	// Binds the process input owner to the active-low input state.
	ControllerInput()
		: _backButton(ControllerButtons::A) {
	}

	// Selects the original controller action produced by Escape or
	// Backspace for the current screen. Ordinary play uses A; screens with
	// a different recovered exit restore this value when they leave.
	ControllerButtons _backButton;

	void pollControllers(RuntimeState &state, InputScreen screen);

	bool isIntroSkipPressed();

	// Managed-only mouse support (mouse.h).
	MouseInput &mouse() { return _mouse; }

private:
	// Samples the backend-neutral player controls from keyboard, mouse
	// buttons, and gamepad zero.
	Scooby::ControllerButtons getControllerButtons(Scooby::ControllerButtons backButton);

	// Drains all pending host events, applying key presses and releases to _buttons. Escape sets
	// backButton only when mapEscapeToBackButton is true. Returns whether an Escape press was seen.
	bool processEvents(Scooby::ControllerButtons backButton, bool mapEscapeToBackButton);

	static Scooby::ControllerButtons keyToButton(Common::KeyCode keycode);
	static Scooby::ControllerButtons mappedActionEventToButton(uint16 action);

	ControllerButtons _buttons = ControllerButtons::None;
	// The controller button the currently held Escape key is mapped to, or None.
	ControllerButtons _escapeButton = ControllerButtons::None;
	// Managed-only mouse support (mouse.h).
	MouseInput _mouse;
};
} // namespace Scooby

#endif // SCOOBY_INPUT_CONTROLLER_INPUT_H
