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

class Inn : public RosterMenu {
public:
	Inn() : RosterMenu("Inn") {}

	byte displayMode() const { return _displayMode; }

	bool isFinished() const { return _finished; }

	bool openParty(byte initialTown);

	bool selectedParty() const { return _selectedParty; }

	void setup(bool inGame, byte initialTown);

	void draw() override;

	bool msgFocus(const Graphics::Views::FocusMessage &msg) override;

	bool tick() override;

private:
	enum State { kList, kExitPrompt, kDetail, kSpellBook };
	State _state = kList;
	bool _inGame = false;
	uint _town = 0;
	uint _bank = 0;
	uint _slot = 0;
	char _exitCursor = ' ';
	bool _selectedParty = false;
	bool _finished = false;
	byte _displayMode = 0;

	void cancelSelection();

	uint countBank(uint firstSlot, uint lastSlot) const;

	void detailKey(int key);

	void drawRoster();

	void drawScreen();

	void finish(bool selected);

	bool isSelected(uint slot) const;

	void listKey(int key);

	void refresh();

	void stepExitCursor();
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
