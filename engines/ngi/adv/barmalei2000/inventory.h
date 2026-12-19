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

#ifndef NGI_BARMALEI2000_INVENTORY_H
#define NGI_BARMALEI2000_INVENTORY_H

#include "common/array.h"
#include "common/str.h"

#include "ngi/adv/barmalei2000/game.h"

namespace NGI {

namespace Barmalei2000 {

/** The inventory strip (scene 965, Inventory_ctor 4173B0): 27 items on 4 pages, 5 show */
class Inventory {
public:
	enum {
		kItems = 27,
		kPages = 4
	};

	explicit Inventory(Game &game);

	/**
	 * Inventory_isHeldPicId (4170B0): the picture is one of the pictures that stand for a held
	 * item on a page
	 */
	bool isHeldPicture(int pictureId) const;
	/** Inventory_getIconPicture (4170F0): the picture of the item in the strip */
	PictureObject *iconPicture(int pictureId);
	/**
	 * Inventory_getHeldPicture (417190): the picture that follows the mouse while the item is
	 * held
	 */
	PictureObject *heldPicture(int pictureId);
	/** Inventory_indexOfHeldPic (4172F0), Inventory_iconIdOfHeldPic (417340) */
	int indexOfHeldPicture(int pictureId) const;
	int iconIdOfHeldPicture(int pictureId) const;
	/** Inventory_countOwned (417420): the number of slots up to the last item that is owned */
	int countOwned() const;
	/**
	 * Inventory_handleMessage (417450): the message of the mouse or of the click on the strip;
	 * true when it took it
	 */
	bool handleMessage(Message *message);
	/** Inventory_addItem (417AD0): the item goes into the strip; the take sound plays if announce */
	void addItem(int item, bool announce);
	/** Inventory_getHeld (417CB0): the picture of the item that the hero holds, none without */
	PictureObject *held() const;
	/** Inventory_compactSlots (417CD0) */
	void compactSlots();
	/** Inventory_dropHeld (417E60): the held item goes back into the strip (used: it is spent) */
	void dropHeld(bool used);
	/** Inventory_heldFlag (418020) */
	int heldFlag() const;
	/** Inventory_setItemState (418090): 0 not owned, 1 owned, 2 spent */
	void setItemState(int item, int state);
	int itemState(int item) const { return _states[item]; }
	/**
	 * Inventory_isArrowOrMarkerId (418180): the picture belongs to the strip (arrows, markers,
	 * items)
	 */
	bool isArrowOrMarker(int pictureId) const;
	/** Inventory_setPage (418200), Inventory_hideAll (4186D0), Inventory_resetPage (4187A0) */
	void setPage(int page);
	void hideAll();
	void resetPage();
	/** Inventory_getCursor (4187D0): the hand over the arrows of the strip, else the pointer */
	int cursor();
	/** Inventory_load (4188E0), Inventory_save (418A20): 27 little endian dwords */
	void load(const Common::String &fileName);
	void save(const Common::String &fileName);
	/** Inventory_getItemPicId (418B40): the picture of an item on a page (-1: the current page) */
	int itemPictureId(int item, int page = -1) const;

private:
	Game &_game;
	/** +0: the picture in a slot; +108: the item of a slot; +216: the state of an item */
	PictureObject *_pictures[kItems];
	int _items[kItems];
	int _states[kItems];
	/**
	 * +324: the held picture; +328: the first slot that shows; +332 and +336: the strip slides;
	 * +340: the page
	 */
	PictureObject *_held = nullptr;
	int _first = 0;
	int _slide = 0;
	int _slideRest = 0;
	int _page = -1;
};

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
