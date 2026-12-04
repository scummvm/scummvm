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

// A tool that displays additional game settings/options.
//
// This version of GK3 may want to expose options that weren't available in the original game.
// However, adding those options to the "real" in-game menu is difficult and would make the experience feel less like the original game.
// The purpose of this tool is to provide an easy way to expose additional options while leaving the game's UI mostly unchanged.
//
#ifndef GK3_ENGINE_TOOLS_SETTINGSTOOL_H
#define GK3_ENGINE_TOOLS_SETTINGSTOOL_H

namespace GK3 {

class SettingsTool
{
public:
    void Render(bool& toolActive);

private:

};

} // namespace GK3

#endif
