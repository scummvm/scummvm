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

// A UI Actor that allows you to scroll its contents.
// Automatically detects the size of child RectTransforms and provides expected scroll behavior.
//
// Note that this DOES NOT provide masking currently. Place inside a dedicated UICanvas for that.
//
#ifndef GK3_ENGINE_UI_UISCROLLRECT_H
#define GK3_ENGINE_UI_UISCROLLRECT_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include "gk3/Engine/ObjectModel/RectTransform.h"

namespace GK3 {

class UISlider;

class UIScrollRect : public Actor
{
public:
    UIScrollRect(Actor* parent);

    void SetScrollbarWidth(float width);
    float GetScrollbarWidth() const;

    void SetButtonScrollIncrement(float increment) { mButtonScrollIncrement = increment; }

    void SetNormalizedScrollValue(float normalizedScrollValue);

    RectTransform* GetRectTransform() const { return static_cast<RectTransform*>(GetTransform()); }

protected:
    void OnUpdate(float deltaTime) override;

private:
    // The actor containing the scrollbar widgets.
    Actor* mScrollbarActor = nullptr;

    // The area that the handle scrolls within. Needed for size calculations.
    RectTransform* mHandleBacking = nullptr;

    // Rect transform of the scroll handle. Needed to adjust size of handle based on contents.
    RectTransform* mHandle = nullptr;

    // The slider used for the scrollbar drag behavior.
    UISlider* mSlider = nullptr;

    // If true, the scroll area is disabled because there isn't enough content to scroll.
    bool mScrollDisabled = false;

    // The current offset of the content in local space. Changes based on scrollbar values.
    Vector2 mOffset;

    // How much we should scroll when a button (e.g. up or down) is pressed.
    float mButtonScrollIncrement = 16.0f;

    float GetScrollRectHeight() const;
    float CalculateContentHeight() const;

    void OnUpButtonPressed();
    void OnDownButtonPressed();
    void OnSliderValueChanged(float value);
};

} // namespace GK3

#endif
