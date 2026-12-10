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

class CharacterSheet {
	uint16 _spellWindow = 0;
	void drawItems(const byte *record, uint firstItemOffset, uint firstChargeOffset, uint col);
	void drawSpellGrid(const byte *record);
public:
	void drawRoster(uint bank, uint filter);
	void drawDetail(uint key, uint slot, const byte *record);
	void openSpellTextWindow(const byte *record);
	void restoreSpellTextWindow();
	void openSpellBook(const byte *record);
	void closeSpellBook(bool inPlay);
};

}
}
}

#endif
