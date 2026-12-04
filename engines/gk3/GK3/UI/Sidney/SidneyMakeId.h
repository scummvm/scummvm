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

// UI for the "Make ID" subscreen of Sidney.
//
#ifndef GK3_GK3_UI_SIDNEY_SIDNEYMAKEID_H
#define GK3_GK3_UI_SIDNEY_SIDNEYMAKEID_H

#include "gk3/GK3/UI/Sidney/Components/SidneyMenuBar.h"

namespace GK3 {

class Actor;
class UIImage;
class UILabel;

class SidneyMakeId
{
public:
    void Init(Actor* parent);

    void Show();
    void Hide();

    void OnUpdate(float deltaTime);

private:
    // Root of this subscreen.
    Actor* mRoot = nullptr;

    // The menu bar.
    SidneyMenuBar mMenuBar;

    // Identifiers for the ID character/job combo we are making.
    // This is used to populate the labels on the screen.
    std::string mCharacterId = "GAB";
    std::string mJobId = "DOC";

    // The label showing the type of ID to print.
    UILabel* mIdToPrintLabel = nullptr;

    // The image showing the ID preview.
    UIImage* mIdToPrintImage = nullptr;

    void RefreshIdHeader(const std::string& category, const std::string& job);
    void RefreshId();

    void PrintId();
};

} // namespace GK3

#endif
