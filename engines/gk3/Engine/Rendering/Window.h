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

// Cross-platform helper for creating and manipulating the window.
//
// The window is rendering-adjacent, but it is usually just an OS construct
// upon which the rendering surface is placed. Better to keep it separated.
//
#ifndef GK3_ENGINE_RENDERING_WINDOW_H
#define GK3_ENGINE_RENDERING_WINDOW_H

#include <cstdint>
#include <vector>

#include <SDL.h>

#include "gk3/Engine/Primitives/Rect.h"
#include "Vector2.h"

namespace GK3 {

namespace Window
{
    struct Resolution
    {
        uint32_t width = 0;
        uint32_t height = 0;
    };

    enum class Mode
    {
        Windowed,               // Game is in a floating window on the desktop.
        FullscreenExclusive,    // Game is fullscreen, in exclusive mode.
        FullscreenDesktop       // Game is fullscreen, but just as a window at the desired fullscreen size.
    };

    void Create(const char* title);
    void Create(const char* title, int x, int y, int w, int h, Uint32 flags);
    void Destroy();

    SDL_Window* Get();

    // Fullscreen/Windowed
    void SetFullscreen(bool fullscreen);
    bool IsFullscreen();
    void ToggleFullscreen();
    Mode GetFullscreenMode();

    // Resolution & Size
    const std::vector<Resolution>& GetResolutions();
    const Resolution& GetResolution();
    void SetResolution(const Resolution& resolution);

    inline uint32_t GetWidth() { return GetResolution().width; }
    inline uint32_t GetHeight() { return GetResolution().height; }
    inline Vector2 GetSize() { return Vector2(static_cast<float>(GetWidth()), static_cast<float>(GetHeight())); }
    inline Rect GetRect() { return Rect(0, 0, static_cast<float>(GetWidth()), static_cast<float>(GetHeight())); }

    // Position
    Vector2 GetPosition();
    void SetPosition(int x, int y);
    void OnPositionChanged();

    // Title
    void SetTitle(const char* title);
    const char* GetTitle();
};

} // namespace GK3

#endif
