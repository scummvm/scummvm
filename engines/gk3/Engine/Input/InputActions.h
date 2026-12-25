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

// The keyboard functions of the game, as ScummVM keymapper actions.
//
// Game code asks the InputManager about keys (IsKeyPressed(KEYCODE_w), ...). Each action here stands for the key
// the game code checks for that function: when the keymapper fires the action, the InputManager treats that key as
// pressed. With default bindings the physical key and the game's key are the same; a rebound action keeps working.
//
#ifndef GK3_ENGINE_INPUT_INPUTACTIONS_H
#define GK3_ENGINE_INPUT_INPUTACTIONS_H

#include "common/keyboard.h"

namespace GK3 {

// Keyboard actions are split into one keymap per context, so the same key can have a different
// function on different screens without showing up as a conflict in the keymapper dialog.
// Exactly one context keymap is enabled at a time (and none while a text field has focus, so typing gets raw keys).
// Keys of a disabled context still arrive as raw key events, so screens can keep checking keys that
// have no action in their context (e.g. ESC on the title screen).
enum class KeymapContext {
	Game,      // In-game: camera, movement, inventory, pause, skip, confirm, quick save/load.
	Title,     // Title screen.
	Timeblock, // Timeblock screen.
	Count
};

// Id of the keymap for a context ("gk3-game", "gk3-title", "gk3-timeblock").
const char *GetKeymapContextId(KeymapContext context);

// Untranslated name of the keymap for a context.
const char *GetKeymapContextName(KeymapContext context);

// Id of the keymap with the mouse buttons. Stays enabled at all times.
static const char *const kMouseKeymapId = "gk3-mouse";

// The value of an action is the customType of its EVENT_CUSTOM_ENGINE_ACTION_START/END events.
enum InputAction {
	kActionMoveForward,
	kActionMoveBackward,
	kActionTurnLeft,
	kActionTurnRight,
	kActionUp,
	kActionDown,
	kActionLeft,
	kActionRight,
	kActionPanModifier,
	kActionPitchModifier,
	kActionFastModifier,
	kActionResetCamera,
	kActionInventory,
	kActionPause,
	kActionSkip,
	kActionConfirm,
	kActionQuickSave,
	kActionQuickLoad,
	kActionTimeblockContinue,
	kActionTimeblockSave,
	kActionTitleIntro,
	kActionTitlePlay,
	kActionTitleRestore,
	kActionTitleQuit,
	kActionCount
};

struct InputActionInfo {
	// The keymap (and so the screen) the action belongs to.
	KeymapContext context;

	// Id of the action in the keymapper. Unique within the keymap.
	const char *id;

	// Untranslated description; translate with _() when building the keymap.
	const char *description;

	// The key game code checks for this function.
	Common::KeyCode gameKey;

	// Default hardware inputs (keymapper ids). Unused entries are null.
	const char *defaultInputs[3];
};

// Info for an action in [0, kActionCount).
const InputActionInfo &GetInputActionInfo(int action);

} // namespace GK3

#endif
