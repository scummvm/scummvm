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

// Entry point & high-level management of engine tools.
// Currently implemented with imgui.
//
// This system is similar to "construction mode" in the original game,
// but with a more modern UI and perhaps additional tools.
//
#ifndef GK3_ENGINE_TOOLS_TOOLS_H
#define GK3_ENGINE_TOOLS_TOOLS_H

namespace GK3 {

union SDL_Event;

namespace Tools
{
    void Init();
    void Shutdown();

    void Update();
    void Render();

    void SetActive(bool active);
    bool Active();

    void ProcessEvent(const SDL_Event& event);
    bool EatingMouseInputs();
    bool EatingKeyboardInputs();

    void ShowSettings();
}

} // namespace GK3

#endif
