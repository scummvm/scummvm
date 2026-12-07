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
#include "common/keyboard.h"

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
	KEYBIND_RETINN_CTRL_M,

	KEYBIND_FORWARD,
	KEYBIND_BACKWARD,
	KEYBIND_TURN_LEFT,
	KEYBIND_TURN_RIGHT,
	KEYBIND_BASH,
	KEYBIND_CONTROLS,
	KEYBIND_DISMISS,
	KEYBIND_EXCHANGE,
	KEYBIND_MAP,
	KEYBIND_COMMANDS,
	KEYBIND_PROTECT,
	KEYBIND_QUICKREF,
	KEYBIND_REST,
	KEYBIND_SEARCH,
	KEYBIND_UNLOCK,
	KEYBIND_QUIT,
	KEYBIND_VIEW_CHAR1,
	KEYBIND_VIEW_CHAR2,
	KEYBIND_VIEW_CHAR3,
	KEYBIND_VIEW_CHAR4,
	KEYBIND_VIEW_CHAR5,
	KEYBIND_VIEW_CHAR6,
	KEYBIND_VIEW_CHAR7,
	KEYBIND_VIEW_CHAR8,
	KEYBIND_ATTACK,
	KEYBIND_FIGHT,
	KEYBIND_SHOOT,
	KEYBIND_CAST,
	KEYBIND_USE,
	KEYBIND_BLOCK,
	KEYBIND_RUN,
	KEYBIND_VIEW,
	KEYBIND_DELAY,
	KEYBIND_QUICK_COMBAT,
	KEYBIND_BRIBE,
	KEYBIND_HIDE,
	KEYBIND_OTHER_CHAR
};

enum KeybindingMode {
	KBMODE_NONE,
	KBMODE_MENUS,
	KBMODE_MENU2,
	KBMODE_MENU2_RETINN,
	KBMODE_PLAY,
	KBMODE_COMBAT,
	KBMODE_ENCOUNTER
};

class MetaEngine {
public:
	static Common::KeymapArray initKeymaps();
	static void setKeybindingMode(KeybindingMode mode);
	static KeybindingMode getKeybindingMode();

	static Common::KeyState getActionKeyState(KeybindingAction action);
	static int getActionNativeKey(KeybindingAction action);
};

class KeybindingModeScope {
private:
	KeybindingMode _previous;
public:
	KeybindingModeScope(KeybindingMode mode) : _previous(MetaEngine::getKeybindingMode()) {
		MetaEngine::setKeybindingMode(mode);
	}
	~KeybindingModeScope() {
		MetaEngine::setKeybindingMode(_previous);
	}
};

} // namespace MM2
} // namespace MM

#endif
