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
	int _nativeKey;
};

static const KeybindingRecord COMMON_KEYS[] = {
	{ KEYBIND_ESCAPE, "ESCAPE", _s("Escape"), "ESCAPE", 27 },
	{ KEYBIND_ENTER, "ENTER", _s("Enter"), "RETURN", 13 },
	{ KEYBIND_SPACE, "SPACE", _s("Continue / next page"), "SPACE", ' ' },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

static const KeybindingRecord CONFIRM_KEYS[] = {
	{ KEYBIND_YES, "YES", _s("Yes"), "y", 'Y' },
	{ KEYBIND_NO, "NO", _s("No"), "n", 'N' },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

static const KeybindingRecord MENUS_KEYS[] = {
	// I18N: Main menu command in Might and Magic 2
	{ KEYBIND_START_GAME, "START_GAME", _s("Start game"), "s", 'S' },
	// I18N: Main menu command in Might and Magic 2
	{ KEYBIND_ABOUT, "ABOUT", _s("About Book Two"), "a", 'A' },
	// I18N: Main menu command in Might and Magic 2
	{ KEYBIND_COPY_DISK, "COPY_DISK", _s("Copy player disk"), "c", 'C' },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

static const KeybindingRecord MENU2_KEYS[] = {
	// I18N: Character management command in Might and Magic 2
	{ KEYBIND_CREATE_CHARACTER, "CREATE_CHARACTER", _s("Create character"), "c", 'C' },
	// I18N: Character management command in Might and Magic 2
	{ KEYBIND_VIEW_CHARACTERS, "VIEW_CHARACTERS", _s("View characters"), "v", 'V' },
	// I18N: Character management command in Might and Magic 2
	{ KEYBIND_TRANSFER_CHARACTERS, "TRANSFER_CHARACTERS", _s("Transfer characters"), "t", 'T' },
	// I18N: Character management command in Might and Magic 2
	{ KEYBIND_GOTO_TOWN, "GOTO_TOWN", _s("Go to town"), "g", 'G' },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

static const KeybindingRecord ROSTER_KEYS[] = {
	{ KEYBIND_CTRL_D, "CTRL_D", _s("Delete character"), "C+d", 4 },
	{ KEYBIND_CTRL_N, "CTRL_N", _s("Rename character"), "C+n", 14 },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

static const KeybindingRecord INN_KEYS[] = {
	{ KEYBIND_PARTY_MODIFIER, "PARTY_MODIFIER", _s("Hold to add/remove a character"), "LSHIFT", 0 },
	{ KEYBIND_INN_MODE, "INN_MODE", _s("Toggle party selection mode"), "y", 'Y' },
	{ KEYBIND_INN_UP, "INN_UP", _s("Move up"), "UP", Common::KEYCODE_UP },
	{ KEYBIND_INN_DOWN, "INN_DOWN", _s("Move down"), "DOWN", Common::KEYCODE_DOWN },
	{ KEYBIND_INN_LEFT, "INN_LEFT", _s("Move left"), "LEFT", Common::KEYCODE_LEFT },
	{ KEYBIND_INN_RIGHT, "INN_RIGHT", _s("Move right"), "RIGHT", Common::KEYCODE_RIGHT },
	{ KEYBIND_INN_SELECT, "INN_SELECT", _s("Select highlighted character"), "PERIOD", '.' },
	{ KEYBIND_DEPART, "DEPART", _s("Leave the inn"), "z", 'Z' },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

static const KeybindingRecord PARTY_KEYS[] = {
	{ KEYBIND_VIEW_CHAR1, "VIEW_CHAR1", _s("Select character 1"), "1", '1' },
	{ KEYBIND_VIEW_CHAR2, "VIEW_CHAR2", _s("Select character 2"), "2", '2' },
	{ KEYBIND_VIEW_CHAR3, "VIEW_CHAR3", _s("Select character 3"), "3", '3' },
	{ KEYBIND_VIEW_CHAR4, "VIEW_CHAR4", _s("Select character 4"), "4", '4' },
	{ KEYBIND_VIEW_CHAR5, "VIEW_CHAR5", _s("Select character 5"), "5", '5' },
	{ KEYBIND_VIEW_CHAR6, "VIEW_CHAR6", _s("Select character 6"), "6", '6' },
	{ KEYBIND_VIEW_CHAR7, "VIEW_CHAR7", _s("Select character 7"), "7", '7' },
	{ KEYBIND_VIEW_CHAR8, "VIEW_CHAR8", _s("Select character 8"), "8", '8' },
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
	{ KEYBIND_MAP, "MAP", _s("Map and location"), "m", 'M' },
	// I18N: Gameplay command in Might and Magic 2
	{ KEYBIND_COMMANDS, "COMMANDS", _s("Show commands"), "o", 'O' },
	// I18N: Gameplay command in Might and Magic 2
	{ KEYBIND_REST, "REST", _s("Rest"), "r", 'R' },
	// I18N: Gameplay command in Might and Magic 2
	{ KEYBIND_SEARCH, "SEARCH", _s("Search"), "s", 'S' },
	// I18N: Gameplay command in Might and Magic 2
	{ KEYBIND_UNLOCK, "UNLOCK", _s("Unlock"), "u", 'U' },
	{ KEYBIND_QUIT, "QUIT", _s("Quit"), "S+q", 17 },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

static const KeybindingRecord TACTICS_KEYS[] = {
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_EXCHANGE, "EXCHANGE", _s("Exchange"), "e", 'E' },
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_PROTECT, "PROTECT", _s("Protect"), "p", 'P' },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

static const KeybindingRecord COMBAT_KEYS[] = {
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_FIGHT, "FIGHT", _s("Fight"), "f", 'F' },
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_SHOOT, "SHOOT", _s("Shoot"), "s", 'S' },
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_BLOCK, "BLOCK", _s("Block"), "b", 'B' },
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_VIEW, "VIEW", _s("View character"), "v", 'V' },
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_DELAY, "DELAY", _s("Message delay"), "d", 'D' },
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_QUICK_COMBAT, "QUICK_COMBAT", _s("Quick combat"), "C+a", 1 },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

static const KeybindingRecord BATTLE_KEYS[] = {
	// I18N: Encounter command in Might and Magic 2
	{ KEYBIND_ATTACK, "ATTACK", _s("Attack"), "a", 'A' },
	// I18N: Encounter command in Might and Magic 2
	{ KEYBIND_RUN, "RUN", _s("Run"), "r", 'R' },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

static const KeybindingRecord ENCOUNTER_KEYS[] = {
	// I18N: Encounter command in Might and Magic 2
	{ KEYBIND_BRIBE, "BRIBE", _s("Bribe"), "b", 'B' },
	// I18N: Encounter command in Might and Magic 2
	{ KEYBIND_HIDE, "HIDE", _s("Hide"), "h", 'H' },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

static const KeybindingRecord MAGIC_KEYS[] = {
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_CAST, "CAST", _s("Cast"), "c", 'C' },
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_USE, "USE", _s("Use"), "u", 'U' },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

static const KeybindingRecord INVENTORY_KEYS[] = {
	{ KEYBIND_DROP, "DROP", _s("Drop item"), "d", 'D' },
	{ KEYBIND_EQUIP, "EQUIP", _s("Equip item"), "e", 'E' },
	{ KEYBIND_REMOVE, "REMOVE", _s("Remove item"), "r", 'R' },
	{ KEYBIND_SHARE, "SHARE", _s("Share supplies"), "s", 'S' },
	{ KEYBIND_TRADE, "TRADE", _s("Trade"), "t", 'T' },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

static const KeybindingRecord TRAINING_KEYS[] = {
	{ KEYBIND_TRAIN, "TRAIN", _s("Train"), "t", 'T' },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

static const KeybindingRecord GATHER_KEYS[] = {
	{ KEYBIND_GATHER, "GATHER", _s("Gather supplies"), "g", 'G' },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

static const KeybindingRecord QUICK_KEYS[] = {
	// I18N: Combat command in Might and Magic 2
	{ KEYBIND_QUICKREF, "QUICKREF", _s("Quick reference"), "q", 'Q' },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

static const KeybindingRecord BOOK_KEYS[] = {
	{ KEYBIND_SPELL_BOOK, "SPELL_BOOK", _s("View spell book"), "v", 'V' },
	{ KEYBIND_NONE, nullptr, nullptr, nullptr, 0 }
};

struct KeysRecord {
	const char *_id;
	const char *_desc;
	const KeybindingRecord *_keys;
	KeybindingMode _mode;
};

static const KeysRecord ALL_RECORDS[] = {
	{ "mm2_common", _s("Might and Magic 2 - Common"), COMMON_KEYS, KBMODE_COMMON },
	{ "mm2_confirm", _s("Might and Magic 2 - Confirmation"), CONFIRM_KEYS, KBMODE_CONFIRM },
	{ "mm2_menu", _s("Might and Magic 2 - Main menu"), MENUS_KEYS, KBMODE_MENUS },
	{ "mm2_menu2", _s("Might and Magic 2 - Character menu"), MENU2_KEYS, KBMODE_MENU2 },
	{ "mm2_roster", _s("Might and Magic 2 - Roster"), ROSTER_KEYS, KBMODE_ROSTER },
	{ "mm2_menu2_retinn", _s("Might and Magic 2 - Inn"), INN_KEYS, KBMODE_INN },
	{ "mm2_party", _s("Might and Magic 2 - Party selection"), PARTY_KEYS, KBMODE_PARTY },
	{ "mm2_play", _s("Might and Magic 2 - Exploration"), PLAY_KEYS, KBMODE_PLAY },
	{ "mm2_tactics", _s("Might and Magic 2 - Party commands"), TACTICS_KEYS, KBMODE_TACTICS },
	{ "mm2_combat", _s("Might and Magic 2 - Combat"), COMBAT_KEYS, KBMODE_COMBAT },
	{ "mm2_battle", _s("Might and Magic 2 - Battle and encounter"), BATTLE_KEYS, KBMODE_BATTLE },
	{ "mm2_encounter", _s("Might and Magic 2 - Encounter"), ENCOUNTER_KEYS, KBMODE_ENCOUNTER },
	{ "mm2_magic", _s("Might and Magic 2 - Spells and items"), MAGIC_KEYS, KBMODE_MAGIC },
	{ "mm2_inventory", _s("Might and Magic 2 - Inventory"), INVENTORY_KEYS, KBMODE_INVENTORY },
	{ "mm2_training", _s("Might and Magic 2 - Town services"), TRAINING_KEYS, KBMODE_TRAINING },
	{ "mm2_gold", _s("Might and Magic 2 - Supplies"), GATHER_KEYS, KBMODE_GATHER },
	{ "mm2_quick", _s("Might and Magic 2 - Quick reference"), QUICK_KEYS, KBMODE_QUICK },
	{ "mm2_book", _s("Might and Magic 2 - Spell book"), BOOK_KEYS, KBMODE_BOOK },
	{ nullptr, nullptr, nullptr, KBMODE_NONE }
};

Common::KeymapArray MetaEngine::initKeymaps() {
	Common::KeymapArray keymapArray;

	for (const KeysRecord *recPtr = ALL_RECORDS; recPtr->_id; ++recPtr) {
		Common::Keymap *keyMap = new Common::Keymap(Common::Keymap::kKeymapTypeGame,
			recPtr->_id, _(recPtr->_desc));
		keyMap->setEnabled(false);
		keyMap->setPartialMatchAllowed(false);
		keymapArray.push_back(keyMap);

		for (const KeybindingRecord *r = recPtr->_keys; r->_id; ++r) {
			Common::Action *act = new Common::Action(r->_id, _(r->_desc));
			act->setCustomEngineActionEvent(r->_action);
			act->addDefaultInputMapping(r->_key);
			switch (r->_action) {
			case KEYBIND_PARTY_MODIFIER:
				act->addDefaultInputMapping("RSHIFT");
				break;
			case KEYBIND_ENTER:
				act->addDefaultInputMapping("KP_ENTER");
				break;
			case KEYBIND_INN_MODE:
				act->addDefaultInputMapping("JOY_Y");
				break;
			case KEYBIND_INN_UP:
				act->addDefaultInputMapping("KP8");
				act->addDefaultInputMapping("JOY_UP");
				break;
			case KEYBIND_INN_DOWN:
				act->addDefaultInputMapping("KP2");
				act->addDefaultInputMapping("JOY_DOWN");
				break;
			case KEYBIND_INN_LEFT:
				act->addDefaultInputMapping("KP4");
				act->addDefaultInputMapping("JOY_LEFT");
				break;
			case KEYBIND_INN_RIGHT:
				act->addDefaultInputMapping("KP6");
				act->addDefaultInputMapping("JOY_RIGHT");
				break;
			case KEYBIND_INN_SELECT:
				act->addDefaultInputMapping("JOY_X");
				break;
			case KEYBIND_DEPART:
				act->addDefaultInputMapping("JOY_RIGHT_SHOULDER");
				break;
			default:
				break;
			}
			keyMap->addAction(act);
		}
	}

	return keymapArray;
}

Common::String MetaEngine::partyModifierLabel() {
	const Common::Keymap *map = g_engine->getEventManager()->getKeymapper()->getKeymap("mm2_menu2_retinn");
	if (!map)
		return "Shift";

	for (const Common::Action *action : map->getActions()) {
		if (action->event.customType != KEYBIND_PARTY_MODIFIER)
			continue;
		const Common::Array<Common::HardwareInput> inputs = map->getActionMapping(action);
		if (inputs.empty())
			break;
		const Common::String &id = inputs.front().id;
		if (id == "LSHIFT" || id == "RSHIFT")
			return "Shift";
		return id.size() <= 10 ? id : "Modifier";
	}
	return "Unbound";
}

void MetaEngine::setKeybindingMode(uint32 groups) {
	Common::Keymapper *const mapper = g_engine->getEventManager()->getKeymapper();

	for (const KeysRecord *recPtr = ALL_RECORDS; recPtr->_id; ++recPtr) {
		Common::Keymap *keyMap = mapper->getKeymap(recPtr->_id);
		if (keyMap)
			keyMap->setEnabled((groups & recPtr->_mode) != 0);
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

Common::KeyState MetaEngine::getActionKeyState(KeybindingAction action) {
	const int key = getActionNativeKey(action);
	switch (action) {
	case KEYBIND_FORWARD:
		return Common::KeyState(Common::KEYCODE_UP);
	case KEYBIND_BACKWARD:
		return Common::KeyState(Common::KEYCODE_DOWN);
	case KEYBIND_TURN_LEFT:
		return Common::KeyState(Common::KEYCODE_LEFT);
	case KEYBIND_TURN_RIGHT:
		return Common::KeyState(Common::KEYCODE_RIGHT);
	case KEYBIND_QUIT:
		return Common::KeyState(Common::KEYCODE_q, key, Common::KBD_CTRL);
	case KEYBIND_QUICK_COMBAT:
		return Common::KeyState(Common::KEYCODE_a, key, Common::KBD_CTRL);
	default:
		if (!key)
			return Common::KeyState();
		const int ascii = key >= 'A' && key <= 'Z' ? key + 'a' - 'A' : key;
		return Common::KeyState((Common::KeyCode)ascii, ascii);
	}
}

} // namespace MM2
} // namespace MM
