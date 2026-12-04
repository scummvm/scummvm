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

// A screen showing that you are entering a new timeblock.
//
#ifndef GK3_GK3_UI_TIMEBLOCKSCREEN_H
#define GK3_GK3_UI_TIMEBLOCKSCREEN_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include <functional>

#include "gk3/GK3/Layers/LayerManager.h"
#include "gk3/Engine/Input/WaitForNoInput.h"

namespace GK3 {

class Sequence;
class Timeblock;
class UIButton;
class UIImage;

class TimeblockScreen : public Actor
{
public:
    TimeblockScreen();

    void Show(const Timeblock& timeblock, float timer, bool loadingSave, const std::function<void()>& callback);
    void Hide();

protected:
    void OnUpdate(float deltaTime) override;

private:
    Layer mLayer;

    // The background image changes depending on the current timeblock.
    UIImage* mBackgroundImage = nullptr;

    // The onscreen text (showing like "Day 1 10AM") is actually a series of images.
    UIImage* mTextImage = nullptr;

    // Buttons for continuing and saving.
    // If a timer is passed in, these buttons are hidden. If no timer, this screen stays up until a "Continue" is pressed.
    UIButton* mContinueButton = nullptr;
    UIButton* mSaveButton = nullptr;

    // Sequence and timer for the on-screen text animation.
    Sequence* mAnimSequence = nullptr;
    float mAnimTimer = 0.0f;

    // A timer to track how long to show this screen.
    float mScreenTimer = 0.0f;

    // A callback to execute when the screen is done showing.
    std::function<void()> mCallback;

    // Helper for dealing with shortcut keys correctly.
    WaitForNoInput mWaitForNoInput;
};

} // namespace GK3

#endif
