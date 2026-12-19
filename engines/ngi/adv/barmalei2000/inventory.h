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
		kPages = 4,
		/** The status scene that holds the strip */
		kBarScene = 965
	};

	explicit Inventory(Game &game);

	/**
	 * Inventory_isHeldPicId (4170B0): the picture is the picture of an empty slot of a page
	 */
	bool isHeldPicture(int pictureId) const;
	/** Inventory_getIconPicture (4170F0): the picture on this page of the item with the icon */
	PictureObject *iconPicture(int pictureId);
	/** Inventory_getHeldPicture (417190): the picture that follows the mouse while the item is held */
	PictureObject *heldPicture(int pictureId);
	/** Inventory_indexOfHeldPic (4172F0), Inventory_iconIdOfHeldPic (417340) */
	int indexOfHeldPicture(int pictureId) const;
	int iconIdOfHeldPicture(int pictureId) const;
	/** Inventory_countOwned (417420): the number of slots up to the last item that is owned */
	int countOwned() const;
	/** Inventory_handleMessage (417450): a mouse message or click on the strip; true when it hit it */
	bool handleMessage(Message *message);
	/** Inventory_addItem (417AD0): the item goes into the strip; the take sound plays if announce */
	void addItem(int item, bool announce);
	/** Inventory_getHeld (417CB0): the picture of the item that the hero holds, none without */
	PictureObject *held() const;
	/** Inventory_compactSlots (417CD0): the empty slots are filled from the right */
	void compactSlots();
	/** Inventory_dropHeld (417E60): the held item goes back into the strip (used: it is spent) */
	void dropHeld(bool used);
	/** Inventory_heldFlag (418020) */
	int heldFlag() const;
	/** Inventory_setItemState (418090): 0 not owned, 1 owned, 2 spent */
	void setItemState(int item, int state);
	int itemState(int item) const { return _states[item]; }
	/** Inventory_isArrowOrMarkerId (418180): the picture is part of the strip */
	bool isArrowOrMarker(int pictureId) const;
	/** Inventory_setPage (418200), Inventory_hideAll (4186D0), Inventory_resetPage (4187A0) */
	void setPage(int page);
	void hideAll();
	void resetPage();
	/** Inventory_getCursor (4187D0): the hand over the arrows of the strip, else the pointer */
	int cursor();
	/** Cursor_forHeldItem (456ED0): the hand while an item is held, else the pointer */
	int cursorForHeld() const;
	/**
	 * Inventory_clickItemSlot7 (456120): the item 7 of the first page is clicked and used up
	 */
	void clickSlot7();
	/** Inventory_load (4188E0), Inventory_save (418A20): 27 dwords, load also reads the game folder */
	void load(const Common::String &fileName, const Common::String &gameFileName = Common::String());
	void save(const Common::String &fileName);
	/** Inventory_getItemPicId (418B40): the picture of an item on a page (-1: the current page) */
	int itemPictureId(int item, int page = -1) const;

	/** word_4E0918: the picture an item has in the hand; a stage can change one */
	void setHeldPicture(int page, int item, int pictureId);

	/** +0: the picture in a slot: the empty slot of the page or the icon of an item */
	PictureObject *_pictures[kItems];
	/** +108: the item of a slot, -1 for none */
	int _items[kItems];
	/** +216: the state of an item */
	int _states[kItems];
	/** word_4E0918: the picture of an item that follows the mouse, by page */
	int16 _heldPictures[kPages][kItems];
	/** +324: the held picture; +328: the first slot that shows */
	PictureObject *_held = nullptr;
	int _first = 0;
	/** +332: the strip slides (1 to the right, -1 to the left); +336: the slides that follow */
	int _slide = 0;
	int _slideRest = 0;
	/** +340: the page */
	int _page = -1;
	/** g_slideStep: the step of the slide that goes on */
	int _slideStep = 0;
	/** g_barBackScene: the scene that was the current one when the strip was clicked */
	Scene *_backScene = nullptr;

private:
	/** The message of the kind goes to the handler of the game itself and is deleted */
	void postGlobal(int kind);
	/** The slots hold their pictures (the constructor made them) */
	bool ready() const;

	Game &_game;
};

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
