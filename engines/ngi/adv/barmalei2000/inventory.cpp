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
#include "ngi/adv/barmalei2000/inventory.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kMovementLeft = 866,
	kMovementRight = 925,
	/** The first slot, the width of a slot, the row of the slots, the place of a hidden picture */
	kFirstSlotX = 407,
	kSlotWidth = 71,
	kSlotY = 14,
	kHiddenX = -1000,
	kHiddenY = -1000,
	/** The slots that show at once, a picture left of this is hidden while the strip slides */
	kShownSlots = 5,
	kShownLeft = 336,
	/** The priorities of an item, of an empty slot and of the held picture */
	kItemDepth = 140,
	kSlotDepth = 150,
	kHeldDepth = 0,
	/** The messages of the sounds of the strip */
	kSoundTake = 4600,
	kSoundDrop = 4598,
	kSoundUse = 4599,
	kSoundPick = 4597,
	/** The icon of the item 7 on the first page */
	kSlot7Picture = 2914
};

// word_4CD6C8: the picture of an empty slot of each page
const int16 kSlotPictures[Inventory::kPages] = {2767, 2789, 2804, 2818};

// word_4CD6D0: the marker of each page, it shows at 333, 10 while the page is the current one
const int16 kPagePictures[Inventory::kPages] = {2765, 2790, 2806, 2817};

// aRZI (4CD6D8): the animation of the two arrows of each page
const int16 kArrowIds[Inventory::kPages] = {2768, 2791, 2792, 2816};

// word_4CD6E0: the icon of an item in the strip, by page
const int16 kIcons[Inventory::kPages][Inventory::kItems] = {
	{2766, 2793, 2873, 3030, 3037, 2883, 3076, 2914, 3032, 2963, 2972, 3042, 3031, 3033, 3034, 3269, 3040, 3039, 3444, 3488, 3910, 3914, 3032, 2963, 2972, 3035, 0},
	{2787, 2793, 2874, 3045, 3052, 2884, 3067, 2914, 3047, 2964, 2974, 3057, 3046, 3048, 3049, 3270, 3055, 3054, 3453, 3489, 3911, 3915, 3062, 2964, 2974, 3050, 0},
	{2766, 2793, 2875, 3030, 3037, 2885, 3067, 2914, 3032, 2965, 2975, 3042, 3031, 3033, 3034, 3269, 3040, 3039, 3444, 3490, 3912, 3916, 3062, 2965, 2975, 3065, 0},
	{2766, 2793, 2872, 3060, 3068, 2880, 3067, 2915, 3062, 2966, 2973, 3073, 3061, 3063, 3064, 3271, 3071, 3070, 3454, 3491, 3913, 3917, 3062, 2966, 2973, 3065, 0}
};

// word_4E0918: the picture of an item that follows the mouse, by page
const int16 kHeldPicturesInit[Inventory::kPages][Inventory::kItems] = {
	{2770, 2820, 4292, 3077, 3101, 4306, 3098, 3451, 3083, 3452, 4436, 3210, 3080, 3086, 3089, 3272, 3204, 3201, 3445, 3492, 3922, 3918, 3083, 3452, 4436, 3092, 0},
	{2788, 2820, 4294, 3078, 3102, 4308, 3098, 3451, 3084, 3452, 4436, 3211, 3081, 3087, 3090, 3273, 3205, 3202, 3455, 3493, 3923, 3919, 3083, 3452, 4436, 3093, 0},
	{2770, 2820, 2875, 3077, 3101, 2885, 3098, 3451, 3083, 3452, 4436, 3210, 3080, 3086, 3089, 3272, 3204, 3201, 3445, 3494, 3924, 3920, 3083, 3452, 4436, 3092, 0},
	{2770, 2820, 4293, 3079, 3103, 4307, 3099, 3451, 3085, 3452, 4436, 3212, 3082, 3088, 3091, 3274, 3206, 3203, 3456, 3495, 3925, 3921, 3085, 3452, 4436, 3094, 0}
};

// dword_4CD7B4: what the held item does when it is used, by item; the first entry is the word
// before dword_4CD7B8, which the original reads for a picture that is no item
const int kHeldFlags[Inventory::kItems + 1] = {
	3065,
	1, 0, 0, 1, 1, 0, 1, 0, 1, 0, 0, 1, 1, 1, 1, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

// dword_4CD828: the pixels of a step of a slide, 71 in all
const int kSlideSteps[6] = {20, 20, 20, 20, -10, 1};

// dword_4EA6C8, dword_4EA6CC and dword_4EA6D0, dword_4EA6D4: the places of the two arrows
const int kLeftArrowX = 381;
const int kRightArrowX = 774;
const int kArrowY = 44;

// g_barRect (0, 0, 800, 80): the area of the strip in the view of the bar
const int kBarWidth = 800;
const int kBarHeight = 80;

// dword_4CD7B8 at the item, -1 for a picture that is no item
int heldFlagAt(int index) {
	return kHeldFlags[index + 1];
}

bool validPage(int page) {
	return static_cast<uint>(page) < static_cast<uint>(Inventory::kPages);
}

}

void Inventory::setHeldPicture(int page, int item, int pictureId) {
	if (validPage(page) && static_cast<uint>(item) < static_cast<uint>(kItems))
		_heldPictures[page][item] = pictureId;
}

// Inventory_ctor (4173B0)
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
}

bool Inventory::ready() const {
	for (int i = 0; i < kItems; i++) {
		if (!_pictures[i])
			return false;
	}

	return true;
}

// the message goes to globalMessageHandler (46E370) and is deleted
void Inventory::postGlobal(int kind) {
	Message *message = new Message(0, kind, 0, 0, 0, 1, 0, 0, 0);

	Game::globalHandler(_game, message);
	delete message;
}

// Inventory_isHeldPicId (4170B0)
bool Inventory::isHeldPicture(int pictureId) const {
	for (int i = 0; i < kPages; i++) {
		if (kSlotPictures[i] == static_cast<int16>(pictureId))
			return true;
	}

	return false;
}

// Inventory_getIconPicture (4170F0)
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

// Inventory_getHeldPicture (417190)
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

// Inventory_indexOfHeldPic (4172F0)
int Inventory::indexOfHeldPicture(int pictureId) const {
	if (!validPage(_page))
		return -1;

	for (int i = 0; i < kItems; i++) {
		if (_heldPictures[_page][i] == static_cast<int16>(pictureId))
			return i;
	}

	return -1;
}

// Inventory_iconIdOfHeldPic (417340)
int Inventory::iconIdOfHeldPicture(int pictureId) const {
	const int index = indexOfHeldPicture(pictureId);

	return index > -1 ? kIcons[_page][index] : 0;
}

// Inventory_countOwned (417420)
int Inventory::countOwned() const {
	int last = 0;

	for (int i = 0; i < kItems; i++) {
		if (_items[i] != -1)
			last = i;
	}

	return last + 1;
}

// Inventory_handleMessage (417450)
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
			Ani::setStaticsAt(left, kLeftArrowX, kArrowY, kMovementLeft, 0);

			AniObject *right = scene->aniById(kArrowIds[_page], 1);

			if (right)
				Ani::setStaticsAt(right, kRightArrowX, kArrowY, kMovementRight, 0);
		}

		break;
	}

	case 1008:
		// a step of the slide
		if (_slide && ready()) {
			for (int i = 0; i < kItems; i++) {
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
		const uint16 id = message->_parentId;
		bool arrow = false;

		for (int i = 0; i < kPages; i++)
			arrow |= kArrowIds[i] == static_cast<int16>(id);

		if (arrow) {
			int copy = 1;
			int movement = kMovementRight;

			if (message->_param) {
				if (message->_param != 1 || _slide)
					break;

				if (_first >= countOwned() - 1 - 4)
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
			AniObject *ani = scene ? scene->aniById(id, copy) : nullptr;

			// crash guard: the original takes the animation without a test
			if (ani)
				Ani::startAnim(ani, movement, 0);

			break;
		}

		if (isHeldPicture(id) || !ready())
			break;

		for (int i = 0; i < kItems; i++) {
			if (static_cast<uint16>(_pictures[i]->_id) != id)
				continue;

			// the item that is held goes back, the one that was clicked is held
			dropHeld(false);
			_held = heldPicture(id);

			// crash guard: the original takes the picture without a test
			Scene *scene = _game.sceneById(kBarScene);
			PictureObject *empty = scene && validPage(_page) ? scene->pictureById(kSlotPictures[_page], i) : nullptr;

			if (!_held || !empty)
				break;

			_held->_z = kHeldDepth;

			PictureObject *icon = _pictures[i];
			const int x = static_cast<int>(icon->_x);
			const int iconY = static_cast<int>(icon->_y);

			empty->setPos(x, iconY);
			empty->_z = kSlotDepth;
			empty->setHome(x, iconY);
			icon->setPos(kHiddenX, kHiddenY);
			icon->setHome(kHiddenX, kHiddenY);
			_pictures[i] = empty;
			postGlobal(kSoundPick);
		}

		break;
	}

	default:
		break;
	}

	return result;
}

// Inventory_addItem (417AD0)
void Inventory::addItem(int item, bool announce) {
	// crash guard: the original takes the scene, the page and the slots without a test
	Scene *scene = _game.sceneById(kBarScene);

	if (!scene || !validPage(_page) || item < 0 || item >= kItems || !ready())
		return;

	PictureObject *icon = scene->pictureById(kIcons[_page][item], 0);

	if (!icon || _states[item])
		return;

	_states[item] = 1;

	if (announce)
		postGlobal(kSoundTake);

	int slot = 0;

	while (static_cast<int16>(_pictures[slot]->_id) != kSlotPictures[_page]) {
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

	if (slot >= _first + kShownSlots) {
		_slide = -1;
		_slideStep = 0;
		_slideRest = slot - _first - kShownSlots;
	}
}

// Inventory_getHeld (417CB0)
PictureObject *Inventory::held() const {
	return _held;
}

// Inventory_compactSlots (417CD0)
void Inventory::compactSlots() {
	Scene *scene = _game.sceneById(kBarScene);

	// crash guard: the original takes the scene, the page and the slots without a test
	if (!scene || !validPage(_page) || !ready())
		return;

	for (int i = 0; i < kItems; i++) {
		PictureObject *empty = _pictures[i];

		if (static_cast<int16>(empty->_id) != kSlotPictures[_page])
			continue;

		// the slot is empty: the next slot with an item comes in
		bool moved = false;

		if (i < kItems - 1) {
			int next = i + 1;

			while (static_cast<int16>(_pictures[next]->_id) == kSlotPictures[_page]) {
				if (++next >= kItems)
					break;
			}

			if (next < kItems) {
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

// Inventory_dropHeld (417E60)
void Inventory::dropHeld(bool used) {
	if (!_held)
		return;

	int index = indexOfHeldPicture(_held->_id);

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

	// the bar scene is current while the strip is clicked: the picture is in the scene before
	Scene *scene = _game._scene;

	if (scene && scene->_sceneId == kBarScene)
		scene = _backScene;

	// Scene_removePicture (467EA0): the picture is deleted when the scene has it
	if (scene) {
		for (uint i = 0; i < scene->_pictureObjects.size(); i++) {
			if (scene->_pictureObjects[i] == _held) {
				scene->removePicture(_held);
				delete _held;
				break;
			}
		}
	}

	_held = nullptr;
}

// Inventory_heldFlag (418020)
int Inventory::heldFlag() const {
	if (!_held)
		return 0;

	return heldFlagAt(indexOfHeldPicture(_held->_id));
}

// Inventory_setItemState (418090)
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

// Inventory_isArrowOrMarkerId (418180)
bool Inventory::isArrowOrMarker(int pictureId) const {
	const int16 id = static_cast<int16>(pictureId);

	for (int i = 0; i < kPages; i++) {
		if (kPagePictures[i] == id || kSlotPictures[i] == id)
			return true;
	}

	for (int i = 0; i < kItems; i++) {
		if (_pictures[i] && static_cast<int16>(_pictures[i]->_id) == id)
			return true;
	}

	return false;
}

// Inventory_setPage (418200)
void Inventory::setPage(int page) {
	Scene *scene = _game.sceneById(kBarScene);

	// crash guard: the original takes the scene and its pictures without a test
	if (!scene)
		return;

	if (!validPage(page))
		page = 0;

	if (page != _page) {
		_page = page;

		PictureObject *model = scene->pictureById(kSlotPictures[page], 0);

		for (int i = 0; i < kPages; i++) {
			PictureObject *marker = scene->pictureById(kPagePictures[i], 0);
			const int x = i == page ? 333 : -3333;

			if (!marker)
				continue;

			marker->setPos(x, 10);
			marker->setHome(x, 10);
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
				// the empty slot of another page goes away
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
			Ani::setStaticsAt(arrow, kLeftArrowX, kArrowY, kMovementLeft, 0);

			AniObject *second = scene->aniById(kArrowIds[_page], 1);

			if (!second) {
				second = new AniObject(arrow);
				scene->addStaticAni(second, true);
			}

			Ani::setStaticsAt(second, kRightArrowX, kArrowY, kMovementRight, 0);
			second->_shadowsOn = 0;
		}
	}

	_slide = 0;
	_slideRest = 0;
}

// Inventory_hideAll (4186D0)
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

	PictureObject *marker = scene->pictureById(kPagePictures[_page], 0);

	if (marker)
		marker->setPos(-3000, 0);
}

// Inventory_resetPage (4187A0)
void Inventory::resetPage() {
	const int page = _page;

	_page = -1;
	setPage(page);
}

// Inventory_getCursor (4187D0): the mouse is read from the display and put into the bar
int Inventory::cursor() {
	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = _game._mouse.x;
	const int y = _game._mouse.y + 40 + view.top - view.bottom - 40;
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

// Cursor_forHeldItem (456ED0)
int Inventory::cursorForHeld() const {
	return _held ? Barmalei::kCursorHand : Barmalei::kCursorPointer;
}

// Inventory_clickItemSlot7 (456120)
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

// Inventory_load (4188E0)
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

// Inventory_save (418A20): the item 16 that is spent is written as owned
void Inventory::save(const Common::String &fileName) {
	Common::ScopedPtr<Common::OutSaveFile> file(g_system->getSavefileManager()->openForSaving(fileName, false));

	if (!file)
		return;

	for (int i = 0; i < kItems; i++) {
		if (i == 16 && _states[16] == 2)
			file->writeSint32LE(1);
		else
			file->writeSint32LE(_states[i]);
	}
}

// Inventory_getItemPicId (418B40)
int Inventory::itemPictureId(int item, int page) const {
	if (page == -1)
		page = _page;

	// crash guard: the original reads the table without a test
	if (!validPage(page) || item < 0 || item >= kItems)
		return 0;

	return _heldPictures[page][item];
}

} // End of namespace Barmalei2000

} // End of namespace NGI
