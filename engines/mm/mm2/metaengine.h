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

/**
 * Commands used by the MM2 keymapper. The active mode determines how actions translate to
 * game keys.
 */
enum KeybindingAction {
	KEYBIND_NONE,                ///< No action bound.
	KEYBIND_ESCAPE,              ///< Escape (default: ESCAPE).
	KEYBIND_START_GAME,          ///< Start game (default: S).
	KEYBIND_ABOUT,               ///< About Book Two (default: A).
	KEYBIND_COPY_DISK,           ///< Copy player disk (default: C).
	KEYBIND_CREATE_CHARACTER,    ///< Create character (default: C).
	KEYBIND_VIEW_CHARACTERS,     ///< View characters (default: V).
	KEYBIND_TRANSFER_CHARACTERS, ///< Transfer characters (default: T).
	KEYBIND_GOTO_TOWN,           ///< Goto town (default: G).
	KEYBIND_ENTER,               ///< Enter (default: RETURN).
	KEYBIND_YES,                 ///< Yes (default: Y).
	KEYBIND_NO,                  ///< No (default: N).
	KEYBIND_CTRL_D,              ///< Delete character (default: CTRL+D).
	KEYBIND_CTRL_N,              ///< Rename character (default: CTRL+N).
	KEYBIND_PARTY_MODIFIER,      ///< Hold while choosing a roster letter to change party membership.

	KEYBIND_FORWARD,      ///< Move forward (default: UP).
	KEYBIND_BACKWARD,     ///< Move backward (default: DOWN).
	KEYBIND_TURN_LEFT,    ///< Turn left (default: LEFT).
	KEYBIND_TURN_RIGHT,   ///< Turn right (default: RIGHT).
	KEYBIND_BASH,         ///< Bash (default: B).
	KEYBIND_CONTROLS,     ///< Controls (default: C).
	KEYBIND_DISMISS,      ///< Dismiss hireling (default: D).
	KEYBIND_EXCHANGE,     ///< Exchange (default: E).
	KEYBIND_MAP,          ///< Map and location (default: M).
	KEYBIND_COMMANDS,     ///< Show commands (default: O).
	KEYBIND_PROTECT,      ///< Protect (default: P).
	KEYBIND_QUICKREF,     ///< Quick reference (default: Q).
	KEYBIND_REST,         ///< Rest (default: R).
	KEYBIND_SEARCH,       ///< Search (default: S).
	KEYBIND_UNLOCK,       ///< Unlock (default: U).
	KEYBIND_QUIT,         ///< Quit (default: SHIFT+Q).
	KEYBIND_VIEW_CHAR1,   ///< Select character 1 (default: 1).
	KEYBIND_VIEW_CHAR2,   ///< Select character 2 (default: 2).
	KEYBIND_VIEW_CHAR3,   ///< Select character 3 (default: 3).
	KEYBIND_VIEW_CHAR4,   ///< Select character 4 (default: 4).
	KEYBIND_VIEW_CHAR5,   ///< Select character 5 (default: 5).
	KEYBIND_VIEW_CHAR6,   ///< Select character 6 (default: 6).
	KEYBIND_VIEW_CHAR7,   ///< Select character 7 (default: 7).
	KEYBIND_VIEW_CHAR8,   ///< Select character 8 (default: 8).
	KEYBIND_ATTACK,       ///< Attack (default: A).
	KEYBIND_FIGHT,        ///< Fight (default: F).
	KEYBIND_SHOOT,        ///< Shoot (default: S).
	KEYBIND_CAST,         ///< Cast (default: C).
	KEYBIND_USE,          ///< Use (default: U).
	KEYBIND_BLOCK,        ///< Block (default: B).
	KEYBIND_RUN,          ///< Run (default: R).
	KEYBIND_VIEW,         ///< View character (default: V).
	KEYBIND_DELAY,        ///< Message delay (default: D).
	KEYBIND_QUICK_COMBAT, ///< Quick combat (default: CTRL+A).
	KEYBIND_BRIBE,        ///< Bribe (default: B).
	KEYBIND_HIDE,         ///< Hide (default: H).
	KEYBIND_SPACE,        ///< Continue / next page.
	KEYBIND_DEPART,       ///< Leave the inn.
	KEYBIND_DROP,         ///< Drop item.
	KEYBIND_EQUIP,        ///< Equip item.
	KEYBIND_REMOVE,       ///< Remove item.
	KEYBIND_SHARE,        ///< Share supplies.
	KEYBIND_TRADE,        ///< Trade.
	KEYBIND_SPELL_BOOK,   ///< View spell book.
	KEYBIND_TRAIN,        ///< Train.
	KEYBIND_GATHER,       ///< Gather supplies.
	KEYBIND_INN_MODE,     ///< Switch between inspection and party selection.
	KEYBIND_INN_UP,       ///< Move up one roster row.
	KEYBIND_INN_DOWN,     ///< Move down one roster row.
	KEYBIND_INN_LEFT,     ///< Select the left roster column.
	KEYBIND_INN_RIGHT,    ///< Select the right roster column.
	KEYBIND_INN_SELECT,   ///< Apply the current mode to the highlighted slot.
};

/**
 * Groups of actions a view can enable together for the current prompt.
 */
enum KeybindingMode {
	KBMODE_NONE = 0,             ///< No additional shortcuts.
	KBMODE_COMMON = 1 << 0,      ///< Common.
	KBMODE_CONFIRM = 1 << 1,     ///< Confirmation.
	KBMODE_MENUS = 1 << 2,       ///< Main menu.
	KBMODE_MENU2 = 1 << 3,       ///< Character menu.
	KBMODE_ROSTER = 1 << 4,      ///< Roster.
	KBMODE_INN = 1 << 5,         ///< Inn.
	KBMODE_PARTY = 1 << 6,       ///< Party selection.
	KBMODE_PLAY = 1 << 7,        ///< Exploration.
	KBMODE_TACTICS = 1 << 8,     ///< Party commands.
	KBMODE_COMBAT = 1 << 9,      ///< Combat.
	KBMODE_BATTLE = 1 << 10,     ///< Battle and encounter.
	KBMODE_ENCOUNTER = 1 << 11,  ///< Encounter.
	KBMODE_MAGIC = 1 << 12,      ///< Spells and items.
	KBMODE_INVENTORY = 1 << 13,  ///< Inventory.
	KBMODE_TRAINING = 1 << 14,   ///< Town services.
	KBMODE_GATHER = 1 << 15,     ///< Supplies.
	KBMODE_QUICK = 1 << 16,      ///< Quick reference.
	KBMODE_BOOK = 1 << 17,       ///< Spell book.
	KBMODE_TEXT = 1 << 18        ///< Suspend all game bindings while editing text or numbers.
};

/**
 * Defines the MM2 keymaps and translates mapped actions to game keys.
 */
class MetaEngine {
public:
	/**
	 * Build initially disabled game keymaps with localized action descriptions and default bindings.
	 */
	static Common::KeymapArray initKeymaps();

	/** Return a short input label that fits the inn's fixed-width prompt. */
	static Common::String partyModifierLabel();

	/**
	 * Enable the requested groups without changing global or GUI keymaps.
	 */
	static void setKeybindingMode(uint32 groups);

	/**
	 * Translate an action into a synthetic keyboard state, returning KEYCODE_INVALID when no
	 * equivalent is defined.
	 */
	static Common::KeyState getActionKeyState(KeybindingAction action);

	/**
	 * Search all MM2 keymaps for the first nonzero native code for this action. Return zero if no
	 * code is assigned.
	 */
	static int getActionNativeKey(KeybindingAction action);
};

} // namespace MM2
} // namespace MM

#endif
