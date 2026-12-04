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

// UI for the "Add Data" dialog box and scanning cutscene.
//
#ifndef GK3_GK3_UI_SIDNEY_SIDNEYADDDATA_H
#define GK3_GK3_UI_SIDNEY_SIDNEYADDDATA_H

#include "Vector2.h"

namespace GK3 {

class Actor;
class Font;
class Sidney;
class SidneyButton;
class SidneyFakeInputPopup;
class SidneyFiles;
class UIButton;
class UILabel;

class SidneyAddData
{
public:
    void Init(Sidney* sidney, SidneyFiles* sidneyFiles);

    void Start();

    void OnUpdate(float deltaTime);

    bool AddingData() const { return mAddingData; }

private:
    // Other Sidney modules this module needs to interface with.
    Sidney* mSidney = nullptr;
    SidneyFiles* mSidneyFiles = nullptr;

    // If true, we're actively adding data.
    bool mAddingData = false;

    // "Add Data" dialog box.
    Actor* mAddDataBox = nullptr;
    UILabel* mAddDataLabel = nullptr;

    // In one case, the "add data label" is supposed to blink Yellow/Green.
    const float kAddDataColorToggleInterval = 0.5f;
    float mAddDataColorTimer = -1.0f;
    Font* mYellowFont = nullptr;
    Font* mGreenFont = nullptr;

    // "Input complete" dialog box.
    SidneyFakeInputPopup* mInputCompletePopup = nullptr;

    // The in-game character "types" the name of the file before adding it.
    // We use these variables to track the state of the text being typed.
    std::string mTextToType;
    int mTextToTypeIndex = -1;

    const Vector2 kMinMaxTypeInterval = Vector2(0.2f, 0.5f);
    float mTextToTypeTimer = 0.0f;
};

} // namespace GK3

#endif
