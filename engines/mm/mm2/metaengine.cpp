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

KeybindingModeScope::KeybindingModeScope(KeybindingMode mode) : _previous(MetaEngine::getKeybindingMode()) {
	MetaEngine::setKeybindingMode(mode);
}

KeybindingModeScope::~KeybindingModeScope() {
	MetaEngine::setKeybindingMode(_previous);
}

struct KeybindingRecord {
	KeybindingAction _action;
	const char *_id;
	const char *_desc;
	const char *_key;
	int _nativeKey;
};

static const KeybindingRecord MENU_KEYS[] = {
	{ KEYBIND_ESCAPE, "ESCAPE", _s("Escape"), "ESCAPE", 27 },
	// I18N: Main menu command in Might and Magic 2
	{ KEYBIND_START_GAME, "START_GAME", _s("Start game"), "s", 'S' },
	// I18N: Main menu command in Might and Magic 2
	{ KEYBIND_ABOUT, "ABOUT", _s("About Book Two"), "a", 'A' },
	// I18N: Main menu command in Might and Magic 2
	{ KEYBIND_COPY_DISK, "COPY_DISK", _s("Copy player disk"), "c", 'C' },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

static const KeybindingRecord MENU2_KEYS[] = {
	{ KEYBIND_ESCAPE, "ESCAPE", _s("Escape"), "ESCAPE", 27 },
	{ KEYBIND_ENTER, "ENTER", _s("Enter"), "RETURN", 13 },
	{ KEYBIND_YES, "YES", _s("Yes"), "y", 'Y' },
	{ KEYBIND_NO, "NO", _s("No"), "n", 'N' },
	{ KEYBIND_CTRL_D, "CTRL_D", _s("Delete character"), "C+d", 4 },
	{ KEYBIND_CTRL_N, "CTRL_N", _s("Rename character"), "C+n", 14 },
	// I18N: Character management command in Might and Magic 2
	{ KEYBIND_CREATE_CHARACTER, "CREATE_CHARACTER", _s("Create character"), "c", 'C' },
	// I18N: Character management command in Might and Magic 2
	{ KEYBIND_VIEW_CHARACTERS, "VIEW_CHARACTERS", _s("View characters"), "v", 'V' },
	// I18N: Character management command in Might and Magic 2
	{ KEYBIND_TRANSFER_CHARACTERS, "TRANSFER_CHARACTERS", _s("Transfer characters"), "t", 'T' },
	// I18N: Character management command in Might and Magic 2
	{ KEYBIND_GOTO_TOWN, "GOTO_TOWN", _s("Goto town"), "g", 'G' },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

static const KeybindingRecord MENU2_RETINN_KEYS[] = {
	{ KEYBIND_ESCAPE, "ESCAPE", _s("Escape"), "ESCAPE", 27 },
	{ KEYBIND_RETINN_CTRL_M, "RETINN_CTRL_M", _s("Add/remove roster slot M"), "C+m", 13 },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

static const KeybindingRecord PLAY_KEYS[] = {
	{ KEYBIND_FORWARD, "FORWARD", _s("Move forward"), "UP", 0xf2 },
	{ KEYBIND_BACKWARD, "BACKWARD", _s("Move backward"), "DOWN", 0xf3 },
	{ KEYBIND_TURN_LEFT, "TURN_LEFT", _s("Turn left"), "LEFT", 0xf0 },
	{ KEYBIND_TURN_RIGHT, "TURN_RIGHT", _s("Turn right"), "RIGHT", 0xf1 },
	// I18N: Gameplay command in Might and Magic 2
	{ KEYBIND_BASH, "BASH", _s("Bash"), "b", 'B' },
	// I18N: Gameplay command in Might and Magic 2
	{ KEYBIND_CONTROLS, "CONTROLS", _s("Controls"), "c", 'C' },
	// I18N: Gameplay command in Might and Magic 2
	{ KEYBIND_DISMISS, "DISMISS", _s("Dismiss hireling"), "d", 'D' },
	// I18N: Gameplay command in Might and Magic 2
	{ KEYBIND_EXCHANGE, "EXCHANGE", _s("Exchange"), "e", 'E' },
	// I18N: Gameplay command in Might and Magic 2
	{ KEYBIND_MAP, "MAP", _s("Map and location"), "m", 'M' },
	// I18N: Gameplay command in Might and Magic 2
	{ KEYBIND_COMMANDS, "COMMANDS", _s("Show commands"), "o", 'O' },
	// I18N: Gameplay command in Might and Magic 2
	{ KEYBIND_PROTECT, "PROTECT", _s("Protect"), "p", 'P' },
	// I18N: Gameplay command in Might and Magic 2
	{ KEYBIND_QUICKREF, "QUICKREF", _s("Quick reference"), "q", 'Q' },
	// I18N: Gameplay command in Might and Magic 2
	{ KEYBIND_REST, "REST", _s("Rest"), "r", 'R' },
	// I18N: Gameplay command in Might and Magic 2
	{ KEYBIND_SEARCH, "SEARCH", _s("Search"), "s", 'S' },
	// I18N: Gameplay command in Might and Magic 2
	{ KEYBIND_UNLOCK, "UNLOCK", _s("Unlock"), "u", 'U' },
	{ KEYBIND_QUIT, "QUIT", _s("Quit"), "C+q", 17 },
	{ KEYBIND_VIEW_CHAR1, "VIEW_CHAR1", _s("View character 1"), "1", '1' },
	{ KEYBIND_VIEW_CHAR2, "VIEW_CHAR2", _s("View character 2"), "2", '2' },
	{ KEYBIND_VIEW_CHAR3, "VIEW_CHAR3", _s("View character 3"), "3", '3' },
	{ KEYBIND_VIEW_CHAR4, "VIEW_CHAR4", _s("View character 4"), "4", '4' },
	{ KEYBIND_VIEW_CHAR5, "VIEW_CHAR5", _s("View character 5"), "5", '5' },
	{ KEYBIND_VIEW_CHAR6, "VIEW_CHAR6", _s("View character 6"), "6", '6' },
	{ KEYBIND_VIEW_CHAR7, "VIEW_CHAR7", _s("View character 7"), "7", '7' },
	{ KEYBIND_VIEW_CHAR8, "VIEW_CHAR8", _s("View character 8"), "8", '8' },
	{ KEYBIND_OTHER_CHAR, "OTHER_CHAR", _s("Other character"), "S+3", '#' },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

static const KeybindingRecord COMBAT_KEYS[] = {
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_ATTACK, "ATTACK", _s("Attack"), "a", 'A' },
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_FIGHT, "FIGHT", _s("Fight"), "f", 'F' },
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_SHOOT, "SHOOT", _s("Shoot"), "s", 'S' },
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_CAST, "CAST", _s("Cast"), "c", 'C' },
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_USE, "USE", _s("Use"), "u", 'U' },
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_BLOCK, "BLOCK", _s("Block"), "b", 'B' },
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_RUN, "RUN", _s("Run"), "r", 'R' },
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_EXCHANGE, "EXCHANGE", _s("Exchange"), "e", 'E' },
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_VIEW, "VIEW", _s("View character"), "v", 'V' },
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_DELAY, "DELAY", _s("Message delay"), "d", 'D' },
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_PROTECT, "PROTECT", _s("Protect"), "p", 'P' },
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_QUICKREF, "QUICKREF", _s("Quick reference"), "q", 'Q' },
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_QUICK_COMBAT, "QUICK_COMBAT", _s("Quick combat"), "C+a", 1 },
	{ KEYBIND_VIEW_CHAR1, "VIEW_CHAR1", _s("View character 1"), "1", '1' },
	{ KEYBIND_VIEW_CHAR2, "VIEW_CHAR2", _s("View character 2"), "2", '2' },
	{ KEYBIND_VIEW_CHAR3, "VIEW_CHAR3", _s("View character 3"), "3", '3' },
	{ KEYBIND_VIEW_CHAR4, "VIEW_CHAR4", _s("View character 4"), "4", '4' },
	{ KEYBIND_VIEW_CHAR5, "VIEW_CHAR5", _s("View character 5"), "5", '5' },
	{ KEYBIND_VIEW_CHAR6, "VIEW_CHAR6", _s("View character 6"), "6", '6' },
	{ KEYBIND_VIEW_CHAR7, "VIEW_CHAR7", _s("View character 7"), "7", '7' },
	{ KEYBIND_VIEW_CHAR8, "VIEW_CHAR8", _s("View character 8"), "8", '8' },
	{ KEYBIND_OTHER_CHAR, "OTHER_CHAR", _s("Other character"), "S+3", '#' },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

static const KeybindingRecord ENCOUNTER_KEYS[] = {
	// I18N: Encounter command in Might and Magic 2
	{ KEYBIND_ATTACK, "ATTACK", _s("Attack"), "a", 'A' },
	// I18N: Encounter command in Might and Magic 2
	{ KEYBIND_BRIBE, "BRIBE", _s("Bribe"), "b", 'B' },
	// I18N: Encounter command in Might and Magic 2
	{ KEYBIND_HIDE, "HIDE", _s("Hide"), "h", 'H' },
	// I18N: Encounter command in Might and Magic 2
	{ KEYBIND_RUN, "RUN", _s("Run"), "r", 'R' },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

struct KeysRecord {
	const char *_id;
	const char *_desc;
	const KeybindingRecord *_keys;
	KeybindingMode _mode;
};

static const KeysRecord ALL_RECORDS[] = {
	{ "mm2_menu", _s("Might and Magic 2 - Menus"), MENU_KEYS, KBMODE_MENUS },
	{ "mm2_menu2", _s("Might and Magic 2 - Character menu"), MENU2_KEYS, KBMODE_MENU2 },
	{ "mm2_menu2_retinn", _s("Might and Magic 2 - Inn"), MENU2_RETINN_KEYS, KBMODE_MENU2_RETINN },
	{ "mm2_play", _s("Might and Magic 2 - Exploration"), PLAY_KEYS, KBMODE_PLAY },
	{ "mm2_combat", _s("Might and Magic 2 - Combat"), COMBAT_KEYS, KBMODE_COMBAT },
	{ "mm2_encounter", _s("Might and Magic 2 - Encounter"), ENCOUNTER_KEYS, KBMODE_ENCOUNTER },
	{ nullptr, nullptr, nullptr, KBMODE_NONE }
};

static KeybindingMode g_keybindingMode = KBMODE_NONE;

static const struct {
	KeybindingAction _action;
	Common::KeyCode _keycode;
	uint16 _ascii;
	byte _flags;
} kActionKeyStates[] = {
	{ KEYBIND_FORWARD, Common::KEYCODE_UP, 0, 0 },
	{ KEYBIND_BACKWARD, Common::KEYCODE_DOWN, 0, 0 },
	{ KEYBIND_TURN_LEFT, Common::KEYCODE_LEFT, 0, 0 },
	{ KEYBIND_TURN_RIGHT, Common::KEYCODE_RIGHT, 0, 0 },
	{ KEYBIND_BASH, Common::KEYCODE_b, 'b', 0 },
	{ KEYBIND_CONTROLS, Common::KEYCODE_c, 'c', 0 },
	{ KEYBIND_DISMISS, Common::KEYCODE_d, 'd', 0 },
	{ KEYBIND_EXCHANGE, Common::KEYCODE_e, 'e', 0 },
	{ KEYBIND_MAP, Common::KEYCODE_m, 'm', 0 },
	{ KEYBIND_COMMANDS, Common::KEYCODE_o, 'o', 0 },
	{ KEYBIND_PROTECT, Common::KEYCODE_p, 'p', 0 },
	{ KEYBIND_QUICKREF, Common::KEYCODE_q, 'q', 0 },
	{ KEYBIND_REST, Common::KEYCODE_r, 'r', 0 },
	{ KEYBIND_SEARCH, Common::KEYCODE_s, 's', 0 },
	{ KEYBIND_UNLOCK, Common::KEYCODE_u, 'u', 0 },
	{ KEYBIND_QUIT, Common::KEYCODE_q, 0x11, Common::KBD_CTRL },
	{ KEYBIND_VIEW_CHAR1, Common::KEYCODE_1, '1', 0 },
	{ KEYBIND_VIEW_CHAR2, Common::KEYCODE_2, '2', 0 },
	{ KEYBIND_VIEW_CHAR3, Common::KEYCODE_3, '3', 0 },
	{ KEYBIND_VIEW_CHAR4, Common::KEYCODE_4, '4', 0 },
	{ KEYBIND_VIEW_CHAR5, Common::KEYCODE_5, '5', 0 },
	{ KEYBIND_VIEW_CHAR6, Common::KEYCODE_6, '6', 0 },
	{ KEYBIND_VIEW_CHAR7, Common::KEYCODE_7, '7', 0 },
	{ KEYBIND_VIEW_CHAR8, Common::KEYCODE_8, '8', 0 },
	{ KEYBIND_OTHER_CHAR, Common::KEYCODE_3, '#', Common::KBD_SHIFT },
	{ KEYBIND_ATTACK, Common::KEYCODE_a, 'a', 0 },
	{ KEYBIND_FIGHT, Common::KEYCODE_f, 'f', 0 },
	{ KEYBIND_SHOOT, Common::KEYCODE_s, 's', 0 },
	{ KEYBIND_CAST, Common::KEYCODE_c, 'c', 0 },
	{ KEYBIND_USE, Common::KEYCODE_u, 'u', 0 },
	{ KEYBIND_BLOCK, Common::KEYCODE_b, 'b', 0 },
	{ KEYBIND_RUN, Common::KEYCODE_r, 'r', 0 },
	{ KEYBIND_VIEW, Common::KEYCODE_v, 'v', 0 },
	{ KEYBIND_DELAY, Common::KEYCODE_d, 'd', 0 },
	{ KEYBIND_QUICK_COMBAT, Common::KEYCODE_a, 0x01, Common::KBD_CTRL },
	{ KEYBIND_BRIBE, Common::KEYCODE_b, 'b', 0 },
	{ KEYBIND_HIDE, Common::KEYCODE_h, 'h', 0 }
};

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
	Common::Keymapper *const mapper = g_engine->getEventManager()->getKeymapper();
	g_keybindingMode = mode;

	for (const KeysRecord *recPtr = ALL_RECORDS; recPtr->_id; ++recPtr) {
		Common::Keymap *keyMap = mapper->getKeymap(recPtr->_id);
		if (keyMap)
			keyMap->setEnabled(recPtr->_mode == mode);
	}
}

int MetaEngine::getActionNativeKey(KeybindingAction action) {
	for (const KeysRecord *recPtr = ALL_RECORDS; recPtr->_id; ++recPtr) {
		for (const KeybindingRecord *r = recPtr->_keys; r->_id; ++r) {
			if (r->_action == action && r->_nativeKey)
				return r->_nativeKey;
		}
	}
	return 0;
}

KeybindingMode MetaEngine::getKeybindingMode() {
	return g_keybindingMode;
}

Common::KeyState MetaEngine::getActionKeyState(KeybindingAction action) {

	for (const auto &key : kActionKeyStates) {
		if (key._action == action)
			return Common::KeyState(key._keycode, key._ascii, key._flags);
	}

	return Common::KeyState(Common::KEYCODE_INVALID);
}

} // namespace MM2
} // namespace MM
