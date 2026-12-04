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

// UI screen that shows a closeup image of an inventory item.
//
#ifndef GK3_GK3_UI_INVENTORYINSPECTSCREEN_H
#define GK3_GK3_UI_INVENTORYINSPECTSCREEN_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include "gk3/GK3/Layers/LayerManager.h"

namespace GK3 {

class UIButton;

class InventoryInspectScreen : public Actor
{
public:
    InventoryInspectScreen();

    void Show(const std::string& itemName);
    void Hide();
    bool IsShowing() const;

    void TurnLSRPageLeft();
    void TurnLSRPageRight();

protected:
    void OnUpdate(float deltaTime) override;

private:
    // This screen's layer.
    Layer mLayer;

    // The exit button on this screen.
    UIButton* mExitButton = nullptr;

    // Image to display the closeup of the item.
    // Needs to be a button b/c we can click to show action bar.
    UIButton* mCloseupImage = nullptr;

    // The name of the item currently being inspected.
    std::string mInspectItemName;

    // If true, we are inspecting an item that is in our inventory.
    bool mInspectingItemFromInventory = true;

    // For LSR in particular, we need additional buttons.
    UIButton* mLSRButtons[3] = { nullptr };

    // For LSR, keep track of what page we're on.
    int mLSRPage = 1;

    void OnClicked(const std::string& noun);

    bool IsDemoIntro() const;
    bool IsLSR() const;
    void InitLSR();
};

} // namespace GK3

#endif
