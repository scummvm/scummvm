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

#include "backends/keymapper/action.h"
#include "backends/keymapper/keymap.h"
#include "common/translation.h"
#include "mm/mm2/metaengine.h"
#include "mm/mm2/mm2.h"

namespace MM {
namespace MM2 {

struct KeybindingRecord {
	KeybindingAction _action;
	const char *_id;
	const char *_desc;
	const char *_key;
};

static const KeybindingRecord MENU_KEYS[] = {
	{ KEYBIND_ESCAPE, "ESCAPE", _s("Escape"), "ESCAPE" },
	// I18N: Main menu command in Might and Magic 2
	{ KEYBIND_START_GAME, "START_GAME", _s("Start game"), "s" },
	// I18N: Main menu command in Might and Magic 2
	{ KEYBIND_ABOUT, "ABOUT", _s("About Book Two"), "a" },
	// I18N: Main menu command in Might and Magic 2
	{ KEYBIND_COPY_DISK, "COPY_DISK", _s("Copy player disk"), "c" },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr }
};

static const KeybindingRecord MENU2_KEYS[] = {
	{ KEYBIND_ESCAPE, "ESCAPE", _s("Escape"), "ESCAPE" },
	{ KEYBIND_ENTER, "ENTER", _s("Enter"), "RETURN" },
	{ KEYBIND_YES, "YES", _s("Yes"), "y" },
	{ KEYBIND_NO, "NO", _s("No"), "n" },
	{ KEYBIND_CTRL_D, "CTRL_D", _s("Delete character"), "C+d" },
	{ KEYBIND_CTRL_N, "CTRL_N", _s("Rename character"), "C+n" },
	// I18N: Character management command in Might and Magic 2
	{ KEYBIND_CREATE_CHARACTER, "CREATE_CHARACTER", _s("Create character"), "c" },
	// I18N: Character management command in Might and Magic 2
	{ KEYBIND_VIEW_CHARACTERS, "VIEW_CHARACTERS", _s("View characters"), "v" },
	// I18N: Character management command in Might and Magic 2
	{ KEYBIND_TRANSFER_CHARACTERS, "TRANSFER_CHARACTERS", _s("Transfer characters"), "t" },
	// I18N: Character management command in Might and Magic 2
	{ KEYBIND_GOTO_TOWN, "GOTO_TOWN", _s("Goto town"), "g" },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr }
};

static const KeybindingRecord MENU2_RETINN_KEYS[] = {
	{ KEYBIND_ESCAPE, "ESCAPE", _s("Escape"), "ESCAPE" },
	{ KEYBIND_RETINN_CTRL_M, "RETINN_CTRL_M", _s("Add/remove roster slot M"), "C+m" },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr }
};

static const char *const kMenuKeymapId = "mm2_menu";
static const char *const kMenu2KeymapId = "mm2_menu2";
static const char *const kMenu2RetInnKeymapId = "mm2_menu2_retinn";

static Common::Keymap *g_menuKeymap = nullptr;
static Common::Keymap *g_menu2Keymap = nullptr;
static Common::Keymap *g_menu2RetInnKeymap = nullptr;

struct KeysRecord {
	const char *_id;
	const char *_desc;
	const KeybindingRecord *_keys;
};

static const KeysRecord ALL_RECORDS[] = {
	{ kMenuKeymapId, _s("Might and Magic 2 - Menus"), MENU_KEYS },
	{ kMenu2KeymapId, _s("Might and Magic 2 - Character menu"), MENU2_KEYS },
	{ kMenu2RetInnKeymapId, _s("Might and Magic 2 - Inn"), MENU2_RETINN_KEYS },
	{ nullptr, nullptr, nullptr }
};

static void initKeymapPointers() {
	Common::Keymapper *const mapper = g_engine->getEventManager()->getKeymapper();

	if (!g_menuKeymap)
		g_menuKeymap = mapper->getKeymap(kMenuKeymapId);
	if (!g_menu2Keymap)
		g_menu2Keymap = mapper->getKeymap(kMenu2KeymapId);
	if (!g_menu2RetInnKeymap)
		g_menu2RetInnKeymap = mapper->getKeymap(kMenu2RetInnKeymapId);
}

Common::KeymapArray MetaEngine::initKeymaps() {
	Common::KeymapArray keymapArray;

	for (const KeysRecord *recPtr = ALL_RECORDS; recPtr->_id; ++recPtr) {
		Common::Keymap *keyMap = new Common::Keymap(Common::Keymap::kKeymapTypeGame,
			recPtr->_id, _(recPtr->_desc));
		keyMap->setEnabled(false);
		keymapArray.push_back(keyMap);

		for (const KeybindingRecord *r = recPtr->_keys; r->_id; ++r) {
			Common::Action *act = new Common::Action(r->_id, _(r->_desc));
			act->setCustomEngineActionEvent(r->_action);
			act->addDefaultInputMapping(r->_key);
			keyMap->addAction(act);
		}
	}

	return keymapArray;
}

void MetaEngine::setKeybindingMode(KeybindingMode mode) {
	initKeymapPointers();

	if (g_menuKeymap)
		g_menuKeymap->setEnabled(mode == KBMODE_MENUS);
	if (g_menu2Keymap)
		g_menu2Keymap->setEnabled(mode == KBMODE_MENU2);
	if (g_menu2RetInnKeymap)
		g_menu2RetInnKeymap->setEnabled(mode == KBMODE_MENU2_RETINN);
}

} // namespace MM2
} // namespace MM
