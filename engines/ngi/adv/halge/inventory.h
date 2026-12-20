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

#ifndef NGI_HALGE_INVENTORY_H
#define NGI_HALGE_INVENTORY_H

#include "common/str.h"

#include "ngi/adv/halge/game.h"

namespace NGI {

namespace Halge {

/** The strip of the status bar (Inventory_ctor 4072E0): 109 items on 4 pages */
class Inventory {
public:
	enum {
		kItems = 109,
		kPages = 4,
		/** The status scene that holds the strip */
		kBarScene = 117
	};

	explicit Inventory(Game &game);

	/** Inventory_isHeldPicId (407070): the picture is the picture of an empty slot of a page */
	bool isHeldPicture(int pictureId) const;
	/** Inventory_getIconPicture (4070A0): the item picture of the page with this icon id */
	PictureObject *iconPicture(int pictureId);
	/** Inventory_getHeldPicture (407120): the picture that follows the mouse while the item is held */
	PictureObject *heldPicture(int pictureId);
	/** Inventory_indexOfHeldPic (407240), Inventory_iconIdOfHeldPic (407280) */
	int indexOfHeldPicture(int pictureId) const;
	int iconIdOfHeldPicture(int pictureId) const;
	/** Inventory_hideAllIcons (407330): every slot is empty, the icons leave the strip */
	void hideAllIcons();
	/** Inventory_setCarryFlag (4073B0), Inventory_setScrollFlag (4073C0) */
	void setCarryFlag(bool flag) { _carry = flag; }
	void setScrollFlag(bool flag) { _scroll = flag; }
	/** Inventory_showPicture (4073D0): a picture of the bar scene shows at 0, 0 or leaves */
	void showPicture(int pictureId, bool show);
	/** Inventory_setCompass (407420), Inventory_moveCompassNeedle (4074C0) */
	void setCompass(bool on);
	void moveCompassNeedle(int x, int y);
	/** Inventory_countOwned (407520): the number of slots up to the last item that is owned */
	int countOwned() const;
	/** Inventory_handleMessage (407540): true when the message was a click on the strip */
	bool handleMessage(Message *message);
	/** Inventory_addItem (407BC0): the item goes into the strip, the take sound with announce */
	void addItem(int item, bool announce);
	/** Inventory_getHeld (407D50) */
	PictureObject *held() const { return _held; }
	/** Inventory_compactSlots (407D60): the empty slots are filled from the right */
	void compactSlots();
	/** Inventory_dropHeld (407E90): the held item goes back into the strip (used: it is spent) */
	void dropHeld(bool used);
	/** Inventory_heldFlag (408040) */
	int heldFlag() const;
	/** Inventory_setItemState (4080A0): 0 not owned, 1 owned, 2 spent */
	void setItemState(int item, int state);
	int itemState(int item) const { return _states[item]; }
	/** Inventory_isArrowOrMarkerId (408160) */
	bool isArrowOrMarker(int pictureId) const;
	/** Inventory_setPage (4081C0), Inventory_hideAll (408650), Inventory_resetPage (4086F0) */
	void setPage(int page);
	void hideAll();
	void resetPage();
	/** Inventory_getCursor (408710): the hand over the arrows, else the pointer (a CursorKind) */
	int cursor();
	/** Inventory_load (4087E0), Inventory_save (4088E0): 109 dwords */
	void load(const Common::String &fileName, const Common::String &gameFileName = Common::String());
	void save(const Common::String &fileName);
	/** Inventory_getItemPicId (4089E0): the held picture of an item on a page (-1: current) */
	int itemPictureId(int item, int page = -1) const;
	/** The picture 2914 of the strip is clicked and its item used up */
	void clickSlot7();

	/** this[0]: the picture in a slot: the empty slot of the page or the icon of an item */
	PictureObject *_pictures[kItems];
	/** this[109]: the item of a slot, -1 for none */
	int _items[kItems];
	/** this[218]: the state of an item */
	int _states[kItems];
	/** word_4F93C0: the picture of an item that follows the mouse, by page */
	int16 _heldPictures[kPages][kItems];
	/** this[327]: the held picture; this[328]: the first slot that shows */
	PictureObject *_held = nullptr;
	int _first = 0;
	/** this[329]: an item may be taken from the strip; this[330]: the strip scrolls to a new item */
	bool _carry = false;
	bool _scroll = false;
	/** this[331]: the compass shows */
	bool _compass = false;
	/** this[332]: the strip slides (1 right, -1 left); this[333]: the slides that follow */
	int _slide = 0;
	int _slideRest = 0;
	/** this[334]: the page */
	int _page = -1;
	/** dword_501700: the step of the slide that goes on */
	int _slideStep = 0;
	/** dword_501704: the scene that was the current one when the strip was clicked */
	Scene *_backScene = nullptr;

private:
	/** The message of the kind goes to the handler of the game itself and is deleted */
	void postGlobal(int kind);

	Game &_game;
};

} // End of namespace Halge

} // End of namespace NGI

#endif
