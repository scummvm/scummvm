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

// Maps inventory items and inventory item states to actors in the game.
//
// Inventory items are only represented internally as strings. Likewise, actors
// are represented by their names.
//
// As a result, tracking who has what items or the statuses of items is very simple.
// However, using invalid or unsupported inventory items is probably a bad idea because
// the necessary art assets won't be available.
//
#ifndef GK3_GK3_INVENTORYMANAGER_H
#define GK3_GK3_INVENTORYMANAGER_H

#include <set>
#include <string>

#include "gk3/Engine/Persistence/PersistState.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

class InventoryScreen;
class InventoryInspectScreen;
class Texture;

class InventoryManager
{
public:
    void Init();

    bool IsValidInventoryItem(const std::string& itemName) const;

    void AddInventoryItem(const std::string& itemName);
    void AddInventoryItem(const std::string& actorName, const std::string& itemName);

    void RemoveInventoryItem(const std::string& itemName);
    void RemoveInventoryItem(const std::string& actorName, const std::string& itemName);

    bool HasInventoryItem(const std::string& itemName) const;
    bool HasInventoryItem(const std::string& actorName, const std::string& itemName) const;

    std::string GetActiveInventoryItem() const;
    std::string GetActiveInventoryItem(const std::string& actorName) const;
    void SetActiveInventoryItem(const std::string& itemName);
    void SetActiveInventoryItem(const std::string& actorName, const std::string& itemName);

    void ShowInventory();
    void ShowInventory(const std::string& actorName);
    void HideInventory();
    bool IsInventoryShowing() const;

    void InventoryInspect();
    void InventoryInspect(const std::string& itemName);
    void InventoryUninspect();
    bool IsInventoryInspectShowing() const;

    void InventoryInspectTurnLSRPageLeft();
    void InventoryInspectTurnLSRPageRight();

    Texture* GetInventoryItemIconTexture(const std::string& itemName);
    Texture* GetInventoryItemListTexture(const std::string& itemName);
    Texture* GetInventoryItemCloseupTexture(const std::string& itemName);

    void OnPersist(PersistState& ps);

private:
    // Maps an inventory item's name to its graphical representations.
    // Allows us to look up inventory textures AND determine whether an inventory item is "valid".
    struct InventoryItemTextures
    {
        // String used as a prefix to load these textures.
        std::string textureNamePrefix;

        // Icon texture: appears on the option bar as the active inventory item.
        // Smallest image, not a lot of detail.
        Texture* iconTexture = nullptr;

        // List texture: appears on the inventory screen, in the list.
        // Medium-size image, with alpha layer usually.
        Texture* listTexture = nullptr;

        // Closeup texture: appears in the inventory item closeup screen.
        // Largest image, most detail.
        Texture* closeupTexture = nullptr;

        InventoryItemTextures() = default;
        InventoryItemTextures(const std::string& prefix) : textureNamePrefix(prefix) { }
    };
    std::string_map_ci<InventoryItemTextures> mInventoryItems;

    // Inventories for actors.
    // Key is actor name, value is a set. If a value is present in the set, the actor "has" that inventory item.
    // Set is used (rather than unordered_set) b/c we want items to display in UI in alphabetical order.
    std::string_map_ci<std::set<std::string>> mInventories;

    // Each actor can have one active inventory item.
    // It's also possible for an actor to have NO active item!
    std::string_map_ci<std::string> mActiveInventoryItems;

    // UI for inventory.
    InventoryScreen* mInventoryScreen = nullptr;
    InventoryInspectScreen* mInventoryInspectScreen = nullptr;
};

extern InventoryManager gInventoryManager;

} // namespace GK3

#endif
