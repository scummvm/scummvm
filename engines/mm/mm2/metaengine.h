/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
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

#ifndef MM_MM2_METAENGINE_H
#define MM_MM2_METAENGINE_H

#include "backends/keymapper/keymapper.h"

namespace MM {
namespace MM2 {

enum KeybindingAction {
	KEYBIND_NONE,
	KEYBIND_ESCAPE,
	KEYBIND_START_GAME,
	KEYBIND_ABOUT,
	KEYBIND_COPY_DISK,
	KEYBIND_CREATE_CHARACTER,
	KEYBIND_VIEW_CHARACTERS,
	KEYBIND_TRANSFER_CHARACTERS,
	KEYBIND_GOTO_TOWN,
	KEYBIND_ENTER,
	KEYBIND_YES,
	KEYBIND_NO,
	KEYBIND_CTRL_D,
	KEYBIND_CTRL_N,
	KEYBIND_RETINN_CTRL_M
};

enum KeybindingMode {
	KBMODE_NONE,
	KBMODE_MENUS,
	KBMODE_MENU2,
	KBMODE_MENU2_RETINN
};

class MetaEngine {
public:
	static Common::KeymapArray initKeymaps();
	static void setKeybindingMode(KeybindingMode mode);
};

} // namespace MM2
} // namespace MM

#endif
