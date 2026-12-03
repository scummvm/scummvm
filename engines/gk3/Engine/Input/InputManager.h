/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// Central spot that allows other systems to query for input events.
// Includes mouse, keyboard, gamepads, etc.
//
#ifndef GK3_ENGINE_INPUT_INPUTMANAGER_H
#define GK3_ENGINE_INPUT_INPUTMANAGER_H

#include "common/events.h"
#include "common/keyboard.h"

#include "gk3/Engine/Input/InputActions.h"
#include "math/vector2d.h"

namespace GK3 {

class TextInput;

class InputManager {
public:
	enum class MouseButton {
		Left = 1,
		Middle,
		Right
	};

	~InputManager();

	void Init();

	// Releases the mouse if it is locked. Must be called while ScummVM's system is still available.
	void Shutdown();
	void Update();

	// Feeds a ScummVM event into the live input state. Call for every polled event before Update().
	// Raw key events set the state of that key. Keymapper action events (EVENT_CUSTOM_ENGINE_ACTION_START/END)
	// set the state of the key game code checks for that action (see InputActions.h).
	void OnEvent(const Common::Event &event);

	// Selects which keyboard keymap is active: exactly one of Game/Title/Timeblock (default Game).
	// A screen that has its own actions (title, timeblock) calls this with its context when it appears,
	// and with KeymapContext::Game when it goes away. Held actions are released when the context changes.
	// While a text field has focus no context keymap is enabled; the selected context is restored afterwards.
	void SetKeymapContext(KeymapContext context);
	KeymapContext GetKeymapContext() const { return mKeymapContext; }

	// Forgets all held keys, buttons, and actions. Call when the engine was away from the event stream
	// (e.g. a ScummVM dialog was open), so no key is left "held" after its release was never seen.
	void ReleaseAll();

	// Keyboard
	bool IsKeyLeadingEdge(Common::KeyCode key);
	bool IsKeyPressed(Common::KeyCode key) { return key >= 0 && key < kNumKeys && mCurrKeyboardState[key] == 1; }
	bool IsKeyTrailingEdge(Common::KeyCode key);

	bool IsAnyKeyLeadingEdge();
	bool IsAnyKeyPressed();

	// Mouse
	bool IsMouseButtonLeadingEdge(MouseButton button) const;
	bool IsMouseButtonPressed(MouseButton button) const { return (mMouseButtonState & (1u << static_cast<int>(button))); }
	bool IsMouseButtonTrailingEdge(MouseButton button) const;

	bool IsAnyMouseButtonLeadingEdge() const;
	bool IsAnyMouseButtonPressed() const;

	Math::Vector2d GetMousePosition() { return mMousePosition; }
	Math::Vector2d GetMouseDelta() { return mMousePositionDelta; }

	const Math::Vector2d &GetMouseWheelScrollDelta() const { return mMouseWheelScrollDelta; }

	void LockMouse();
	void UnlockMouse();
	bool IsMouseLocked() const { return mMouseLocked || mWantMouseLocked; }

	// Text Input
	void StartTextInput(TextInput *textInput);
	void StopTextInput();
	bool IsTextInput() const { return mTextInput != nullptr; }
	TextInput *GetTextInput() { return mTextInput; }

private:
	// Gives the mouse back to ScummVM right now (not at the end of the frame).
	void UnlockMouseNow();

	void OnMouseButtonEvent(MouseButton button, bool down);
	void OnActionEvent(int action, bool down);
	void ReleaseActions();
	void ApplyKeymapState();

	// KEYBOARD
	// Number of keys tracked (indexed by Common::KeyCode).
	static constexpr int kNumKeys = Common::KEYCODE_LAST;

	// Live key state, updated by events as they arrive.
	uint8_t mKeyboardState[kNumKeys] = {0};

	// Actions currently held, as reported by the keymapper. An action drives the key game code checks for it,
	// and several actions can drive the same key, so action state is tracked separately.
	uint8_t mActionState[kActionCount] = {0};

	// Keys pressed since the last Update.
	// Events arrive between frames, so a key can be pressed and released before the next Update.
	// Latching the press makes such a key count as down for one frame (and up the next), so it isn't missed.
	uint8_t mKeyPressLatch[kNumKeys] = {0};

	// This frame's key state: live state plus latched presses.
	uint8_t mFrameKeyboardState[kNumKeys] = {0};

	// Current and previous per-frame key states, so we can check for up or down moments.
	// mCurrKeyboardState points at either this frame's state or the (frozen) previous state.
	const uint8_t *mCurrKeyboardState = mFrameKeyboardState;
	uint8_t mPrevKeyboardState[kNumKeys] = {0};

	// MOUSE
	// Current and previous mouse state, to detect button up and down events.
	uint32_t mMouseButtonState = 0;

	// Live button state, updated by events as they arrive.
	uint32_t mLiveMouseButtonState = 0;

	// Buttons pressed since the last Update, so a quick click between two frames isn't missed (see mKeyPressLatch).
	uint32_t mMouseButtonPressLatch = 0;
	uint32_t mPrevMouseButtonState = 0;

	// The mouse's current position in window coords.
	Math::Vector2d mMousePosition;

	// The mouse's position delta for this frame.
	Math::Vector2d mMousePositionDelta;

	// Relative motion and wheel scrolling accumulated from events since last Update.
	Math::Vector2d mPendingMouseDelta;
	Math::Vector2d mPendingWheelScroll;

	// Amount of scrolling on the mouse wheel detected this frame.
	Math::Vector2d mMouseWheelScrollDelta;

	// Is the mouse locked?
	bool mMouseLocked = false;
	bool mWantMouseLocked = false;
	Math::Vector2d mLockedMousePosition;

	// TEXT INPUT
	TextInput *mTextInput = nullptr;

	// Which context keymap is active when no text field has focus.
	KeymapContext mKeymapContext = KeymapContext::Game;
};

extern InputManager *gInputManager;

inline bool InputManager::IsKeyLeadingEdge(Common::KeyCode key) {
	return key >= 0 && key < kNumKeys && mCurrKeyboardState[key] == 1 && mPrevKeyboardState[key] == 0;
}

inline bool InputManager::IsKeyTrailingEdge(Common::KeyCode key) {
	return key >= 0 && key < kNumKeys && mCurrKeyboardState[key] == 0 && mPrevKeyboardState[key] == 1;
}

inline bool InputManager::IsAnyKeyLeadingEdge() {
	// TODO: Any faster way to do this?
	for (int i = 0; i < kNumKeys; ++i) {
		if (mCurrKeyboardState[i] == 1 && mPrevKeyboardState[i] == 0) {
			return true;
		}
	}
	return false;
}

inline bool InputManager::IsAnyKeyPressed() {
	// TODO: Any faster way to do this?
	for (int i = 0; i < kNumKeys; ++i) {
		if (mCurrKeyboardState[i] != 0) {
			return true;
		}
	}
	return false;
}

inline bool InputManager::IsMouseButtonLeadingEdge(MouseButton button) const {
	bool pressedThisFrame = (mMouseButtonState & (1u << static_cast<int>(button)));
	bool pressedLastFrame = (mPrevMouseButtonState & (1u << static_cast<int>(button)));
	return pressedThisFrame && !pressedLastFrame;
}

inline bool InputManager::IsMouseButtonTrailingEdge(MouseButton button) const {
	bool pressedThisFrame = (mMouseButtonState & (1u << static_cast<int>(button)));
	bool pressedLastFrame = (mPrevMouseButtonState & (1u << static_cast<int>(button)));
	return !pressedThisFrame && pressedLastFrame;
}

inline bool InputManager::IsAnyMouseButtonLeadingEdge() const {
	return IsMouseButtonLeadingEdge(MouseButton::Left) ||
		   IsMouseButtonLeadingEdge(MouseButton::Right) ||
		   IsMouseButtonLeadingEdge(MouseButton::Middle);
}

inline bool InputManager::IsAnyMouseButtonPressed() const {
	return IsMouseButtonPressed(MouseButton::Left) ||
		   IsMouseButtonPressed(MouseButton::Right) ||
		   IsMouseButtonPressed(MouseButton::Middle);
}

} // namespace GK3

#endif
