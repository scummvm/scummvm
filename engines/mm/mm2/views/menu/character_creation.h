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
private:
	enum State { kThrowing, kChoose, kExchange, kRace, kAlignment, kSex, kName };
	enum AfterThrow { kShowRoll, kShowScreen };
	Gfx::ImageResource _throw;
	State _state = kChoose;
	AfterThrow _afterThrow = kShowRoll;
	uint _throwFrame = 0;
	byte _stats[Data::kRollCount] = {};
	byte _originalStats[Data::kRollCount] = {};
	byte _eligible[Data::kClassCount] = {};
	byte _classId = 0;
	byte _race = 0;
	byte _alignment = 0;
	byte _sex = 0;
	uint _exchangeStat = 0;

	void rollAttributes();
	void drawOptions();
	void drawRolled(bool showEligible);
	void redrawScreen();
	void startThrow(AfterThrow after);
	void stepThrow();
	void choose(int key);
	void chooseRace(int key);
	void chooseAlignment(int key);
	void chooseSex(int key);
	void finishName(const Common::String &name);
	void restoreStats();
public:
	CharacterCreation() : RosterMenu("CharacterCreation") {}

	bool msgFocus(const Graphics::Views::FocusMessage &msg) override;
	void draw() override {}
	bool tick() override;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
