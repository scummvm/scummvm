/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// Sheep SysFuncs related to manipulating inventories.
//
#ifndef GK3_ENGINE_SHEEP_API_SHEEPAPI_INVENTORY_H
#define GK3_ENGINE_SHEEP_API_SHEEPAPI_INVENTORY_H

#include "gk3/Engine/Sheep/Machine/SheepSysFunc.h"

namespace GK3 {

shpvoid CombineInvItems(const Common::String &firstItemName, const Common::String &secondItemName, const Common::String &combinedItemName);
shpvoid SetInvItemStatus(const Common::String &itemName, const Common::String &status);

int DoesGabeHaveInvItem(const Common::String &itemName);
int DoesGraceHaveInvItem(const Common::String &itemName);

shpvoid EgoTakeInvItem(const Common::String &itemName);
int DoesEgoHaveInvItem(const Common::String &itemName);

shpvoid DumpEgoActiveInvItem(); // DEV
shpvoid SetEgoActiveInvItem(const Common::String &itemName);
int IsActiveInvItem(const Common::String &itemName);

shpvoid ShowInventory();
shpvoid HideInventory();

shpvoid InventoryInspect(const Common::String &itemName);
shpvoid InventoryUninspect();

int IsTopLayerInventory();

} // namespace GK3

#endif
