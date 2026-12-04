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

// The "main menu" seen when you activate the tools system.
// Shows the menu bar and enables access to other tools.
//
#ifndef GK3_ENGINE_TOOLS_MAINMENUTOOL_H
#define GK3_ENGINE_TOOLS_MAINMENUTOOL_H

namespace GK3 {

class MainMenuTool
{
public:
    // Flags for whether any windows/tools are active.
    // These are here so they can be easily toggled by the main menu.
    // And they're public so they can easily be passed around the tool system.
    bool hierarchyToolActive = false;
    bool assetsToolActive = false;
    bool settingsToolActive = false;
    bool raycastToolActive = false;

    void Render();
};

} // namespace GK3

#endif
