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
// Implemented with ScummVM's imgui component (USE_IMGUI); compiles to no-ops without it.
// Tools are developer-only: they require USE_IMGUI and the "Tools" debug channel (-d Tools).
// Tool windows are drawn from an ImGuiCallbacks render callback invoked by the graphics backend on updateScreen().
//
// This system is similar to "construction mode" in the original game,
// but with a more modern UI and perhaps additional tools.
//
#ifndef GK3_ENGINE_TOOLS_TOOLS_H
#define GK3_ENGINE_TOOLS_TOOLS_H
namespace GK3 {

namespace Tools {
void Init();
void Shutdown();

// True if tools were compiled in and enabled via the "Tools" debug channel.
bool Available();

void Update();
void Render();

void SetActive(bool active);
bool Active();

bool EatingMouseInputs();
bool EatingKeyboardInputs();

void ShowSettings();

// Tools are scaled up at high resolutions so they remain legible. Hard-coded sizes in tools should be multiplied by this.
float GetScale();
} // namespace Tools

} // namespace GK3

#endif
