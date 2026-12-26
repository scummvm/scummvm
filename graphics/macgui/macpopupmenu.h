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

#ifndef GRAPHICS_MACGUI_MACPOPUPMENU_H
#define GRAPHICS_MACGUI_MACPOPUPMENU_H

#include "common/hashmap.h"

#include "graphics/macgui/macmenu.h"

namespace Graphics {

/** A menu of System 7 which opens at any place, while the mouse button is down. */
class MacPopUp : public MacMenu {
public:
	/** @param items In the format of the Menu Manager, separated by semicolons or returns */
	MacPopUp(MacWindowManager *wm, const Common::String &items);

	void appendItems(const Common::String &items);
	/** The items are counted from 1. Returns nullptr if there is none. */
	MacMenuItem *getItem(int item) const;
	/** @param icon The 32 rows of an ICON resource, empty for none */
	void setIcon(int item, const Common::Array<uint32> &icon) { _icons[item] = icon; }

	/**
	 * Show the menu until the button is released.
	 * @param item	The one which is placed at this position, 0 for the first one
	 * @return The selected item, 0 if there is none
	 */
	int run(int x, int y, int item);

private:
	bool hasIcon(int item) const { return _icons.contains(item) && _icons[item].size() == 32; }
	int getItemHeight(int item) const;
	Common::Rect getItemRect(int item) const;	// Empty if it is not visible
	int getItemAt(const Common::Point &pos) const;
	void scroll(const Common::Point &pos);
	void drawPopUp();
	void drawItem(int item, const Common::Rect &r);
	void drawArrow(const Common::Rect &r, bool up);

	Common::HashMap<int, Common::Array<uint32> > _icons;
	ManagedSurface _background;
	Common::Rect _rect;		// Of the items, also of those which are not on the screen
	Common::Rect _visible;
	int _selected = 0;
};

} // End of namespace Graphics
#endif
