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

// UI screen that displays current inventory and inspects inventory items.
//
#ifndef GK3_GK3_UI_INVENTORYSCREEN_H
#define GK3_GK3_UI_INVENTORYSCREEN_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include <set>
#include <string>
#include <vector>

#include "gk3/GK3/Layers/LayerManager.h"

namespace GK3 {

class UIButton;
class UIImage;
class UIScrollbar;

class InventoryScreen : public Actor
{
public:
    InventoryScreen();

    void Show(const std::string& actorName, const std::set<std::string>& inventory);
    void Hide();
    bool IsShowing() const;

    void RefreshLayout();

protected:
    void OnUpdate(float deltaTime) override;

private:
    const int kActiveHighlightXOffset = -4;

    // This screen's layer.
    Layer mLayer;

    // The exit button on this screen.
    UIButton* mExitButton = nullptr;

    // Scrollbar on the right side of the screen; allows scrolling when too many items for one screen.
    UIScrollbar* mScrollbar = nullptr;

    // Created item buttons - can reuse on repeat visits.
    std::vector<UIButton*> mItemButtons;

    // A highlight that appears over the active inventory item.
    UIImage* mActiveHighlightImage = nullptr;

    // Actor and inventory we are looking at.
    std::string mCurrentActorName;
    const std::set<std::string>* mCurrentInventory = nullptr;

    // The offset for which row of inventory items is at the top of the inventory screen.
    // When there are too many items to fit on one screen, you can "scroll down" to see off-screen rows.
    int mScrollRowOffset = 0;

    // The maximum scroll row offset that's allowed. At this offset, you're seeing the last page of inventory items.
    int mMaxScrollRowOffset = 0;

    void OnItemClicked(UIButton* button, const std::string& itemName);

    void OnScrollbarUpArrowPressed();
    void OnScrollbarDownArrowPressed();
    void OnScrollbarValueChanged(float value);
};

} // namespace GK3

#endif
