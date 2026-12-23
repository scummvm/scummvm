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

#ifndef MM_MM2_VIEWS_MENU_CHARACTER_CREATION_H
#define MM_MM2_VIEWS_MENU_CHARACTER_CREATION_H

#include "mm/mm2/data/characters.h"
#include "mm/mm2/gfx/images.h"
#include "mm/mm2/views/menu/roster_menu.h"

namespace MM {
namespace MM2 {
namespace Views {

class CharacterCreation : public RosterMenu {
public:
	CharacterCreation() : RosterMenu("CharacterCreation") {}

	void draw() override;

	bool msgFocus(const Graphics::Views::FocusMessage &msg) override;

	bool tick() override;

private:
	enum State { kThrowing, kChoose, kExchange, kRace, kAlignment, kSex, kName };
	Gfx::ImageResource _throw;
	State _state = kChoose;
	uint _throwFrame = 0;
	Data::CharacterRoll _roll;
	bool _rolled = false;
	byte _classId = 0;
	byte _race = 0;
	byte _alignment = 0;
	byte _sex = 0;
	uint _exchangeStat = 0;

	void choose(int key);

	void chooseAlignment(int key);

	void chooseRace(int key);

	void chooseSex(int key);

	void drawOptions();

	void drawRolled();

	void drawThrow(uint imageIndex);

	void finishName(const Common::String &name);

	void rollAttributes();

	void startThrow();

	void stepThrow();
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
