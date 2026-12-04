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

// A utility that checks for inputs, but only after detecting no inputs for at least one frame.
//
// This can be useful to avoid accidental key press detection when transitioning between screens,
// especially with unclear/indeterminant update order issues.
//
// An example use case: A video is playing and the user presses ESC to skip it.
// The video end callback shows another screen, which also checks for ESC input as a shortcut to "continue" or similar.
// The other screen updates on the same frame, captures/uses the same ESC input, and accidentally skips the entire screen immediately.
//
// This class says "if the button was pressed, but only after detecting no input for at least one frame."
//
#ifndef GK3_ENGINE_INPUT_WAITFORNOINPUT_H
#define GK3_ENGINE_INPUT_WAITFORNOINPUT_H

#include "gk3/Engine/Input/InputManager.h"

namespace GK3 {

class WaitForNoInput
{
public:
    void Reset()
    {
        mWaitingForNoInput = true;
    }

    bool IsAnyKeyLeadingEdge()
    {
        if(!WaitingForNoInput())
        {
            return gInputManager.IsAnyKeyLeadingEdge();
        }
        return false;
    }

    bool IsAnyMouseButtonLeadingEdge()
    {
        if(!WaitingForNoInput())
        {
            return gInputManager.IsAnyMouseButtonLeadingEdge();
        }
        return false;
    }

    bool IsKeyLeadingEdge(SDL_Scancode scancode)
    {
        if(!WaitingForNoInput())
        {
            return gInputManager.IsKeyLeadingEdge(scancode);
        }
        return false;
    }

private:
    // No input will be detected via this class until this is false.
    bool mWaitingForNoInput = true;

    bool WaitingForNoInput()
    {
        // Only set the flag to false if we detect no input for at least one frame.
        if(mWaitingForNoInput)
        {
            bool anyInput = gInputManager.IsAnyKeyPressed() || gInputManager.IsAnyMouseButtonPressed();
            if(!anyInput)
            {
                mWaitingForNoInput = false;
            }
        }
        return mWaitingForNoInput;
    }
};

} // namespace GK3

#endif
