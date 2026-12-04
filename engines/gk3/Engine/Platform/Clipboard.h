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

// Interface for setting and getting clipboard text.
// (Originally thought this would be more difficult, but turns out SDL provides support for this whew).
//
#ifndef GK3_ENGINE_PLATFORM_CLIPBOARD_H
#define GK3_ENGINE_PLATFORM_CLIPBOARD_H

#include <SDL.h>

namespace GK3 {

namespace Clipboard
{
    inline void SetClipboardText(const char* text)
    {
        // Easy
        SDL_SetClipboardText(text);
    }

    inline const char* GetClipboardText()
    {
        // Peasy
        return SDL_GetClipboardText();
    }
}

} // namespace GK3

#endif
