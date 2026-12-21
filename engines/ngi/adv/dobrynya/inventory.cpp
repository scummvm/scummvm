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

#include "common/scummsys.h"

#include "ngi/ngi.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/adv/dobrynya/framework.h"

namespace NGI {

// Inventory_onMouseLKeyDown (446970)
bool Inventory2::onMouseLKeyDown2006(Command *cmd) {
	if (!_isInventoryOut)
		return false;

	bool handled = false;
	int index = 0;

	for (uint i = 0; i < _inventoryIcons.size(); i = index + 1) {
		index = i;

		const InventoryIcon icon = _inventoryIcons[index];

		if (cmd->_x < icon.x1 || cmd->_x > icon.x2 || cmd->_y < icon.y1 || cmd->_y > icon.y2)
			continue;

		const int selected = getSelectedItemId();

		if (selected && selected != static_cast<uint16>(icon.inventoryItemId)) {
			const InventoryPoolItem pool = _itemsPool[getInventoryPoolItemIndexById(selected)];
			const InventoryRecipe *recipe = nullptr;

			for (uint j = 0; j < pool.recipes.size(); j++) {
				if (static_cast<uint16>(pool.recipes[j].itemId) == static_cast<uint16>(icon.inventoryItemId) && !(pool.recipes[j].flags & 4)) {
					recipe = &pool.recipes[j];
					break;
				}
			}

			if (recipe) {
				if (recipe->flags & 1) {
					unselectItem(0);
					removeItem(pool.id, 1);
				}

				if (recipe->flags & 2)
					removeItem(recipe->itemId, 1);

				for (uint j = 0; j < recipe->results.size(); j++)
					addItem(recipe->results[j].itemId, recipe->results[j].count);

				recalcItemPos();
				unselectItem(0);

				if (index >= static_cast<int>(_inventoryIcons.size()))
					index = _inventoryIcons.size() - 1;

				Command *combined = new Command(0, kCmdMessage, kMsgInventory, 0, 0, 0, 1, 0, 0, 0);

				combined->_auxParam = 12;
				combined->_z = static_cast<uint16>(_inventoryIcons[index].inventoryItemId);
				combined->_excFlags |= 3;
				combined->postMessage();

				handled = true;
			} else if (!handled) {
				unselectItem(0);
			}
		}

		const int itemId = static_cast<uint16>(_inventoryIcons[index].inventoryItemId);

		if (getItemFlags(itemId) & 1) {
			Command *info = new Command(0, kCmdMessage, kMsgInventory, 0, 0, 0, 1, 0, 0, 0);

			info->_auxParam = 11;
			info->_z = itemId;
			info->_excFlags |= 3;
			info->postMessage();
		}

		if (!(getItemFlags(itemId) & 2) && !handled) {
			putOnCursor(itemId);
			_inventoryIcons[index].isSelected = true;

			Command *taken = new Command(0, kCmdMessage, kMsgInventory, 0, 0, 0, 1, 0, 0, 0);

			taken->_auxParam = 13;
			taken->_z = static_cast<uint16>(_inventoryIcons[index].inventoryItemId);
			taken->_excFlags |= 3;
			taken->postMessage();
		}

		handled = true;
	}

	if (!handled)
		unselectItem(0);

	return handled;
}

} // End of namespace NGI
