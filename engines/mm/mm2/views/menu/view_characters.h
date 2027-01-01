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

#ifndef MM_MM2_VIEWS_MENU_VIEW_CHARACTERS_H
#define MM_MM2_VIEWS_MENU_VIEW_CHARACTERS_H

#include "mm/mm2/views/menu/roster_menu.h"

namespace MM {
namespace MM2 {
namespace Views {

/**
 * Browses stored characters without requiring them to be in the active party.
 */
class ViewCharacters : public RosterMenu {
public:
	uint32 keymaps() const override {
		return _state == kDetail && !_bank ? KBMODE_ROSTER : _state == kDelete ? KBMODE_CONFIRM : KBMODE_NONE;
	}

	/**
	 * Register the roster inspection and editing screen.
	 */
	ViewCharacters() : RosterMenu("ViewCharacters") {}

	/**
	 * Draw the roster list or the selected record with its current editing prompt.
	 */
	void draw() override;

	/**
	 * Discard previous input and show the character bank.
	 */
	bool msgFocus(const Graphics::Views::FocusMessage &msg) override;

	/**
	 * Process queued list and detail commands or advance the active rename editor.
	 */
	bool tick() override;

private:
	/**
	 * Roster browsing and the two operations that can change the selected entry.
	 */
	enum State {
		kList,   ///< Browse characters or hirelings.
		kDetail, ///< Inspect the selected character.
		kRename, ///< Edit the selected name.
		kDelete  ///< Confirm deletion of the selected record.
	};
	State _state = kList; ///< Roster page or individual character details.
	uint _bank = 0;       ///< First slot of the character or hireling page.
	uint _slot = 0;       ///< Selected entry in the roster.

	/**
	 * On confirmation, delete from a candidate roster and return to the list only after saving succeeds.
	 */
	void deleteKey(int key);

	/**
	 * Start renaming or deletion, or return to the current list.
	 */
	void detailKey(int key);

	/**
	 * Display the selected character or hireling bank.
	 */
	void drawList();

	/**
	 * Attempt to save the renamed record and return to its detail page.
	 */
	void finishRename(const Common::String &name);

	/**
	 * Switch banks, open a visible roster slot or close the list.
	 */
	void listKey(int key);

	/**
	 * Draw the commands available for the inspected roster bank.
	 */
	void showDetailPrompts();
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
