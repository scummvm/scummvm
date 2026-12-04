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

// UI for the Sidney computer system in GK3.
//
#ifndef GK3_GK3_UI_SIDNEY_SIDNEY_H
#define GK3_GK3_UI_SIDNEY_SIDNEY_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include <string>

#include "gk3/GK3/UI/Sidney/SidneyAddData.h"
#include "gk3/GK3/UI/Sidney/Analyze/SidneyAnalyze.h"
#include "gk3/GK3/UI/Sidney/SidneyEmail.h"
#include "gk3/GK3/UI/Sidney/SidneyFiles.h"
#include "gk3/GK3/UI/Sidney/SidneyMakeId.h"
#include "gk3/GK3/UI/Sidney/SidneySearch.h"
#include "gk3/GK3/UI/Sidney/SidneySuspects.h"
#include "gk3/GK3/UI/Sidney/SidneyTranslate.h"

namespace GK3 {

class PersistState;
class UIButton;
class UIImage;
class UILabel;

class Sidney : public Actor
{
public:
    Sidney();

    void Show();
    void Hide();

    bool HasFile(const std::string& fileName);

    void OnPersist(PersistState& ps);

protected:
    void OnUpdate(float deltaTime) override;

private:
    // "Add Data" dialog box.
    Actor* mAddDataBox = nullptr;
    UILabel* mAddDataLabel = nullptr;
    bool mAddingData = false;

    // When playing at higher resolutions, Sidney has some decorative textures around it, to make it feel like you're in R25.
    // One of those textures (a photo of the Dalai Lama) overlaps the screen.
    // This is cool, but we also don't want to show that texture at lower resolutions, as it would look strange in that case.
    UIImage* mLamaImage = nullptr;

    // Various subscreens.
    SidneySearch mSearch;
    SidneyEmail mEmail;
    SidneyFiles mFiles;
    SidneyAnalyze mAnalyze;
    SidneyTranslate mTranslate;
    SidneyAddData mAddData;
    SidneyMakeId mMakeId;
    SidneySuspects mSuspects;
};

} // namespace GK3

#endif
