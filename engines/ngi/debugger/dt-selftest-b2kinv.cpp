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

#include "common/array.h"
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/ptr.h"
#include "common/savefile.h"
#include "common/stream.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;

typedef Barmalei2000::Inventory Strip;

struct Check {
	uint _done = 0;
	uint _failed = 0;

	void expect(bool condition, const char *what, int a = 0, int b = 0) {
		_done++;

		if (!condition) {
			_failed++;
			debug("DT b2kinv FAILED %s %d %d", what, a, b);
		}
	}
};

// the place of a picture
bool at(PictureObject *picture, int x, int y) {
	return picture && static_cast<int>(picture->_x) == x && static_cast<int>(picture->_y) == y;
}

int xOf(PictureObject *picture) {
	return picture ? static_cast<int>(picture->_x) : -99999;
}

int yOf(PictureObject *picture) {
	return picture ? static_cast<int>(picture->_y) : -99999;
}

int idOf(PictureObject *picture) {
	return picture ? picture->_id : -1;
}

bool handle(Strip &inventory, int cmd, int parent = 0, int x = 0, int y = 0, int param = 0) {
	Message message(parent, cmd, x, y, 0, 1, 0, 0, 0);

	message._param = param;

	return inventory.handleMessage(&message);
}

void ticks(Strip &inventory, int count) {
	for (int i = 0; i < count; i++)
		handle(inventory, 1008);
}

Common::Array<int> readStates(const char *name) {
	Common::Array<int> values;
	Common::ScopedPtr<Common::SeekableReadStream> stream(g_system->getSavefileManager()->openForLoading(name));

	if (!stream)
		return values;

	while (stream->pos() + 4 <= stream->size())
		values.push_back(stream->readSint32LE());

	return values;
}

// the items of the slots as text
Common::String slotText(const Strip &inventory) {
	Common::String text;

	for (int i = 0; i < Strip::kItems; i++)
		text += Common::String::format("%d ", inventory._items[i]);

	return text;
}

// the state of the strip after the load of 0000.inv: the items 7 and 9
void testLoaded(Strip &inventory, Barmalei::Scene *bar, Check &check) {
	for (int i = 0; i < Strip::kItems; i++)
		check.expect(inventory._states[i] == (i == 7 || i == 9 ? 1 : 0), "state after the load", i, inventory._states[i]);

	check.expect(inventory._page == 0 && inventory._first == 0 && inventory._slide == 0, "page, first and slide");
	check.expect(inventory._items[0] == 7 && inventory._items[1] == 9 && inventory._items[2] == -1 && inventory._items[26] == -1, "items of the slots", inventory._items[0], inventory._items[1]);
	check.expect(inventory.countOwned() == 2, "count owned", inventory.countOwned());

	// the icons of the items 7 and 9 stand in the first two slots, the empty slot after them
	check.expect(idOf(inventory._pictures[0]) == 2914 && at(inventory._pictures[0], 407, 14) && static_cast<int>(inventory._pictures[0]->_z) == 140, "icon of the item 7", xOf(inventory._pictures[0]), yOf(inventory._pictures[0]));
	check.expect(idOf(inventory._pictures[1]) == 2963 && at(inventory._pictures[1], 478, 14) && static_cast<int>(inventory._pictures[1]->_z) == 140, "icon of the item 9", xOf(inventory._pictures[1]), yOf(inventory._pictures[1]));
	check.expect(idOf(inventory._pictures[2]) == 2767 && at(inventory._pictures[2], 549, 14) && static_cast<int>(inventory._pictures[2]->_z) == 150, "empty slot 2", xOf(inventory._pictures[2]), yOf(inventory._pictures[2]));
	check.expect(idOf(inventory._pictures[26]) == 2767 && at(inventory._pictures[26], 407 + 71 * 26, 14), "empty slot 26", xOf(inventory._pictures[26]), yOf(inventory._pictures[26]));

	// the empty slot 0 went away, copy 2 of the picture is the one of the slot 2
	check.expect(at(bar->pictureById(2767, 0), -1000, -1000) && at(bar->pictureById(2767, 1), -1000, -1000), "empty slots 0 and 1 hidden");
	check.expect(bar->pictureById(2767, 2) == inventory._pictures[2] && bar->pictureById(2767, 26) == inventory._pictures[26], "the copies of the empty slot are the slots");

	// the marker of the page shows, the others wait
	check.expect(at(bar->pictureById(2765, 0), 333, 10) && at(bar->pictureById(2790, 0), -3333, 10) && at(bar->pictureById(2806, 0), -3333, 10) && at(bar->pictureById(2817, 0), -3333, 10), "markers of the pages");

	// the arrows of the page stand at 381, 44 and 774, 44
	AniObject *left = bar->aniById(2768, 0);
	AniObject *right = bar->aniById(2768, 1);

	check.expect(left && left->pivotX() == 381 && left->pivotY() == 44, "left arrow", left ? left->pivotX() : -1, left ? left->pivotY() : -1);
	check.expect(right && right->pivotX() == 774 && right->pivotY() == 44, "right arrow", right ? right->pivotX() : -1, right ? right->pivotY() : -1);
	check.expect(left && left->_shadowsOn == 0 && right && right->_shadowsOn == 0, "the arrows have no shadow");
}

// the tables: the pictures of a page
void testTables(Strip &inventory, Check &check) {
	check.expect(inventory.isHeldPicture(2767) && inventory.isHeldPicture(2789) && inventory.isHeldPicture(2804) && inventory.isHeldPicture(2818), "empty slot pictures");
	check.expect(!inventory.isHeldPicture(2766) && !inventory.isHeldPicture(2765) && !inventory.isHeldPicture(0), "pictures that are no empty slot");
	check.expect(inventory.isArrowOrMarker(2765) && inventory.isArrowOrMarker(2817) && inventory.isArrowOrMarker(2789), "markers and empty slots");
	check.expect(inventory.isArrowOrMarker(2914) && !inventory.isArrowOrMarker(2766) && !inventory.isArrowOrMarker(12345), "the icon in a slot");
	check.expect(inventory.itemPictureId(3, 0) == 3077 && inventory.itemPictureId(3, 1) == 3078 && inventory.itemPictureId(3, 2) == 3077 && inventory.itemPictureId(3, 3) == 3079, "held pictures of item 3");
	check.expect(inventory.itemPictureId(26) == 0 && inventory.itemPictureId(0) == 2770 && inventory.itemPictureId(0, -1) == 2770, "held pictures of the current page");
	check.expect(inventory.indexOfHeldPicture(3077) == 3 && inventory.indexOfHeldPicture(4436) == 10 && inventory.indexOfHeldPicture(9999) == -1, "index of a held picture");
	check.expect(inventory.iconIdOfHeldPicture(3077) == 3030 && inventory.iconIdOfHeldPicture(4436) == 2972 && inventory.iconIdOfHeldPicture(9999) == 0, "icon of a held picture");

	// the icon 3045 is the one of the item 3 on the page 1: on the page 0 the item 3 is found
	PictureObject *icon = inventory.iconPicture(3045);

	check.expect(idOf(icon) == 3030, "icon of the item on another page", idOf(icon));
	check.expect(inventory.iconPicture(1) == nullptr, "icon of no item");
}

// the file: the round trip and the item 16 that is spent
void testFile(Strip &inventory, Check &check) {
	inventory.save("dttest_inv.sav");

	Common::Array<int> values = readStates("dttest_inv.sav");
	bool same = values.size() == 27;

	// the independent expectation: owned items 7 and 9 only
	for (uint i = 0; i < values.size() && i < 27; i++)
		same = same && values[i] == (i == 7 || i == 9 ? 1 : 0);

	check.expect(same, "file after the save", values.size());

	// the item 16 spent: the file holds 1, the item 3 spent: 2
	inventory.setItemState(16, 2);
	inventory.setItemState(3, 2);
	inventory.save("dttest_inv.sav");
	values = readStates("dttest_inv.sav");
	same = values.size() == 27;

	for (uint i = 0; i < values.size() && i < 27; i++) {
		const int expected = i == 7 || i == 9 || i == 16 ? 1 : (i == 3 ? 2 : 0);

		same = same && values[i] == expected;
	}

	check.expect(same, "file with the items 3 and 16 spent", values.size());
	check.expect(inventory._states[16] == 2 && inventory._states[3] == 2, "the states stay");

	// the load of the file: item 16 comes back owned, item 3 spent, items 7 and 9 owned
	inventory.load("dttest_inv.sav");
	check.expect(inventory._states[16] == 1 && inventory._states[3] == 2 && inventory._states[7] == 1 && inventory._states[9] == 1 && inventory._states[0] == 0, "states after the load of the file", inventory._states[16], inventory._states[3]);
	check.expect(inventory.countOwned() == 3, "three items after the load", inventory.countOwned());
	debug("DT b2kinv slots after the file %s", slotText(inventory).c_str());
}

// the items come and go: states, slots and the slide that the sixth item starts
void testItems(Strip &inventory, Barmalei::Scene *bar, Check &check) {
	// the state of 0000.inv again
	inventory.load("0000.inv");
	check.expect(inventory._states[16] == 0 && inventory._states[3] == 0 && inventory._items[0] == 7 && inventory._items[1] == 9 && inventory.countOwned() == 2, "0000.inv again", inventory._items[0], inventory._items[1]);

	// the item 7 is spent: the item 9 moves to the first slot, the empty slot 1 is at 478
	inventory.setItemState(7, 2);
	check.expect(inventory._states[7] == 2 && inventory._items[0] == 9 && inventory._items[1] == -1, "item 7 spent", inventory._items[0], inventory._items[1]);
	check.expect(idOf(inventory._pictures[0]) == 2963 && at(inventory._pictures[0], 407, 14), "item 9 in the first slot", xOf(inventory._pictures[0]), yOf(inventory._pictures[0]));
	check.expect(idOf(inventory._pictures[1]) == 2767 && at(inventory._pictures[1], 478, 14) && static_cast<int>(inventory._pictures[1]->_z) == 150, "empty slot 1", xOf(inventory._pictures[1]), yOf(inventory._pictures[1]));
	check.expect(at(bar->pictureById(2914, 0), -1000, -1000), "the icon of the item 7 is away");
	check.expect(inventory.countOwned() == 1, "one item", inventory.countOwned());

	// a spent item is not added again
	inventory.addItem(7, false);
	check.expect(inventory._states[7] == 2 && inventory._items[1] == -1, "a spent item is not added", inventory._states[7]);

	// the item 7 is back
	inventory.setItemState(7, 0);
	inventory.addItem(7, true);
	check.expect(inventory._states[7] == 1 && inventory._items[0] == 9 && inventory._items[1] == 7, "item 7 is back", inventory._items[0], inventory._items[1]);
	check.expect(idOf(inventory._pictures[1]) == 2914 && at(inventory._pictures[1], 478, 14), "icon of the item 7 in the slot 1", xOf(inventory._pictures[1]), yOf(inventory._pictures[1]));

	// the items 1, 2, 3 go into the slots 2, 3, 4: no slide
	inventory.addItem(1, false);
	inventory.addItem(2, false);
	inventory.addItem(3, false);
	check.expect(inventory._items[2] == 1 && inventory._items[3] == 2 && inventory._items[4] == 3, "items 1, 2, 3 in the slots 2, 3, 4", inventory._items[2], inventory._items[3]);
	check.expect(idOf(inventory._pictures[2]) == 2793 && at(inventory._pictures[2], 549, 14), "icon of item 1", xOf(inventory._pictures[2]));
	check.expect(idOf(inventory._pictures[3]) == 2873 && at(inventory._pictures[3], 620, 14), "icon of item 2", xOf(inventory._pictures[3]));
	check.expect(idOf(inventory._pictures[4]) == 3030 && at(inventory._pictures[4], 691, 14), "icon of item 3", xOf(inventory._pictures[4]));
	check.expect(inventory._slide == 0 && inventory._slideRest == 0, "no slide for five items", inventory._slide);

	// a message of the tick without a slide changes nothing
	ticks(inventory, 2);
	check.expect(at(inventory._pictures[0], 407, 14) && at(inventory._pictures[4], 691, 14), "ticks without a slide");

	// the sixth item is in slot 5, 762, beyond the five that show: the strip slides left once
	inventory.addItem(4, false);
	check.expect(inventory._items[5] == 4 && idOf(inventory._pictures[5]) == 3037 && at(inventory._pictures[5], 762, 14), "item 4 in the slot 5", xOf(inventory._pictures[5]));
	check.expect(inventory._slide == -1 && inventory._slideStep == 0 && inventory._slideRest == 0 && inventory._first == 0, "slide to the left", inventory._slide, inventory._slideStep);

	// the steps are 20, 20, 20, 20, -10, 1: the slot 0 at 407; it hides below 336
	const int firstX[6] = {387, 367, 347, 327, 337, 336};
	const int firstY[6] = {14, 14, 14, -1000, 14, 14};
	const int fifthX[6] = {742, 722, 702, 682, 692, 691};

	for (int i = 0; i < 6; i++) {
		ticks(inventory, 1);
		check.expect(at(inventory._pictures[0], firstX[i], firstY[i]), "slot 0 in the slide", i, xOf(inventory._pictures[0]));
		check.expect(at(inventory._pictures[5], fifthX[i], 14), "slot 5 in the slide", i, xOf(inventory._pictures[5]));
	}

	check.expect(inventory._slide == 0 && inventory._first == 1 && inventory._slideStep == -1, "the slide is over", inventory._slide, inventory._first);
	check.expect(at(inventory._pictures[6], 833 - 71, 14), "the empty slot 6 moved with the strip", xOf(inventory._pictures[6]));
	check.expect(at(inventory._pictures[26], 407 + 71 * 26 - 71, 14), "the empty slot 26 moved with the strip", xOf(inventory._pictures[26]));

	ticks(inventory, 3);
	check.expect(inventory._first == 1 && at(inventory._pictures[0], 336, 14), "ticks after the slide");

	// the item that is owned and compacted away: the slot order of the items
	debug("DT b2kinv slots after the items %s", slotText(inventory).c_str());
}

// the arrows of the strip: 2103 of the arrow animations, 1007 puts them back
void testArrows(Strip &inventory, Barmalei::Scene *bar, Check &check) {
	// six items, the first slot is 1: the right arrow has nothing to show
	check.expect(inventory.countOwned() == 6 && inventory._first == 1, "six items, first 1", inventory.countOwned(), inventory._first);
	handle(inventory, 2103, 2768, 0, 0, 1);
	check.expect(inventory._slide == 0, "right arrow at the end", inventory._slide);

	// the copy 2 of the arrow is nothing
	handle(inventory, 2103, 2768, 0, 0, 2);
	check.expect(inventory._slide == 0, "arrow copy 2", inventory._slide);

	// the left arrow: the strip slides to the right
	AniObject *left = bar->aniById(2768, 0);
	AniObject *right = bar->aniById(2768, 1);

	handle(inventory, 2103, 2768, 0, 0, 0);
	check.expect(inventory._slide == 1 && inventory._slideStep == 0, "left arrow", inventory._slide, inventory._slideStep);
	check.expect(left && left->currMovement() && static_cast<uint16>(left->currMovement()->_id) == 866, "the left arrow runs 866");

	// during the slide the arrows do nothing
	handle(inventory, 2103, 2768, 0, 0, 1);
	handle(inventory, 2103, 2768, 0, 0, 0);
	check.expect(inventory._slide == 1 && inventory._slideStep == 0, "arrows during the slide", inventory._slide, inventory._slideStep);

	ticks(inventory, 6);
	check.expect(inventory._slide == 0 && inventory._first == 0, "slide to the right is over", inventory._slide, inventory._first);
	check.expect(at(inventory._pictures[0], 407, 14) && at(inventory._pictures[5], 762, 14) && at(inventory._pictures[1], 478, 14), "the strip is back", xOf(inventory._pictures[0]), xOf(inventory._pictures[5]));

	// the strip stands at its start: no slide to the right
	handle(inventory, 2103, 2768, 0, 0, 0);
	check.expect(inventory._slide == 0, "left arrow at the start", inventory._slide);

	// the right arrow: six items, first 0
	handle(inventory, 2103, 2768, 0, 0, 1);
	check.expect(inventory._slide == -1 && inventory._slideStep == 0, "right arrow", inventory._slide, inventory._slideStep);
	check.expect(right && right->currMovement() && static_cast<uint16>(right->currMovement()->_id) == 925, "the right arrow runs 925");
	ticks(inventory, 6);
	check.expect(inventory._slide == 0 && inventory._first == 1 && at(inventory._pictures[0], 336, 14), "slide to the left is over", inventory._first, xOf(inventory._pictures[0]));

	// 1007 puts the arrows at their places
	Ani::setStaticsAt(left, 10, 20, 866, 0);
	Ani::setStaticsAt(right, 30, 40, 925, 0);
	handle(inventory, 1007);
	check.expect(left->pivotX() == 381 && left->pivotY() == 44 && right->pivotX() == 774 && right->pivotY() == 44, "1007 puts the arrows back", left->pivotX(), right->pivotX());

	// hidden arrows stay where they are
	Ani::hide(left);
	Ani::setStaticsAt(right, 30, 40, 925, 0);
	Ani::hide(left);
	left->setPos(5, 6);
	handle(inventory, 1007);
	check.expect(left->pivotX() == 5 && right->pivotX() == 30, "1007 leaves hidden arrows", left->pivotX(), right->pivotX());
	Ani::setStaticsAt(left, 381, 44, 866, 0);
	Ani::setStaticsAt(right, 774, 44, 925, 0);

	// the strip goes back to the first slot
	inventory.setPage(inventory._page);
	check.expect(inventory._slide == 0 && inventory._slideRest == 0, "set page of the page resets the slide");
}

// the strip is clicked: the item is held, follows the mouse and goes back or is used up
void testClick(Game &game, Strip &inventory, Barmalei::Scene *bar, Check &check) {
	const Common::Rect &view = g_ngi->_sceneRect;

	// the strip first: the slot 1 holds the item 7 at 478, 14 after the slide of the earlier test
	inventory.setPage(0);
	inventory.resetPage();

	const int items = inventory._items[1];
	PictureObject *icon = inventory._pictures[1];

	check.expect(items == 7 && idOf(icon) == 2914, "the item 7 is in the slot 1", items, idOf(icon));

	if (!icon)
		return;

	// the click goes through the stage handler
	game._handler = [](Game &g, Message *message) {
		g._statusBar->_inventory->handleMessage(message);
	};

	// the pictures of the bar that are no part of the strip wait above the bar, as the setup of the
	// status bar leaves them
	for (uint i = 0; i < bar->_pictureObjects.size(); i++) {
		PictureObject *picture = bar->_pictureObjects[i];

		if (!inventory.isArrowOrMarker(picture->_id))
			picture->setPos(static_cast<int>(picture->_x), -100);
	}

	const int size = icon->getFullSize().x;
	const int x = 478 + size / 2;
	const int y = 14 + icon->getFullSize().y / 2;
	const uint before = game._scene ? game._scene->_pictureObjects.size() : 0;
	const bool took = handle(inventory, 1001, 0, x, view.bottom - view.top + y);

	check.expect(took, "the click on the icon hits", x, y);
	check.expect(inventory._held != nullptr, "the item is held");

	if (!inventory._held) {
		game._handler = Game::globalHandler;

		return;
	}

	check.expect(inventory._held->_id == 3451 && static_cast<int>(inventory._held->_z) == 0, "the held picture of the item 7", inventory._held->_id, static_cast<int>(inventory._held->_z));
	check.expect(inventory._backScene != nullptr, "the scene of the click");
	check.expect(idOf(inventory._pictures[1]) == 2767 && at(inventory._pictures[1], 478, 14) && static_cast<int>(inventory._pictures[1]->_z) == 150, "the slot has its empty picture", xOf(inventory._pictures[1]));
	check.expect(at(icon, -1000, -1000), "the icon is away", xOf(icon), yOf(icon));
	check.expect(inventory._states[7] == 1 && inventory._items[1] == 7, "the item stays owned and in its slot", inventory._states[7], inventory._items[1]);
	check.expect(inventory.held() == inventory._held && inventory.cursorForHeld() == Barmalei::kCursorHand, "cursor for the held item");
	check.expect(inventory.heldFlag() == 0, "flag of the item 7", inventory.heldFlag());

	// the mouse moves: the held picture is one off the mouse of the view
	game._mouse = Common::Point(300, 200);
	handle(inventory, 2001, 0, 1, 2);
	check.expect(at(inventory._held, 300 + view.left + 1, 200 + view.top + 1), "2001 reads the mouse", xOf(inventory._held), yOf(inventory._held));
	handle(inventory, 1006, 0, 50, 60);
	check.expect(at(inventory._held, 50 + view.left + 1, 60 + view.top + 1), "1006 uses the message", xOf(inventory._held), yOf(inventory._held));

	// the item goes back into the first empty slot, which is the slot 1
	PictureObject *held = inventory._held;

	(void)held;
	inventory.dropHeld(false);
	check.expect(!inventory._held && inventory.cursorForHeld() == Barmalei::kCursorPointer, "nothing is held");
	check.expect(inventory._states[7] == 1 && inventory._items[1] == 7 && idOf(inventory._pictures[1]) == 2914 && at(inventory._pictures[1], 478, 14) && static_cast<int>(inventory._pictures[1]->_z) == 140, "the item went back", idOf(inventory._pictures[1]), xOf(inventory._pictures[1]));
	check.expect(game._scene && game._scene->_pictureObjects.size() == before, "the held picture left the scene", before, game._scene ? game._scene->_pictureObjects.size() : 0);

	// the item 1 (slot 2) is held, then the item 2 (slot 3) is clicked: the first goes back
	handle(inventory, 1001, 0, 549 + 30, view.bottom - view.top + 14 + 30);
	check.expect(inventory._held && inventory._held->_id == 2820 && idOf(inventory._pictures[2]) == 2767, "the item 1 is held", inventory._held ? inventory._held->_id : -1, idOf(inventory._pictures[2]));
	handle(inventory, 1001, 0, 620 + 30, view.bottom - view.top + 14 + 30);
	check.expect(inventory._held && inventory._held->_id == 4292, "the item 2 is held instead", inventory._held ? inventory._held->_id : -1);
	check.expect(inventory._items[2] == 1 && idOf(inventory._pictures[2]) == 2793 && at(inventory._pictures[2], 549, 14) && inventory._states[1] == 1, "the item 1 is back in the slot 2", inventory._items[2], idOf(inventory._pictures[2]));
	check.expect(idOf(inventory._pictures[3]) == 2767 && at(inventory._pictures[3], 620, 14) && at(bar->pictureById(2873, 0), -1000, -1000), "the slot 3 is empty while the item 2 is held", idOf(inventory._pictures[3]), xOf(inventory._pictures[3]));
	inventory.dropHeld(false);
	check.expect(!inventory._held && inventory._items[3] == 2 && idOf(inventory._pictures[3]) == 2873 && at(inventory._pictures[3], 620, 14), "the item 2 is back in the slot 3", inventory._items[3], idOf(inventory._pictures[3]));
	check.expect(game._scene && game._scene->_pictureObjects.size() == before, "no held picture is left in the scene", before, game._scene ? game._scene->_pictureObjects.size() : 0);

	// the item 3 in the slot 4 is clicked and used: the state 2, the slots close up
	icon = inventory._pictures[4];
	check.expect(idOf(icon) == 3030 && inventory._items[4] == 3, "the item 3 is in the slot 4", idOf(icon), inventory._items[4]);

	const int sx = 691 + icon->getFullSize().x / 2;
	const int sy = 14 + icon->getFullSize().y / 2;

	handle(inventory, 1001, 0, sx, view.bottom - view.top + sy);
	check.expect(inventory._held && inventory._held->_id == 3077 && inventory.heldFlag() == 1, "the item 3 is held, flag 1", inventory._held ? inventory._held->_id : -1, inventory.heldFlag());

	inventory.dropHeld(true);
	check.expect(!inventory._held && inventory._states[3] == 2, "the item 3 is used up", inventory._states[3]);
	check.expect(inventory._items[0] == 9 && inventory._items[1] == 7 && inventory._items[2] == 1 && inventory._items[3] == 2 && inventory._items[4] == 4 && inventory._items[5] == -1, "the slots close up", inventory._items[4], inventory._items[5]);
	check.expect(idOf(inventory._pictures[4]) == 3037 && at(inventory._pictures[4], 691, 14) && idOf(inventory._pictures[5]) == 2767 && at(inventory._pictures[5], 762, 14), "the pictures close up", xOf(inventory._pictures[4]), xOf(inventory._pictures[5]));

	// a click outside of the strip
	check.expect(!handle(inventory, 1001, 0, 100, 100), "a click above the bar misses");
	check.expect(!handle(inventory, 1001, 0, 900, view.bottom - view.top + 20), "a click right of the bar misses");

	// a click inside the bar on nothing
	check.expect(!handle(inventory, 1001, 0, 5, view.bottom - view.top + 5), "a click on nothing misses");

	// the kind that the strip does not know
	check.expect(!handle(inventory, 1500) && !handle(inventory, 3000) && !handle(inventory, 1002), "other messages are not taken");

	game._handler = Game::globalHandler;
	debug("DT b2kinv slots after the click %s scene %d", slotText(inventory).c_str(), game._scene ? game._scene->_sceneId : -1);
}

// the pages: the icons of the other page, hide and reset
void testPages(Strip &inventory, Barmalei::Scene *bar, Check &check) {
	inventory.setItemState(3, 0);
	inventory.addItem(3, false);

	// the order of the items is now 9, 7, 1, 2, 4, 3
	check.expect(inventory._items[5] == 3 && idOf(inventory._pictures[5]) == 3030, "item 3 back in the slot 5", inventory._items[5], idOf(inventory._pictures[5]));

	// the page 1: the icons of the page and its empty slots, markers and arrows
	inventory.setPage(1);
	check.expect(inventory._page == 1 && inventory._first == 0 && inventory._slide == 0, "page 1", inventory._page);
	check.expect(idOf(inventory._pictures[0]) == 2963 + 1 && at(inventory._pictures[0], 407, 14), "icon of the item 9 on the page 1", idOf(inventory._pictures[0]), xOf(inventory._pictures[0]));
	check.expect(idOf(inventory._pictures[1]) == 2914 && at(inventory._pictures[1], 478, 14), "icon of the item 7 on the page 1", idOf(inventory._pictures[1]), xOf(inventory._pictures[1]));
	check.expect(idOf(inventory._pictures[2]) == 2793 && idOf(inventory._pictures[3]) == 2874 && idOf(inventory._pictures[4]) == 3052 && idOf(inventory._pictures[5]) == 3045, "icons of the items on the page 1", idOf(inventory._pictures[2]), idOf(inventory._pictures[3]));
	check.expect(idOf(inventory._pictures[6]) == 2789 && at(inventory._pictures[6], 833, 14) && static_cast<int>(inventory._pictures[6]->_z) == 150, "empty slot of the page 1", idOf(inventory._pictures[6]), xOf(inventory._pictures[6]));
	check.expect(static_cast<int>(inventory._pictures[0]->_z) == 140, "the icon has the priority 140");
	check.expect(at(bar->pictureById(2790, 0), 333, 10) && at(bar->pictureById(2765, 0), -3333, 10), "marker of the page 1");

	// the icons of the page 0 are away, the empty slots of the page 0 wait at -1000, 14
	check.expect(at(bar->pictureById(2963, 0), -1000, -1000) && at(bar->pictureById(2914, 0), 478, 14) && idOf(inventory._pictures[1]) == 2914, "icon of the item 9 on the page 0 is away", xOf(bar->pictureById(2963, 0)), yOf(bar->pictureById(2963, 0)));
	check.expect(at(bar->pictureById(2767, 7), -1000, 14), "the empty slot 7 of the page 0 waits", xOf(bar->pictureById(2767, 7)), yOf(bar->pictureById(2767, 7)));

	// the arrows of the page 1
	AniObject *left = bar->aniById(2791, 0);
	AniObject *right = bar->aniById(2791, 1);

	check.expect(left && right && left->pivotX() == 381 && left->pivotY() == 44 && right->pivotX() == 774 && right->pivotY() == 44, "arrows of the page 1", left ? left->pivotX() : -1, right ? right->pivotX() : -1);
	check.expect(right && right->_copyId == 1 && right->_shadowsOn == 0 && left->_shadowsOn == 0, "the second arrow is a copy", right ? right->_copyId : -1);
	check.expect(inventory.itemPictureId(3) == 3078 && inventory.indexOfHeldPicture(3078) == 3 && inventory.iconIdOfHeldPicture(3078) == 3045, "tables of the page 1");

	// hide all: the strip and the marker go away, the arrows are hidden
	inventory.hideAll();

	bool hidden = true;

	for (int i = 0; i < Strip::kItems; i++)
		hidden = hidden && at(inventory._pictures[i], -3000, 0);

	check.expect(hidden, "hide all: every slot at -3000, 0");
	check.expect(at(bar->pictureById(2790, 0), -3000, 0), "hide all: the marker", xOf(bar->pictureById(2790, 0)));
	check.expect(!(left->_flags & 4) && !(right->_flags & 4), "hide all: the arrows are hidden");

	// reset: the page is set up again
	inventory.resetPage();
	check.expect(inventory._page == 1 && at(inventory._pictures[0], 407, 14) && at(inventory._pictures[6], 833, 14) && at(bar->pictureById(2790, 0), 333, 10), "reset page", xOf(inventory._pictures[0]), xOf(inventory._pictures[6]));
	check.expect(left->pivotX() == 381 && (left->_flags & 4) && (right->_flags & 4), "reset page: the arrows are back");
	check.expect(idOf(inventory._pictures[0]) == 2964 && idOf(inventory._pictures[5]) == 3045, "reset page: the icons of the page 1", idOf(inventory._pictures[0]), idOf(inventory._pictures[5]));

	// a page that does not exist is the page 0; the same page changes nothing but the slide
	inventory.setPage(7);
	check.expect(inventory._page == 0 && idOf(inventory._pictures[0]) == 2963 && at(inventory._pictures[0], 407, 14) && idOf(inventory._pictures[6]) == 2767, "page 7 is page 0", inventory._page, idOf(inventory._pictures[0]));
	check.expect(at(bar->pictureById(2765, 0), 333, 10) && at(bar->pictureById(2790, 0), -3333, 10), "markers of the page 0 again");

	inventory._slide = 1;
	inventory._slideRest = 3;
	inventory.setPage(0);
	check.expect(inventory._slide == 0 && inventory._slideRest == 0 && at(inventory._pictures[0], 407, 14), "the same page resets the slide");

	// the cursor over the arrows
	Game *game = activeGame();
	const Common::Rect &view = g_ngi->_sceneRect;
	AniObject *arrow = bar->aniById(2768, 0);

	if (game && arrow) {
		// the hand shows over the pixels of the arrows: the area is what the arrows cover
		int minLeft = 9999;
		int maxLeft = -1;
		int minRight = 9999;
		int maxRight = -1;
		int minY = 9999;
		int maxY = -1;
		int hands = 0;

		for (int y = 0; y < 80; y++) {
			for (int x = 0; x < 800; x++) {
				game->_mouse = Common::Point(x, y + view.bottom - view.top);

				if (inventory.cursor() != Barmalei::kCursorHand)
					continue;

				hands++;
				minY = MIN(minY, y);
				maxY = MAX(maxY, y);

				if (x < 600) {
					minLeft = MIN(minLeft, x);
					maxLeft = MAX(maxLeft, x);
				} else {
					minRight = MIN(minRight, x);
					maxRight = MAX(maxRight, x);
				}
			}
		}

		debug("DT b2kinv hand pixels %d left %d..%d right %d..%d rows %d..%d", hands, minLeft, maxLeft, minRight, maxRight, minY, maxY);
		check.expect(hands > 0 && maxLeft >= minLeft && maxRight >= minRight, "hand over both arrows", hands);
		check.expect(minLeft >= 381 - 22 && maxLeft <= 381 + 22 && minRight >= 774 - 22 && maxRight <= 774 + 22, "the hand stays at the arrows", minLeft, maxRight);
		check.expect(minY >= 44 - 69 && maxY <= 44 + 69, "the hand rows", minY, maxY);

		// the pointer below the strip, and at the page marker
		game->_mouse = Common::Point(381, 300);
		check.expect(inventory.cursor() == Barmalei::kCursorPointer, "cursor far from the arrows", game->_mouse.x, game->_mouse.y);
		game->_mouse = Common::Point(600, view.bottom - view.top + 40);
		check.expect(inventory.cursor() == Barmalei::kCursorPointer, "cursor between the arrows", game->_mouse.x, game->_mouse.y);
	}
}

// Inventory_clickItemSlot7: the item 7 is clicked and used up
void testSlot7(Game &game, Strip &inventory, Check &check) {
	game._handler = [](Game &g, Message *message) {
		g._statusBar->_inventory->handleMessage(message);
	};

	check.expect(inventory._states[7] == 1, "the item 7 is owned before the click on the slot 7", inventory._states[7]);
	inventory.clickSlot7();
	debug("DT b2kinv clickSlot7: state %d held %d slots %s", inventory._states[7], inventory._held ? 1 : 0, slotText(inventory).c_str());
	// the item 7 is spent (its held flag is 0): the strip closes up: 9, 1, 2, 4, 3
	check.expect(!inventory._held && inventory._states[7] == 2, "item 7 used up by the click on the slot 7", inventory._states[7]);
	check.expect(inventory._items[0] == 9 && inventory._items[1] == 1 && inventory._items[2] == 2 && inventory._items[3] == 4 && inventory._items[4] == 3 && inventory._items[5] == -1, "the strip after the click on the slot 7", inventory._items[1], inventory._items[4]);
	game._handler = Game::globalHandler;
}

}

// dttest=b2kinv@3 with switches=-sc0: the inventory strip of Barmaley Returns
void selfTestB2kInventory() {
	Game *game = activeGame();
	Check check;

	if (!game || !game->_statusBar || !game->_status) {
		debug("DT b2kinv FAILED: no game");

		return;
	}

	Strip &inventory = *game->_statusBar->_inventory;
	Barmalei::Scene *bar = game->_status;

	check.expect(bar->_sceneId == 965, "the status scene is 965", bar->_sceneId);
	debug("DT b2kinv start slots %s page %d scene %d", slotText(inventory).c_str(), inventory._page, game->_scene ? game->_scene->_sceneId : -1);

	testLoaded(inventory, bar, check);
	testTables(inventory, check);
	testFile(inventory, check);
	testItems(inventory, bar, check);
	testArrows(inventory, bar, check);
	testClick(*game, inventory, bar, check);
	testPages(inventory, bar, check);
	testSlot7(*game, inventory, check);

	// the state that the picture shows: the items of the file 14 on the first page
	inventory.setPage(0);
	inventory.load("s14.inv");
	debug("DT b2kinv s14 slots %s slide %d", slotText(inventory).c_str(), inventory._slide);
	ticks(inventory, 6);
	debug("DT b2kinv checks %u failed %u", check._done, check._failed);

	// the picture of the strip: the action b2kshot takes it after the frames are shown
	if (ConfMan.hasKey("start_movie") && ConfMan.get("start_movie").contains("b2kshot")) {
		game->tick();
		game->tick();
		g_system->updateScreen();
		g_system->saveScreenshot();
	}
}

} // namespace DT
} // namespace NGI
