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

#ifndef MM_MM2_VIEWS_MENU_CHARACTER_SHEET_H
#define MM_MM2_VIEWS_MENU_CHARACTER_SHEET_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Views {

/**
 * Draws roster details and the spell book for the menu and party views.
 */
class CharacterSheet {
public:
	/**
	 * Mix the clock into the random seed and close the book, synchronizing the live seed during play.
	 */
	void closeSpellBook(bool inPlay);

	/**
	 * Paint a character record with its selection key and roster slot. Ignore a missing record.
	 */
	void drawDetail(uint key, uint slot, const byte *record);

	/**
	 * Display the roster bank starting at the given slot, distinguishing characters from hirelings.
	 */
	void drawRoster(uint bank);

	/**
	 * Unpack the six known-spell bytes into the displayed spell grid.
	 */
	void drawSpellGrid(const byte *record);

	/**
	 * Activate a restorable spell window using the menu palette and draw the character's spells.
	 */
	void openSpellBook(const byte *record);

	/**
	 * Show the spell grid in a restorable window using the current play background.
	 */
	void openSpellTextWindow(const byte *record);

	/**
	 * Close an outstanding spell window and reactivate the main text window.
	 */
	void restoreSpellTextWindow();

private:
	uint16 _spellWindow = 0; ///< Text window handle for the open spell book.

	/**
	 * Draw six item slots at the given column using separate item and charge offsets in the record.
	 */
	void drawItems(const byte *record, uint firstItemOffset, uint firstChargeOffset, uint col);
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
