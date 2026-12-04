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

#include "gk3/Engine/Input/InputManager.h"

#include "common/system.h"
#include "backends/keymapper/keymap.h"
#include "backends/keymapper/keymapper.h"
#include "graphics/cursorman.h"

#include "gk3/Engine/Tools/Tools.h"
#include "gk3/Engine/Rendering/Window.h"

namespace GK3 {

InputManager *gInputManager = nullptr;

InputManager::~InputManager() {
}

void InputManager::Shutdown() {
	// ScummVM (and the launcher after this engine ends) must not be left with a locked, hidden mouse.
	mWantMouseLocked = false;
	if (mMouseLocked) {
		UnlockMouseNow();
	}
}

void InputManager::Init() {
	// Key state arrays are statically sized and zero-initialized.
	// Keymaps start out all enabled, so enable only the default context.
	ApplyKeymapState();
}

void InputManager::OnEvent(const Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_KEYDOWN:
	case Common::EVENT_KEYUP: {
		int key = event.kbd.keycode;
		if (key > 0 && key < kNumKeys) {
			bool down = (event.type == Common::EVENT_KEYDOWN);
			mKeyboardState[key] = down ? 1 : 0;
			if (down) {
				mKeyPressLatch[key] = 1;
			}
		}
		break;
	}

	case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
		OnActionEvent(event.customType, true);
		break;
	case Common::EVENT_CUSTOM_ENGINE_ACTION_END:
		OnActionEvent(event.customType, false);
		break;

	case Common::EVENT_LBUTTONDOWN:
		OnMouseButtonEvent(MouseButton::Left, true);
		break;
	case Common::EVENT_LBUTTONUP:
		OnMouseButtonEvent(MouseButton::Left, false);
		break;
	case Common::EVENT_MBUTTONDOWN:
		OnMouseButtonEvent(MouseButton::Middle, true);
		break;
	case Common::EVENT_MBUTTONUP:
		OnMouseButtonEvent(MouseButton::Middle, false);
		break;
	case Common::EVENT_RBUTTONDOWN:
		OnMouseButtonEvent(MouseButton::Right, true);
		break;
	case Common::EVENT_RBUTTONUP:
		OnMouseButtonEvent(MouseButton::Right, false);
		break;

	case Common::EVENT_MOUSEMOVE:
		// Accumulate relative motion; used while mouse is locked. +y is up for us, so negate.
		mPendingMouseDelta.setX(mPendingMouseDelta.getX() + static_cast<float>(event.relMouse.x));
		mPendingMouseDelta.setY(mPendingMouseDelta.getY() - static_cast<float>(event.relMouse.y));
		break;

	case Common::EVENT_WHEELUP:
		mPendingWheelScroll.setY(mPendingWheelScroll.getY() + 1.0f);
		break;
	case Common::EVENT_WHEELDOWN:
		mPendingWheelScroll.setY(mPendingWheelScroll.getY() - 1.0f);
		break;

	default:
		break;
	}
}

void InputManager::OnActionEvent(int action, bool down) {
	if (action < 0 || action >= kActionCount) {
		return;
	}
	mActionState[action] = down ? 1 : 0;

	// The action drives the key that game code checks for it.
	// That key stays down as long as any action driving it is held.
	int key = GetInputActionInfo(action).gameKey;
	if (key <= 0 || key >= kNumKeys) {
		return;
	}
	if (down) {
		mKeyboardState[key] = 1;
		mKeyPressLatch[key] = 1;
	} else {
		bool stillHeld = false;
		for (int i = 0; i < kActionCount; ++i) {
			if (mActionState[i] != 0 && GetInputActionInfo(i).gameKey == key) {
				stillHeld = true;
				break;
			}
		}
		mKeyboardState[key] = stillHeld ? 1 : 0;
	}
}

void InputManager::ReleaseActions() {
	for (int i = 0; i < kActionCount; ++i) {
		if (mActionState[i] != 0) {
			mActionState[i] = 0;
			int key = GetInputActionInfo(i).gameKey;
			if (key > 0 && key < kNumKeys) {
				mKeyboardState[key] = 0;
			}
		}
	}
}

void InputManager::ReleaseAll() {
	memset(mKeyboardState, 0, kNumKeys);
	memset(mActionState, 0, kActionCount);
	mLiveMouseButtonState = 0;
}

void InputManager::OnMouseButtonEvent(MouseButton button, bool down) {
	uint32_t bit = (1u << static_cast<int>(button));
	if (down) {
		mLiveMouseButtonState |= bit;
		mMouseButtonPressLatch |= bit;
	} else {
		mLiveMouseButtonState &= ~bit;
	}
}

void InputManager::Update() {
	// Copy previous keyboard state each frame.
	// Don't do this if a tool has keyboard focus so the game ignores inputs during that time.
	bool eatingKeyboard = Tools::EatingKeyboardInputs();
	if (!eatingKeyboard) {
		// If a tool had keyboard focus, the current state still is the previous state (see below), so there's nothing to copy.
		if (mCurrKeyboardState != mPrevKeyboardState) {
			memcpy(mPrevKeyboardState, mCurrKeyboardState, kNumKeys);
		}
		for (int i = 0; i < kNumKeys; ++i) {
			mFrameKeyboardState[i] = mKeyboardState[i] | mKeyPressLatch[i];
		}
	}
	memset(mKeyPressLatch, 0, kNumKeys);

	// Point current keyboard state to either prev state or this frame's state.
	// If the tool is eating inputs, we just "reuse" prev keyboard state until the tool is done.
	mCurrKeyboardState = (eatingKeyboard ? mPrevKeyboardState : mFrameKeyboardState);

	// Copy previous mouse state each frame.
	mPrevMouseButtonState = mMouseButtonState;

	// Wheel scroll accumulated from events is this frame's scroll.
	mMouseWheelScrollDelta = mPendingWheelScroll;
	mPendingWheelScroll = Math::Vector2d();

	// Update mouse state. This differs base on whether a tool is using mouse inputs.
	if (!Tools::EatingMouseInputs()) {
		mMouseButtonState = mLiveMouseButtonState | mMouseButtonPressLatch;

		// When mouse-locked, we only track deltas.
		if (mMouseLocked) {
			mMousePositionDelta = mPendingMouseDelta;

			// Though ScummVM may be "under the hood" moving the mouse around in locked mode,
			// we don't update our mouse position. To us, the mouse is not moving until locked mode ends.
		} else {
			Common::Point pos = g_system->getEventManager()->getMousePos();
			int mouseX = pos.x;

			// INVERT the mouse Y.
			// ScummVM returns mouse coords from top-left, but we want it from bottom-left.
			int mouseY = static_cast<int>(Window::GetHeight()) - pos.y;

			// Calculate delta from last mouse position.
			mMousePositionDelta.setX(static_cast<float>(static_cast<int>(mouseX - mMousePosition.getX())));
			mMousePositionDelta.setY(static_cast<float>(static_cast<int>(mouseY - mMousePosition.getY())));

			// After delta calc, set mouse position.
			mMousePosition.setX(static_cast<float>(mouseX));
			mMousePosition.setY(static_cast<float>(mouseY));
		}
	} else // a tool overlay is using the mouse
	{
		// Resetting all mouse state in this case seems to work fine...
		mPrevMouseButtonState = 0;
		mMouseButtonState = 0;

		mMousePosition = Math::Vector2d();
		mMousePositionDelta = Math::Vector2d();
	}
	mPendingMouseDelta = Math::Vector2d();
	mMouseButtonPressLatch = 0;

	// Handle enabling or disabling mouse lock.
	if (mWantMouseLocked && !mMouseLocked) {
		// Save position of mouse when we locked it.
		Common::Point pos = g_system->getEventManager()->getMousePos();
		mLockedMousePosition.setX(static_cast<float>(pos.x));
		mLockedMousePosition.setY(static_cast<float>(pos.y));

		// Enable relative mode.
		g_system->lockMouse(true);
		CursorMan.showMouse(false);
		mMouseLocked = true;
	} else if (!mWantMouseLocked && mMouseLocked) {
		UnlockMouseNow();
	}
}

void InputManager::UnlockMouseNow() {
	// Disable relative mode.
	g_system->lockMouse(false);
	CursorMan.showMouse(true);

	// Move mouse back to position it was locked at.
	// Ensures mouse cursor position doesn't change from when we entered mouse lock to left it.
	g_system->warpMouse(static_cast<int>(mLockedMousePosition.getX()), static_cast<int>(mLockedMousePosition.getY()));

	// No longer locked.
	mMouseLocked = false;
}

void InputManager::LockMouse() {
	mWantMouseLocked = true;
}

void InputManager::UnlockMouse() {
	mWantMouseLocked = false;
}

void InputManager::ApplyKeymapState() {
	// Exactly the keymap of the current context is enabled, and none while a text field has focus
	// (so typing and editing keys arrive as raw keys). The mouse keymap is never touched.
	Common::Keymapper *keymapper = g_system->getEventManager()->getKeymapper();
	if (keymapper != nullptr) {
		for (int i = 0; i < (int)KeymapContext::Count; ++i) {
			KeymapContext context = (KeymapContext)i;
			Common::Keymap *keymap = keymapper->getKeymap(GetKeymapContextId(context));
			if (keymap != nullptr) {
				keymap->setEnabled(mTextInput == nullptr && context == mKeymapContext);
			}
		}
	}

	// Held actions will no longer see their release as an action event, so forget them.
	ReleaseActions();
}

void InputManager::SetKeymapContext(KeymapContext context) {
	if (context == mKeymapContext) {
		return;
	}
	mKeymapContext = context;
	ApplyKeymapState();
}

void InputManager::StartTextInput(TextInput *textInput) {
	bool wasTextInput = (mTextInput != nullptr);
	mTextInput = textInput;
	if (!wasTextInput) {
		ApplyKeymapState();
	}
}

void InputManager::StopTextInput() {
	bool wasTextInput = (mTextInput != nullptr);
	mTextInput = nullptr;
	if (wasTextInput) {
		ApplyKeymapState();
	}
}

} // namespace GK3
