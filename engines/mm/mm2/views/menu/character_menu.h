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

#include "mm/mm2/gfx/images.h"
#include "mm/mm2/views/menu/roster_menu.h"

namespace MM {
namespace MM2 {
namespace Views {

/**
 * Dispatches the character management commands before play.
 */
class CharacterMenu : public RosterMenu {
public:
	uint32 keymaps() const override { return KBMODE_MENU2; }

	/**
	 * Register the character management menu.
	 */
	CharacterMenu() : RosterMenu("CharacterMenu") {}

	/**
	 * Draw the options and book animation unless about to enter play.
	 */
	void draw() override;

	/**
	 * Resume the books after a child closes or defer entry into play when the inn returned a party.
	 */
	bool msgFocus(const Graphics::Views::FocusMessage &msg) override;

	/**
	 * Enter play if pending, otherwise dispatch menu actions between animation frames.
	 */
	bool tick() override;

private:
	Gfx::ImageResource _book;  ///< Image resource for the animated book.
	uint _bookFrame = 0;       ///< Book frame to draw on the menu.
	bool _returning = false;   ///< Focus is returning from a character management screen.
	bool _townPending = false; ///< A town selection remains to be handled on return.
	bool _enterPlay = false;   ///< Leave character management for exploration.

	/**
	 * Draw the current book frame when present.
	 */
	void drawBooks();

	/**
	 * Paint the fixed character menu labels and background.
	 */
	void drawStatic();

	/**
	 * Open the inn and request a party check when focus returns.
	 */
	void goToTown();

	/**
	 * Cycle through five book frames and schedule the next update.
	 */
	void nextFrame();

	/**
	 * Push a roster screen and mark the next focus event as a return.
	 */
	void openChild(const char *name);
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
