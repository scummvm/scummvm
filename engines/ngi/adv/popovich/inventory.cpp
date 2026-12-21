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

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/input.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/scene.h"

namespace NGI {

// Inventory_getItemAt (441800)
InventoryEntry *Inventory2::getItemAt(int idx) {
	if (idx < 0)
		return nullptr;

	return &_inventoryItems[idx];
}

// Inventory_setItemExtra (442680)
bool Inventory2::setItemExtra(int itemId, int extra) {
	const int idx = getInventoryItemIndexById(itemId);

	if (idx < 0)
		return false;

	getItemAt(idx)->extra = extra;

	return true;
}

// Inventory_getItemExtra (4426B0)
int Inventory2::getItemExtra(int itemId) {
	const int idx = getInventoryItemIndexById(itemId);

	if (idx >= 0)
		return getItemAt(idx)->extra;

	return 0;
}

// Inventory_setItemCursorPicture (441690); guard: the scene of the inventory is not loaded yet
bool Inventory2::setItemCursorPicture(int itemId, int pictureId) {
	if (!_scene || !_scene->findPictureObjectById(pictureId, 0))
		return false;

	for (uint i = 0; i < _itemsPool.size(); i++) {
		if (_itemsPool[i].id == itemId) {
			_itemsPool[i].pictureObjectExtra = pictureId;
			return true;
		}
	}

	return false;
}

// Inventory_onMouseMove (4423A0): the names of slideIn and slideOut in the IDB are crossed
int Inventory2::onMouseMove(const Common::Point &point) {
	int result = 0;
	const int selected = getSelectedItemId();

	if (point.y <= 20 && !_isInventoryOut && !_isLocked)
		slideOut();

	if (!selected && !(_picture && _picture->isPointInside(point.x, point.y))) {
		if (!_isInventoryOut)
			return 0;

		if (!_isLocked)
			slideIn();
	}

	if (!_isInventoryOut)
		return 0;

	for (uint i = 0; i < _inventoryIcons.size(); i++) {
		InventoryIcon &icon = _inventoryIcons[i];

		if (point.x < icon.x1 || point.x > icon.x2 || point.y < _topOffset + icon.y1 || point.y > _topOffset + icon.y2) {
			icon.isMouseHover = false;
		} else {
			icon.isMouseHover = true;
			result = icon.inventoryItemId;
		}
	}

	return result;
}

// Inventory_recalcItemPos (441A90): the icons of the 44 byte records
void Inventory2::recalcItemPos2005() {
	// the layout of the panel: popovich (441A90, 441E90), dobrynya (4461B0, 4465B0)
	const InventoryLayout layout = g_ngi->_game->inventoryLayout();

	_scene = g_ngi->findSceneEnsureLoaded(_sceneId);

	if (!_scene)
		return;

	_inventoryIcons.clear();

	_picture = _scene->getBigPicture(0, 0);
	_picture->setAlpha(255);

	int nextX = layout.itemX;
	int itemY = 0;

	// the list starts at the second node (the first picture is the background)
	for (uint i = 1; i < _scene->_pictureObjects.size();) {
		PictureObject *pic = _scene->_pictureObjects[i];
		bool removed = false;

		for (uint j = 0; j < _itemsPool.size(); j++) {
			if (_itemsPool[j].pictureObjectNormal == pic->_id) {
				if (pic->_copyId) {
					_scene->removePicture(pic);
					delete pic;
					removed = true;
				} else {
					pic->_flags &= 0xFFFB;
				}

				break;
			}
		}

		if (!removed)
			i++;
	}

	for (uint i = 0; i < _inventoryItems.size(); i++) {
		const int idx = getInventoryPoolItemIndexById(_inventoryItems[i].itemId);

		_inventoryIcons.push_back(InventoryIcon());
		InventoryIcon &icon = _inventoryIcons.back();

		icon.inventoryItemId = _itemsPool[idx].id;
		icon.pictureObjectNormal = _scene->findPictureObjectById(_itemsPool[idx].pictureObjectNormal, 0);
		icon.pictureObjectHover = _scene->findPictureObjectById(_itemsPool[idx].pictureObjectHover, 0);
		icon.pictureObjectSelected = _scene->findPictureObjectById(_itemsPool[idx].pictureObjectSelected, 0);
		icon.pictureObjectExtra = _itemsPool[idx].pictureObjectExtra ?
				_scene->findPictureObjectById(_itemsPool[idx].pictureObjectExtra, 0) : nullptr;

		const Dims dims = icon.pictureObjectNormal->getFullSize();

		if (_itemsPool[idx].flags & 0x10000) {
			icon.x1 = 730;
			icon.y1 = itemY;
			icon.x2 = dims.x + 730 + layout.panelWidth;
			icon.y2 = dims.y + itemY + layout.rowBottom;
		} else {
			icon.x1 = nextX;
			icon.y1 = itemY;
			icon.x2 = nextX + dims.x + layout.panelWidth;
			nextX = icon.x2 + 1;
			icon.y2 = dims.y + itemY + layout.rowBottom;
		}

		if (nextX >= 2 * (icon.x1 - icon.x2) + 800) {
			nextX = layout.itemX;
			itemY = icon.y2 + 1;
		}
	}
}

// Inventory_render (441E90): the panel slides by 5 or 10 in a frame
void Inventory2::render2005(bool immediate) {
	const InventoryLayout layout = g_ngi->_game->inventoryLayout();

	// Inventory_render (4465B0) of dobrynya: the panel is shown at once when asked to
	if (immediate)
		_topOffset = 0;

	if (!_scene)
		return;

	const int oldLeft = g_ngi->_sceneRect.left;
	const int oldTop = g_ngi->_sceneRect.top;

	g_ngi->_sceneRect.top = -_topOffset;
	g_ngi->_sceneRect.left = 0;

	_picture->render(-1, -1, 0, 0);

	if (_topOffset > layout.hiddenTop) {
		PictureObject *extra = nullptr;
		int offsetY = 0;

		for (uint i = 0; i < _inventoryIcons.size(); i++) {
			const InventoryIcon &icon = _inventoryIcons[i];

			if (icon.isSelected) {
				if (icon.pictureObjectSelected)
					icon.pictureObjectSelected->renderAtPos(icon.x1 + layout.panelWidth, icon.y1 + layout.rowBottom);

				offsetY = 30;
			}

			if (icon.isMouseHover) {
				if (icon.pictureObjectHover)
					icon.pictureObjectHover->renderAtPos(icon.x1 + layout.panelWidth, icon.y1 + layout.rowBottom);

				extra = icon.pictureObjectExtra;
			} else if (icon.pictureObjectNormal) {
				icon.pictureObjectNormal->renderAtPos(icon.x1 + layout.panelWidth, icon.y1 + layout.rowBottom);
			}
		}

		if (extra && !_topOffset) {
			const Common::Point pos = g_ngi->_mouseScreenPos;

			int x = g_ngi->_sceneRect.left + pos.x + 28;
			const int y = pos.y + g_ngi->_sceneRect.top + offsetY + 42;

			// Inventory_render (4465B0): dobrynya keeps the picture inside the window
			if (layout.keepsPictureInWindow && oldLeft + x + extra->getFullSize().x > g_ngi->_sceneRect.right)
				x = g_ngi->_sceneRect.right - oldLeft - extra->getFullSize().x;

			extra->renderAtPos(x, y);
		}
	}

	int step;

	if (immediate) {
		g_ngi->_sceneRect.top = oldTop;
		g_ngi->_sceneRect.left = oldLeft;
		return;
	}

	if (_isInventoryOut) {
		if (!_topOffset) {
			g_ngi->_sceneRect.top = oldTop;
			g_ngi->_sceneRect.left = oldLeft;
			return;
		}

		if (_topOffset >= 0) {
			step = _topOffset < 5 ? -_topOffset : -5;
		} else {
			step = -_topOffset;

			if (step >= 10)
				step = 10;
		}
	} else {
		if (_topOffset == layout.hiddenTop) {
			g_ngi->_sceneRect.top = oldTop;
			g_ngi->_sceneRect.left = oldLeft;
			return;
		}

		if (_topOffset >= layout.hiddenTop) {
			step = _topOffset - layout.hiddenTop < 5 ? layout.hiddenTop - _topOffset : -5;
		} else {
			step = layout.hiddenTop - _topOffset;

			if (step >= 10)
				step = 10;
		}
	}

	_topOffset += step;

	g_ngi->_sceneRect.top = oldTop;
	g_ngi->_sceneRect.left = oldLeft;
}

} // End of namespace NGI
