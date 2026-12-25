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

// Helper for the game's window.
//
// In the ScummVM port, ScummVM owns the actual window and the GL context.
// This just wraps the bits of window state the game cares about (size, fullscreen).
//
// The 3D scene renders at the real size of the window: the engine opts in to
// kSupportsArbitraryResolutions, so ScummVM's OpenGL backend sizes the game
// surface to the window and sends EVENT_SCREEN_CHANGED whenever it changes.
//
#ifndef GK3_ENGINE_RENDERING_WINDOW_H
#define GK3_ENGINE_RENDERING_WINDOW_H

#include "common/error.h"

#include "gk3/Engine/Primitives/Rect.h"
#include "math/vector2d.h"

namespace GK3 {

namespace Window {
struct Resolution {
	uint32_t width = 0;
	uint32_t height = 0;
};

// Checks that ScummVM's graphics backend can provide an OpenGL context with shaders at all.
// Cheap, and meant to be called first, so a backend without OpenGL fails before any game data is loaded.
Common::Error CheckSupport();

// Creates the 3D-capable game surface (via initGraphics3d) at the preferred resolution.
// Must be called before any GL call. Returns an error if the context ScummVM provides (desktop OpenGL or OpenGL ES) can't run shaders.
Common::Error Create();

// Fullscreen state is owned by ScummVM (OSystem::kFeatureFullscreenMode).
bool IsFullscreen();

// Resolution & Size
// The resolution is the size of the window's drawable area, which is controlled by the user/ScummVM.
const Resolution &GetResolution();

inline uint32_t GetWidth() { return GetResolution().width; }
inline uint32_t GetHeight() { return GetResolution().height; }
inline Math::Vector2d GetSize() { return Math::Vector2d(static_cast<float>(GetWidth()), static_cast<float>(GetHeight())); }
inline Rect GetRect() { return Rect(0, 0, static_cast<float>(GetWidth()), static_cast<float>(GetHeight())); }

// Call when ScummVM reports Common::EVENT_SCREEN_CHANGED (window resized, fullscreen toggled, etc).
// Re-reads the window size and updates the renderer to match.
void OnScreenChanged();
}; // namespace Window

} // namespace GK3

#endif
