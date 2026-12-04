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

#include <SDL.h>

#include "Vector2.h"

namespace GK3 {

class TextInput;

class InputManager
{
public:
    enum class MouseButton
    {
        Left = 1,
        Middle,
        Right
    };

    ~InputManager();

    void Init();
    void Update();

    // Keyboard
    bool IsKeyLeadingEdge(SDL_Scancode scancode);
    bool IsKeyPressed(SDL_Scancode scancode) { return mCurrKeyboardState[scancode] == 1; }
    bool IsKeyTrailingEdge(SDL_Scancode scancode);

    bool IsAnyKeyLeadingEdge();
    bool IsAnyKeyPressed();

    // Mouse
    bool IsMouseButtonLeadingEdge(MouseButton button) const;
    bool IsMouseButtonPressed(MouseButton button) const { return (mMouseButtonState & SDL_BUTTON(static_cast<int>(button))); }
    bool IsMouseButtonTrailingEdge(MouseButton button) const;

    bool IsAnyMouseButtonLeadingEdge() const;
    bool IsAnyMouseButtonPressed() const;

    Vector2 GetMousePosition() { return mMousePosition; }
    Vector2 GetMouseDelta() { return mMousePositionDelta; }

    void OnMouseWheelScroll(const Vector2& scroll) { mMouseWheelScrollDelta = scroll; }
    const Vector2& GetMouseWheelScrollDelta() const { return mMouseWheelScrollDelta; }

    void LockMouse();
    void UnlockMouse();
    bool IsMouseLocked() const { return mMouseLocked || mWantMouseLocked; }

    // Text Input
    void StartTextInput(TextInput* textInput);
    void StopTextInput();
    bool IsTextInput() const { return mTextInput != nullptr; }
    TextInput* GetTextInput() { return mTextInput; }

private:
    // KEYBOARD
    // Number of keys on the keyboard.
    int mNumKeys = 0;

    // Pointer to keyboard state reported by SDL.
    // SDL owns this memory, and it's updated automatically when SDL_PumpEvents is called.
    const uint8_t* mKeyboardState = nullptr;

    // A byte array where each byte indicates if a key is up or down.
    // Current and previous states, so we can check for up or down moments.
    const uint8_t* mCurrKeyboardState = nullptr;
    uint8_t* mPrevKeyboardState = nullptr;

    // MOUSE
    // Current and previous mouse state, to detect button up and down events.
    uint32_t mMouseButtonState = 0;
    uint32_t mPrevMouseButtonState = 0;

    // The mouse's current position in window coords.
    Vector2 mMousePosition;

    // The mouse's position delta for this frame.
    Vector2 mMousePositionDelta;

    // Amount of scrolling on the mouse wheel detected this frame.
    Vector2 mMouseWheelScrollDelta;

    // Is the mouse locked?
    bool mMouseLocked = false;
    bool mWantMouseLocked = false;
    Vector2 mLockedMousePosition;

    // TEXT INPUT
    TextInput* mTextInput = nullptr;
};

extern InputManager gInputManager;

inline bool InputManager::IsKeyLeadingEdge(SDL_Scancode scancode)
{
    return mCurrKeyboardState[scancode] == 1 && mPrevKeyboardState[scancode] == 0;
}

inline bool InputManager::IsKeyTrailingEdge(SDL_Scancode scancode)
{
    return mCurrKeyboardState[scancode] == 0 && mPrevKeyboardState[scancode] == 1;
}

inline bool InputManager::IsAnyKeyLeadingEdge()
{
    //TODO: Any faster way to do this?
    for(int i = 0; i < mNumKeys; ++i)
    {
        if(mCurrKeyboardState[i] == 1 && mPrevKeyboardState[i] == 0) { return true; }
    }
    return false;
}

inline bool InputManager::IsAnyKeyPressed()
{
    //TODO: Any faster way to do this?
    for(int i = 0; i < mNumKeys; ++i)
    {
        if(mCurrKeyboardState[i] != 0) { return true; }
    }
    return false;
}

inline bool InputManager::IsMouseButtonLeadingEdge(MouseButton button) const
{
    bool pressedThisFrame = (mMouseButtonState & SDL_BUTTON(static_cast<int>(button)));
    bool pressedLastFrame = (mPrevMouseButtonState & SDL_BUTTON(static_cast<int>(button)));
    return pressedThisFrame && !pressedLastFrame;
}

inline bool InputManager::IsMouseButtonTrailingEdge(MouseButton button) const
{
    bool pressedThisFrame = (mMouseButtonState & SDL_BUTTON(static_cast<int>(button)));
    bool pressedLastFrame = (mPrevMouseButtonState & SDL_BUTTON(static_cast<int>(button)));
    return !pressedThisFrame && pressedLastFrame;
}

inline bool InputManager::IsAnyMouseButtonLeadingEdge() const
{
    return IsMouseButtonLeadingEdge(MouseButton::Left) ||
        IsMouseButtonLeadingEdge(MouseButton::Right) ||
        IsMouseButtonLeadingEdge(MouseButton::Middle);
}

inline bool InputManager::IsAnyMouseButtonPressed() const
{
    return IsMouseButtonPressed(MouseButton::Left) ||
        IsMouseButtonPressed(MouseButton::Right) ||
        IsMouseButtonPressed(MouseButton::Middle);
}

} // namespace GK3

#endif
