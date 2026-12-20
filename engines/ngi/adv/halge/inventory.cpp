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

#include "common/file.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/halge/inventory.h"

namespace NGI {

namespace Halge {

namespace {

enum {
	kMovementLeft = 122,
	kMovementRight = 125,
	/** The first slot, the width of a slot, the row of the slots, the place of a hidden picture */
	kFirstSlotX = 240,
	kSlotWidth = 71,
	kSlotY = 15,
	kHiddenX = -1000,
	kHiddenY = -1000,
	/** A picture left of this is hidden while the strip slides */
	kShownLeft = 169,
	/** The priorities of an item, of an empty slot and of the held picture */
	kItemDepth = 140,
	kSlotDepth = 150,
	kHeldDepth = 0,
	/** The messages of the sounds of the strip */
	kSoundTake = 464,
	kSoundDrop = 4598,
	kSoundUse = 4599,
	kSoundSwap = 462,
	/** The compass, its needle, the picture of the help button and the picture of the item 7 */
	kCompassPicture = 757,
	kNeedlePicture = 758,
	kHelpButton = 909,
	kSlot7Picture = 2914
};

// aXxxxwwww: the picture of an empty slot of each page
const int16 kSlotPictures[Inventory::kPages] = {120, 120, 120, 120};

// aXxxxwwww[4]: the picture that frames the strip of each page
const int16 kFramePictures[Inventory::kPages] = {119, 119, 119, 119};

// aYyyy: the animation of the two arrows of each page
const int16 kArrowIds[Inventory::kPages] = {121, 121, 121, 121};

// unk_4E5466: the pictures of the strip that stay away
const int16 kDecorations[] = {566, 1237, 1238, 1239, 1240, 949, 950, 952, 953, 954, 955, 956, 957};

// word_4E5464: the picture of the progress, by the number of towers that are done
const int16 kProgressPictures[] = {0, 566, 1237, 1238, 1239, 1240, 949, 950, 952, 953, 954, 955, 956, 957};

// aQq: the icon of an item in the strip, by page
const int16 kIcons[Inventory::kPages][Inventory::kItems] = {
	{
		81, 81, 127, 126, 118, 129, 128, 130, 131, 132, 133, 134, 135, 136, 137, 138,
		144, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159, 225,
		226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239, 240, 241,
		242, 243, 244, 245, 310, 311, 312, 313, 314, 315, 316, 317, 318, 319, 320, 321,
		322, 323, 324, 325, 378, 379, 377, 521, 426, 542, 543, 544, 545, 546, 194, 195,
		196, 197, 886, 887, 888, 1258, 1259, 1260, 1261, 1262, 1263, 1264, 1265, 1266, 1267, 1268,
		1269, 1270, 1271, 1272, 1273, 1274, 1275, 1276, 1277, 1278, 1279, 1280, 1281
	},
	{
		81, 81, 127, 126, 118, 129, 128, 130, 131, 132, 133, 134, 135, 136, 137, 138,
		144, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159, 225,
		226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239, 240, 241,
		242, 243, 244, 245, 310, 311, 312, 313, 314, 315, 316, 317, 318, 319, 320, 321,
		322, 323, 324, 325, 378, 379, 377, 521, 426, 542, 543, 544, 545, 546, 194, 195,
		196, 197, 886, 887, 888, 1258, 1259, 1260, 1261, 1262, 1263, 1264, 1265, 1266, 1267, 1268,
		1269, 1270, 1271, 1272, 1273, 1274, 1275, 1276, 1277, 1278, 1279, 1280, 1281
	},
	{
		81, 81, 127, 126, 118, 129, 128, 130, 131, 132, 133, 134, 135, 136, 137, 138,
		144, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159, 225,
		226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239, 240, 241,
		242, 243, 244, 245, 310, 311, 312, 313, 314, 315, 316, 317, 318, 319, 320, 321,
		322, 323, 324, 325, 378, 379, 377, 521, 426, 542, 543, 544, 545, 546, 194, 195,
		196, 197, 886, 887, 888, 1258, 1259, 1260, 1261, 1262, 1263, 1264, 1265, 1266, 1267, 1268,
		1269, 1270, 1271, 1272, 1273, 1274, 1275, 1276, 1277, 1278, 1279, 1280, 1281
	},
	{
		81, 81, 127, 126, 118, 129, 128, 130, 131, 132, 133, 134, 135, 136, 137, 138,
		144, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159, 225,
		226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239, 240, 241,
		242, 243, 244, 245, 310, 311, 312, 313, 314, 315, 316, 317, 318, 319, 320, 321,
		322, 323, 324, 325, 378, 379, 377, 521, 426, 542, 543, 544, 545, 546, 194, 195,
		196, 197, 886, 887, 888, 1258, 1259, 1260, 1261, 1262, 1263, 1264, 1265, 1266, 1267, 1268,
		1269, 1270, 1271, 1272, 1273, 1274, 1275, 1276, 1277, 1278, 1279, 1280, 1281
	}
};

// word_4F93C0: the picture of an item that follows the mouse, by page
const int16 kHeldPicturesInit[Inventory::kPages][Inventory::kItems] = {
	{
		81, 81, 127, 126, 118, 129, 128, 130, 131, 132, 133, 134, 135, 136, 137, 138,
		144, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159, 205,
		206, 207, 208, 209, 180, 211, 210, 212, 213, 214, 215, 216, 217, 218, 219, 220,
		221, 222, 223, 224, 292, 293, 294, 295, 296, 297, 298, 299, 300, 301, 302, 303,
		304, 305, 306, 307, 378, 379, 377, 165, 426, 542, 543, 544, 545, 546, 194, 195,
		196, 197, 928, 927, 898, 1258, 1259, 1260, 1261, 1262, 1263, 1264, 1265, 1266, 1267, 1268,
		1269, 1270, 1271, 1272, 1273, 1274, 1275, 1276, 1277, 1278, 1279, 1280, 1281
	},
	{
		111, 81, 127, 126, 118, 129, 128, 130, 131, 132, 133, 134, 135, 136, 137, 138,
		144, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159, 205,
		206, 207, 208, 209, 180, 211, 210, 212, 213, 214, 215, 216, 217, 218, 219, 220,
		221, 222, 223, 224, 292, 293, 294, 295, 296, 297, 298, 299, 300, 301, 302, 303,
		304, 305, 306, 307, 378, 379, 377, 165, 426, 542, 543, 544, 545, 546, 194, 195,
		196, 197, 928, 927, 898, 1258, 1259, 1260, 1261, 1262, 1263, 1264, 1265, 1266, 1267, 1268,
		1269, 1270, 1271, 1272, 1273, 1274, 1275, 1276, 1277, 1278, 1279, 1280, 1281
	},
	{
		111, 81, 127, 126, 118, 129, 128, 130, 131, 132, 133, 134, 135, 136, 137, 138,
		144, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159, 205,
		206, 207, 208, 209, 180, 211, 210, 212, 213, 214, 215, 216, 217, 218, 219, 220,
		221, 222, 223, 224, 292, 293, 294, 295, 296, 297, 298, 299, 300, 301, 302, 303,
		304, 305, 306, 307, 378, 379, 377, 165, 426, 542, 543, 544, 545, 546, 194, 195,
		196, 197, 928, 927, 898, 1258, 1259, 1260, 1261, 1262, 1263, 1264, 1265, 1266, 1267, 1268,
		1269, 1270, 1271, 1272, 1273, 1274, 1275, 1276, 1277, 1278, 1279, 1280, 1281
	},
	{
		111, 81, 127, 126, 118, 129, 128, 130, 131, 132, 133, 134, 135, 136, 137, 138,
		144, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159, 205,
		206, 207, 208, 209, 180, 211, 210, 212, 213, 214, 215, 216, 217, 218, 219, 220,
		221, 222, 223, 224, 292, 293, 294, 295, 296, 297, 298, 299, 300, 301, 302, 303,
		304, 305, 306, 307, 378, 379, 377, 165, 426, 542, 543, 544, 545, 546, 194, 195,
		196, 197, 928, 927, 898, 1258, 1259, 1260, 1261, 1262, 1263, 1264, 1265, 1266, 1267, 1268,
		1269, 1270, 1271, 1272, 1273, 1274, 1275, 1276, 1277, 1278, 1279, 1280, 1281
	}
};

// dword_4E5800: what the held item does when used; entry 0 is the word before the table
// (read for a picture that is no item)
const int kHeldFlags[Inventory::kItems + 1] = {
	83952896, 1, 0, 0, 1, 1, 0, 1, 0, 1, 0, 0, 1, 1, 1, 1,
	0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

// dword_4E59B4: the pixels of a step of a slide, 71 in all
const int kSlideSteps[6] = {20, 20, 20, 20, -10, 1};

// dword_501708, dword_50170C and dword_501720, dword_501724: the places of the two arrows
const int kLeftArrowX = 216;
const int kLeftArrowY = 44;
const int kRightArrowX = 677;
const int kRightArrowY = 43;

// g_barRect (0, 0, 800, 80): the area of the strip in the view of the bar
const int kBarWidth = 800;
const int kBarHeight = 80;

// dword_4E5800 at the item, the word before it for a picture that is no item
int heldFlagAt(int index) {
	return kHeldFlags[index + 1];
}

bool validPage(int page) {
	return static_cast<uint>(page) < static_cast<uint>(Inventory::kPages);
}

}

// Inventory_ctor (4072E0)
Inventory::Inventory(Game &game) : _game(game) {
	memcpy(_heldPictures, kHeldPicturesInit, sizeof(_heldPictures));

	for (int i = 0; i < kItems; i++) {
		_items[i] = -1;
		_pictures[i] = nullptr;
		_states[i] = 0;
	}

	_page = -1;
	setPage(0);
	_held = nullptr;
	_carry = false;
}

// the message goes to globalMessageHandler (46E370) and is deleted
void Inventory::postGlobal(int kind) {
	Message *message = new Message(0, kind, 0, 0, 0, 1, 0, 0, 0);

	Game::globalHandler(_game, message);
	delete message;
}

// Inventory_isHeldPicId (407070)
bool Inventory::isHeldPicture(int pictureId) const {
	for (int i = 0; i < kPages; i++) {
		if (kSlotPictures[i] == static_cast<int16>(pictureId))
			return true;
	}

	return false;
}

// Inventory_getIconPicture (4070A0)
PictureObject *Inventory::iconPicture(int pictureId) {
	if (!validPage(_page))
		_page = 0;

	for (int page = 0; page < kPages; page++) {
		for (int i = 0; i < kItems; i++) {
			if (kIcons[page][i] != static_cast<int16>(pictureId))
				continue;

			Scene *scene = _game.sceneById(kBarScene);

			return scene ? scene->pictureById(kIcons[_page][i], 0) : nullptr;
		}
	}

	return nullptr;
}

// Inventory_getHeldPicture (407120)
PictureObject *Inventory::heldPicture(int pictureId) {
	if (!validPage(_page))
		_page = 0;

	int index = 0;

	while (kIcons[_page][index] != static_cast<int16>(pictureId)) {
		if (++index >= kItems)
			return nullptr;
	}

	const int id = _heldPictures[_page][index];
	PictureObject *picture = _backScene ? _backScene->pictureById(id, 0) : nullptr;

	if (!picture) {
		// crash guard: the original takes the scenes and the source without a test
		PictureObject *source = _game._scene ? _game._scene->pictureById(id, 0) : nullptr;

		if (!source || !_backScene)
			return nullptr;

		picture = new PictureObject(source);
		_backScene->addPicture(picture);
	}

	const Common::Rect &view = g_ngi->_sceneRect;

	picture->setPos(view.left + 400, view.bottom);

	return picture;
}

// Inventory_indexOfHeldPic (407240)
int Inventory::indexOfHeldPicture(int pictureId) const {
	if (!validPage(_page))
		return -1;

	for (int i = 0; i < kItems; i++) {
		if (_heldPictures[_page][i] == static_cast<int16>(pictureId))
			return i;
	}

	return -1;
}

// Inventory_iconIdOfHeldPic (407280)
int Inventory::iconIdOfHeldPicture(int pictureId) const {
	const int index = indexOfHeldPicture(pictureId);

	return index > -1 ? kIcons[_page][index] : 0;
}

// Inventory_hideAllIcons (407330)
void Inventory::hideAllIcons() {
	Scene *scene = _game.sceneById(kBarScene);

	for (int i = 0; i < kItems; i++) {
		_items[i] = -1;
		_pictures[i] = nullptr;
		_states[i] = 0;

		PictureObject *picture = scene ? scene->pictureById(kIcons[0][i], 0) : nullptr;

		if (picture) {
			picture->setPos(kHiddenX, kHiddenY);
			picture->setHome(kHiddenX, kHiddenY);
		}
	}
}

// Inventory_showPicture (4073D0)
void Inventory::showPicture(int pictureId, bool show) {
	Scene *scene = _game.sceneById(kBarScene);
	PictureObject *picture = scene ? scene->pictureById(pictureId, 0) : nullptr;

	// crash guard: the original takes the picture without a test
	if (!picture)
		return;

	if (!show) {
		picture->setPos(kHiddenX, kHiddenY);

		return;
	}

	picture->setPos(0, 0);
	picture->_z = 2;
}

// Inventory_setCompass (407420): the bar scene is the current one meanwhile
void Inventory::setCompass(bool on) {
	Scene *scene = _game.sceneById(kBarScene);
	PictureObject *compass = scene ? scene->pictureById(kCompassPicture, 0) : nullptr;

	_compass = on;

	// crash guard: the original takes the pictures without a test
	if (!compass)
		return;

	if (on) {
		compass->setPos(77, 11);

		return;
	}

	compass->setPos(kHiddenX, kHiddenY);

	PictureObject *needle = scene->pictureById(kNeedlePicture, 0);

	if (needle)
		needle->setPos(kHiddenX, kHiddenY);
}

// Inventory_moveCompassNeedle (4074C0)
void Inventory::moveCompassNeedle(int x, int y) {
	if (!_compass)
		return;

	Scene *scene = _game.sceneById(kBarScene);
	PictureObject *needle = scene ? scene->pictureById(kNeedlePicture, 0) : nullptr;

	// crash guard: the original takes the picture without a test
	if (needle)
		needle->setPos(x, y);
}

// Inventory_countOwned (407520)
int Inventory::countOwned() const {
	int last = 0;

	for (int i = 0; i < kItems; i++) {
		if (_items[i] != -1)
			last = i;
	}

	return last + 1;
}

// Inventory_handleMessage (407540)
bool Inventory::handleMessage(Message *message) {
	const Common::Rect &view = g_ngi->_sceneRect;
	const int y = view.top - view.bottom + message->_y;
	bool result = false;

	switch (message->_cmd) {
	case 1001: {
		// the click: the scene of the bar is the current one while the click is handled
		_backScene = _game._scene;
		Scene *scene = _game.sceneById(kBarScene);

		_game._scene = scene;

		// PtInRect of g_barRect
		if (message->_x >= 0 && message->_x < kBarWidth && y >= 0 && y < kBarHeight && scene)
			result = scene->clickHit(message->_x, y) != 0;

		_game._scene = _backScene;
		break;
	}

	case 2001:
		// the mouse is read from the display
		if (_held) {
			message->_x = _game._mouse.x;
			message->_y = _game._mouse.y;
		}

	// fall through
	case 1006:
		if (_held)
			_held->setPos(message->_x + view.left + 1, message->_y + view.top + 1);

		break;

	case 1007: {
		// the arrows of the page stand at their places when they show
		Scene *scene = validPage(_page) ? _game.sceneById(kBarScene) : nullptr;
		AniObject *left = scene ? scene->aniById(kArrowIds[_page], 0) : nullptr;

		if (left && (left->_flags & 4)) {
			Ani::setStaticsAt(left, kLeftArrowX, kLeftArrowY, kMovementLeft, 0);
			left->_z = 20;

			AniObject *right = scene->aniById(kArrowIds[_page], 1);

			// crash guard: the original takes the animation without a test
			if (right) {
				Ani::setStaticsAt(right, kRightArrowX, kRightArrowY, kMovementRight, 0);
				right->_z = 20;
			}
		}

		break;
	}

	case 1008:
		// a step of the slide
		if (_slide) {
			for (int i = 0; i < kItems; i++) {
				// crash guard: the original takes the pictures without a test
				if (!_pictures[i])
					continue;

				const int x = _slide * kSlideSteps[_slideStep] + static_cast<int>(_pictures[i]->_x);

				_pictures[i]->setPos(x, x >= kShownLeft ? kSlotY : kHiddenY);
			}

			if (++_slideStep >= 6) {
				_first -= _slide;

				if (_slideRest) {
					_slideStep = 0;
					_slideRest--;
				} else {
					_slideStep = -1;
					_slide = 0;
				}
			}
		}

		break;

	case 2103: {
		const int id = static_cast<int16>(message->_parentId);

		// the ids of the arrows: 121, and the ones that the code of Barmaley Returns left in the test
		const bool arrow = id == 121 || id == 2768 || id == 2791 || id == 2792 || id == 2816;

		if (arrow) {
			int copy = 1;
			int movement = kMovementRight;

			if (message->_param) {
				if (message->_param != 1 || _slide)
					break;

				if (_first >= countOwned() - 1 - 5)
					break;

				_slideStep = 0;
				_slide = -1;
			} else {
				// crash guard: the original reads the first picture without a test
				if (_slide || !_pictures[0] || (_first <= 0 && static_cast<int>(_pictures[0]->_x) >= kFirstSlotX))
					break;

				movement = kMovementLeft;
				copy = 0;
				_slideStep = 0;
				_slide = 1;
			}

			Scene *scene = _game.sceneById(kBarScene);
			AniObject *ani = scene ? scene->aniById(kArrowIds[0], copy) : nullptr;

			// crash guard: the original takes the animation without a test
			if (ani)
				Ani::startAnim(ani, movement, 0);

			break;
		}

		if (id == kHelpButton) {
			if (_game._stage != 54 && _game._stage != 55)
				_game.openHelpFromBar();

			break;
		}

		if (isHeldPicture(id))
			break;

		for (int i = 0; i < kItems; i++) {
			// crash guard: the original takes the pictures without a test
			if (!_pictures[i] || static_cast<uint16>(_pictures[i]->_id) != static_cast<uint16>(id))
				continue;

			// the item that is held goes back, the one that was clicked is held (the message 4597
			// that the original sends to this function is not handled by it)
			dropHeld(false);

			if (_carry) {
				_held = heldPicture(id);

				if (_held)
					_held->_z = kHeldDepth;
			} else {
				_states[i] = 2;
			}

			Scene *scene = _game.sceneById(kBarScene);
			PictureObject *empty = scene ? scene->pictureById(kSlotPictures[_page], i) : nullptr;

			// crash guard: the original takes the picture without a test
			if (!empty)
				break;

			PictureObject *icon = _pictures[i];
			const int x = static_cast<int>(icon->_x);
			const int iconY = static_cast<int>(icon->_y);

			empty->setPos(x, iconY);
			empty->_z = kSlotDepth;
			empty->setHome(x, iconY);
			icon->setPos(kHiddenX, kHiddenY);
			icon->setHome(kHiddenX, kHiddenY);
			_pictures[i] = empty;
			postGlobal(kSoundSwap);
		}

		if (!_carry)
			compactSlots();

		break;
	}

	default:
		break;
	}

	return result;
}

// Inventory_addItem (407BC0)
void Inventory::addItem(int item, bool announce) {
	// crash guard: the original takes the scene, the page and the slots without a test
	Scene *scene = _game.sceneById(kBarScene);

	if (!scene || !validPage(_page) || item < 0 || item >= kItems)
		return;

	PictureObject *icon = scene->pictureById(kIcons[_page][item], 0);

	if (!icon || _states[item] == 1)
		return;

	_states[item] = 1;

	if (announce)
		postGlobal(kSoundTake);

	int slot = 0;

	while (!_pictures[slot] || static_cast<int16>(_pictures[slot]->_id) != kSlotPictures[_page]) {
		if (++slot >= kItems)
			return;
	}

	PictureObject *empty = _pictures[slot];

	icon->setPos(static_cast<int>(empty->_x), static_cast<int>(empty->_y));
	icon->setHome(static_cast<int>(icon->_x), static_cast<int>(icon->_y));
	icon->_z = kItemDepth;
	empty->setPos(kHiddenX, kHiddenY);
	empty->setHome(kHiddenX, kHiddenY);
	_pictures[slot] = icon;
	_items[slot] = item;

	if (_scroll && slot >= _first + 6) {
		_slide = -1;
		_slideStep = 0;
		_slideRest = slot - _first - 6;
	}
}

// Inventory_compactSlots (407D60)
void Inventory::compactSlots() {
	Scene *scene = _game.sceneById(kBarScene);

	// crash guard: the original takes the scene, the page and the slots without a test
	if (!scene || !validPage(_page))
		return;

	for (int i = 0; i < kItems; i++) {
		PictureObject *empty = _pictures[i];

		if (!empty || static_cast<int16>(empty->_id) != kSlotPictures[_page])
			continue;

		// the slot is empty: the next slot with an item comes in
		bool moved = false;

		if (i < kItems - 1) {
			int next = i + 1;

			while (_pictures[next] && static_cast<int16>(_pictures[next]->_id) == kSlotPictures[_page]) {
				if (++next >= kItems)
					break;
			}

			if (next < kItems && _pictures[next]) {
				PictureObject *placeholder = scene->pictureById(kSlotPictures[_page], next);
				PictureObject *icon = _pictures[next];

				// crash guard: the original takes the picture without a test
				if (!placeholder)
					return;

				placeholder->setPos(static_cast<int>(icon->_x), static_cast<int>(icon->_y));
				placeholder->_z = kSlotDepth;
				placeholder->setHome(static_cast<int>(icon->_x), static_cast<int>(icon->_y));
				icon->setPos(static_cast<int>(empty->_x), static_cast<int>(empty->_y));
				icon->setHome(static_cast<int>(icon->_x), static_cast<int>(icon->_y));
				empty->setPos(kHiddenX, kHiddenY);
				empty->setHome(kHiddenX, kHiddenY);
				_pictures[i] = icon;
				_items[i] = _items[next];
				_items[next] = -1;
				_pictures[next] = placeholder;
				moved = true;
			}
		}

		if (!moved) {
			_items[i] = -1;

			return;
		}
	}
}

// Inventory_dropHeld (407E90): the held picture stays in its scene
void Inventory::dropHeld(bool used) {
	if (!_held)
		return;

	const int index = indexOfHeldPicture(_held->_id);

	if (used) {
		if (heldFlagAt(index))
			postGlobal(kSoundUse);

		// crash guard: the original writes the state of the item -1
		if (index >= 0)
			_states[index] = 2;

		compactSlots();
	} else {
		// crash guard: the original writes the state of the item -1
		if (index >= 0) {
			_states[index] = 0;
			addItem(index, false);
		}

		postGlobal(kSoundDrop);
	}

	// the message 111142 that the original sends to Inventory_handleMessage is not handled by it
	_held = nullptr;
}

// Inventory_heldFlag (408040)
int Inventory::heldFlag() const {
	if (!_held)
		return 0;

	return heldFlagAt(indexOfHeldPicture(_held->_id));
}

// Inventory_setItemState (4080A0)
void Inventory::setItemState(int item, int state) {
	if (item < 0 || item >= kItems)
		return;

	_states[item] = state;

	if (state != 2)
		return;

	int slot = 0;

	while (item != _items[slot]) {
		if (++slot >= kItems)
			return;
	}

	// the item leaves its slot, the slot gets its picture of an empty slot
	Scene *scene = _game.sceneById(kBarScene);
	PictureObject *empty = scene && validPage(_page) ? scene->pictureById(kSlotPictures[_page], slot) : nullptr;

	// crash guard: the original takes the pictures without a test
	if (!empty || !_pictures[slot])
		return;

	PictureObject *icon = _pictures[slot];

	empty->setPos(static_cast<int>(icon->_x), static_cast<int>(icon->_y));
	empty->_z = kSlotDepth;
	empty->setHome(static_cast<int>(icon->_x), static_cast<int>(icon->_y));
	icon->setPos(kHiddenX, kHiddenY);
	icon->setHome(kHiddenX, kHiddenY);
	_pictures[slot] = empty;
	compactSlots();
}

// Inventory_isArrowOrMarkerId (408160)
bool Inventory::isArrowOrMarker(int pictureId) const {
	const int16 id = static_cast<int16>(pictureId);

	for (int i = 0; i < kPages; i++) {
		if (kFramePictures[i] == id || kSlotPictures[i] == id)
			return true;
	}

	for (int i = 0; i < kItems; i++) {
		if (_pictures[i] && static_cast<int16>(_pictures[i]->_id) == id)
			return true;
	}

	return false;
}

// Inventory_setPage (4081C0)
void Inventory::setPage(int page) {
	Scene *scene = _game.sceneById(kBarScene);

	// crash guard: the original takes the scene and its pictures without a test
	if (!scene)
		return;

	if (!validPage(page))
		page = 0;

	_page = page;

	PictureObject *help = scene->pictureById(kHelpButton, 0);

	if (help) {
		help->setPos(14, -15);
		help->_z = 40;
	}

	PictureObject *hidden = scene->pictureById(1113, 0);

	if (hidden)
		hidden->setPos(kHiddenX, kHiddenY);

	hidden = scene->pictureById(976, 0);

	if (hidden)
		hidden->setPos(kHiddenX, kHiddenY);

	for (uint i = 0; i < ARRAYSIZE(kDecorations); i++) {
		hidden = scene->pictureById(kDecorations[i], 0);

		if (hidden)
			hidden->setPos(-100000, -100000);
	}

	PictureObject *progress = scene->pictureById(kProgressPictures[MIN<int>(_game._progress, ARRAYSIZE(kProgressPictures) - 1)], 0);

	// crash guard: the original takes the picture without a test
	if (progress) {
		progress->setPos(684, -31);
		progress->_z = 2;
	}

	PictureObject *model = scene->pictureById(kSlotPictures[page], 0);

	for (int i = 0; i < kPages; i++) {
		PictureObject *frame = scene->pictureById(kFramePictures[i], 0);

		// crash guard: the original takes the picture without a test
		if (!frame)
			continue;

		frame->setPos(0, 0);
		frame->_z = 50;
		frame->setHome(0, 0);
	}

	int x = kFirstSlotX;

	for (int i = 0; i < kItems; i++, x += kSlotWidth) {
		PictureObject *empty = scene->pictureById(kSlotPictures[_page], i);

		if (!empty) {
			// crash guard: the original copies the model without a test
			if (!model)
				continue;

			empty = new PictureObject(model);
			scene->addPicture(empty);
		}

		PictureObject *current = _pictures[i];

		if (current && !isHeldPicture(current->_id)) {
			// an item: the icon of the same item on the new page comes in
			current->setHome(kHiddenX, kHiddenY);
			current->setPos(kHiddenX, kHiddenY);

			PictureObject *icon = nullptr;

			for (int row = 0; row < kPages && !icon; row++) {
				for (int index = 0; index < kItems; index++) {
					if (kIcons[row][index] == static_cast<int16>(current->_id)) {
						icon = scene->pictureById(kIcons[_page][index], 0);
						break;
					}
				}
			}

			// crash guard: the original takes the icon without a test
			if (!icon) {
				_pictures[i] = current;

				continue;
			}

			_pictures[i] = icon;
			icon->setHome(x, kSlotY);
			icon->setPos(x, kSlotY);
			icon->_z = kItemDepth;
			empty->setHome(kHiddenX, kHiddenY);
			empty->setPos(kHiddenX, kHiddenY);
			empty->_z = kSlotDepth;
			continue;
		}

		if (current) {
			// the empty slot goes away, the same one comes back below
			current->setHome(kHiddenX, kSlotY);
			current->setPos(kHiddenX, kSlotY);
		}

		_pictures[i] = empty;
		empty->setHome(x, kSlotY);
		empty->setPos(x, kSlotY);
		empty->_z = kSlotDepth;
	}

	_first = 0;

	AniObject *arrow = scene->aniById(kArrowIds[_page], 0);

	// crash guard: the original takes the arrow without a test
	if (arrow) {
		arrow->_shadowsOn = 0;
		Ani::setStaticsAt(arrow, kLeftArrowX, kLeftArrowY, kMovementLeft, 0);
		arrow->_z = 20;

		AniObject *second = scene->aniById(kArrowIds[_page], 1);

		if (!second) {
			second = new AniObject(arrow);
			scene->addStaticAni(second, true);
		}

		Ani::setStaticsAt(second, kRightArrowX, kRightArrowY, kMovementRight, 0);
		second->_z = 20;
		second->_shadowsOn = 0;
	}

	_slide = 0;
	_slideRest = 0;
}

// Inventory_hideAll (408650)
void Inventory::hideAll() {
	for (int i = 0; i < kItems; i++) {
		// crash guard: the original takes the pictures without a test
		if (_pictures[i])
			_pictures[i]->setPos(-3000, 0);
	}

	Scene *scene = _game.sceneById(kBarScene);

	if (!scene || !validPage(_page))
		return;

	AniObject *ani = scene->aniById(kArrowIds[_page], 0);

	if (ani)
		Ani::hide(ani);

	ani = scene->aniById(kArrowIds[_page], 1);

	if (ani)
		Ani::hide(ani);

	PictureObject *frame = scene->pictureById(kFramePictures[_page], 0);

	if (frame)
		frame->setPos(-3000, 0);
}

// Inventory_resetPage (4086F0)
void Inventory::resetPage() {
	const int page = _page;

	_page = -1;
	setPage(page);
}

// Inventory_getCursor (408710)
int Inventory::cursor() {
	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = _game._mouse.x;
	const int y = _game._mouse.y + view.top - view.bottom;
	Scene *scene = _game.sceneById(kBarScene);

	// crash guard: the original takes the page and the animations without a test
	if (!scene || !validPage(_page))
		return Barmalei::kCursorPointer;

	int objectId = 0;

	for (int copy = 0; copy < 2; copy++) {
		AniObject *ani = scene->aniById(kArrowIds[_page], copy);

		if (ani && scene->aniPixelAt(ani, x, y, objectId))
			return Barmalei::kCursorHand;
	}

	return Barmalei::kCursorPointer;
}

// Inventory_clickItemSlot7 (46FA70)
void Inventory::clickSlot7() {
	Scene *scene = _game.sceneById(kBarScene);
	PictureObject *picture = scene ? scene->pictureById(kSlot7Picture, 0) : nullptr;

	// crash guard: the original takes the picture without a test
	if (!picture)
		return;

	const Common::Rect &view = g_ngi->_sceneRect;
	Message message(0, 1001, static_cast<int>(picture->_x), view.bottom - view.top + static_cast<int>(picture->_y), 0, 1, 0, 0, 0);

	handleMessage(&message);
	dropHeld(true);
}

// Inventory_load (4087E0)
void Inventory::load(const Common::String &fileName, const Common::String &gameFileName) {
	Common::ScopedPtr<Common::SeekableReadStream> saved(g_system->getSavefileManager()->openForLoading(fileName));
	Common::File file;
	Common::SeekableReadStream *stream = saved.get();

	// an empty saved file is none (a recorded run answers so for a file that it does not hold)
	if ((!stream || !stream->size()) && file.open(Common::Path(gameFileName.empty() ? fileName : gameFileName)))
		stream = &file;

	if (!stream)
		return;

	for (int i = 0; i < kItems; i++) {
		setItemState(i, 2);
		setItemState(i, 0);

		const int state = stream->readSint32LE();

		// crash guard: the original reads past the end of the file
		if (stream->err() || stream->eos())
			break;

		_states[i] = state;

		if (state == 1) {
			_states[i] = 0;
			addItem(i, false);
		}
	}
}

// Inventory_save (4088E0)
void Inventory::save(const Common::String &fileName) {
	Common::ScopedPtr<Common::OutSaveFile> file(g_system->getSavefileManager()->openForSaving(fileName, false));

	if (!file)
		return;

	for (int i = 0; i < kItems; i++)
		file->writeSint32LE(_states[i]);
}

// Inventory_getItemPicId (4089E0)
int Inventory::itemPictureId(int item, int page) const {
	if (page == -1)
		page = _page;

	// crash guard: the original reads the table without a test
	if (!validPage(page) || item < 0 || item >= kItems)
		return 0;

	return _heldPictures[page][item];
}

} // End of namespace Halge

} // End of namespace NGI
