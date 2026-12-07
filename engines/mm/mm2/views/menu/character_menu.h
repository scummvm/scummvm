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


#ifndef MM_MM2_VIEWS_MENU_CHARACTER_MENU_H
#define MM_MM2_VIEWS_MENU_CHARACTER_MENU_H

#include "mm/mm2/formats/images.h"
#include "mm/mm2/views/menu/menu_view.h"

namespace MM {
namespace MM2 {
namespace Views {

class CharacterMenu : public MenuView {
private:
	Formats::ImageResource _book;
	uint _bookFrame = 0;
	bool _returning = false;
	bool _townPending = false;
	bool _enterPlay = false;

	void drawStatic();
	void drawBooks();
	void nextFrame();
	void openChild(const char *name);
	void goToTown();
public:
	CharacterMenu() : MenuView("CharacterMenu") {}

	bool msgFocus(const Graphics::Views::FocusMessage &msg) override;
	void draw() override;
	bool tick() override;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
