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

#ifndef MM_MM2_VIEWS_MENU_INN_H
#define MM_MM2_VIEWS_MENU_INN_H

#include "mm/mm2/views/menu/roster_menu.h"

namespace MM {
namespace MM2 {
namespace Views {

/**
 * Selects the adventurers who leave the inn together and resumes play.
 */
class Inn : public RosterMenu {
public:
	/** Hold the party modifier only while the inn list is active. */
	void setPartyModifier(bool held) { _changingParty = held; }

	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;

	uint32 keymaps() const override;

	/**
	 * Register the town inn for startup and in-game party selection.
	 */
	Inn() : RosterMenu("Inn") {}

	/**
	 * Return the panel mode saved on entry from the map.
	 */
	byte displayMode() const { return _displayMode; }

	/**
	 * Return whether selection has ended, including cancellation.
	 */
	bool isFinished() const { return _finished; }

	/**
	 * Validate the live party, remember the panel mode and open the inn at the requested town.
	 * Return false on invalid party data.
	 */
	bool openParty(byte initialTown);

	/**
	 * Return whether the player chose a party to take out of the inn.
	 */
	bool selectedParty() const { return _selectedParty; }

	/**
	 * Reset selection results and choose the town and source of party membership.
	 */
	void setup(bool inGame, byte initialTown);

	/**
	 * Paint the town list, exit prompt, character details or spell book for the current step.
	 */
	void draw() override;

	/**
	 * Clear pending input and start on the character bank.
	 */
	bool msgFocus(const Graphics::Views::FocusMessage &msg) override;

	/**
	 * Process list and detail keys, advancing the exit cursor while awaiting confirmation.
	 */
	bool tick() override;

private:
	/**
	 * Which roster screen or departure prompt currently has the player's input.
	 */
	enum State {
		kList,       ///< Choose party members from the roster.
		kExitPrompt, ///< Confirm departure with the selected party.
		kDetail,     ///< Inspect one roster entry.
		kSpellBook   ///< Show the selected character's spells.
	};
	State _state = kList;          ///< Party selection or confirmation step.
	bool _changingParty = false;   ///< Add or remove the next selected roster members while held.
	bool _partyMode = false;       ///< Toggle membership without holding a modifier.
	int _cursor = -1;              ///< Highlighted slot within the bank, or -1 before navigation.
	bool _inGame = false;          ///< The inn was entered from exploration rather than the character menu.
	uint _town = 0;                ///< Town being browsed, 0 to 4.
	uint _bank = 0;                ///< First roster slot on the page: 0 for characters, 24 for hirelings.
	uint _slot = 0;                ///< Roster entry selected for inspection.
	char _exitCursor = ' ';        ///< Current cursor glyph at the departure prompt.
	bool _selectedParty = false;   ///< A party was chosen to leave the inn.
	bool _finished = false;        ///< The inn selection has completed.
	byte _displayMode = 0;         ///< Panel mode to restore when returning to the map.

	/**
	 * Close the inn without accepting the party after an invalid membership change.
	 */
	void cancelSelection();

	/**
	 * Count selected members in the requested roster bank using live party data during play.
	 */
	uint countBank(uint firstSlot, uint lastSlot) const;

	/**
	 * Return to the roster on Escape or display the inspected character's spells.
	 */
	void detailKey(int key);

	/**
	 * List entries visible in this town for the active roster bank.
	 */
	void drawRoster();

	/**
	 * Draw the fixed inn screen for the current town.
	 */
	void drawScreen();

	/**
	 * Record whether a party was accepted and return focus to the caller.
	 */
	void finish(bool selected);

	/**
	 * Test a roster slot against the current selection or the live party during play.
	 */
	bool isSelected(uint slot) const;

	/**
	 * Change towns or banks, inspect or toggle a member, or request departure.
	 */
	void listKey(int key);

	/**
	 * Refresh the roster and available choices from character and hireling counts.
	 */
	void refresh();

	/**
	 * Advance the resident cursor sequence and schedule the next exit prompt frame.
	 */
	void stepExitCursor();
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
