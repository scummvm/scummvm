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

// A scrollbar is a compound widget that consists of a slider, a drag handle, and two buttons.
// Scrollbars can be either vertical or horizontal (though this class is limited to vertical scrolling for now).
//
// The most common use case for a scrollbar is to navigate some UI content that is larger than its visible area.
// For example, controlling which portion of a scroll are is visible.
//
#ifndef GK3_ENGINE_UI_UISCROLLBAR_H
#define GK3_ENGINE_UI_UISCROLLBAR_H

#include "gk3/Engine/UI/UIWidget.h"

#include <functional>

#include "gk3/Engine/Rendering/Color32.h"
#include "gk3/Engine/UI/UINineSlice.h"

namespace GK3 {

class Texture;
class UIButton;
class UIDrag;
class UISlider;

struct UIScrollbarParams
{
    // Textures for the button that decreases scroll value (typically up or left buttons).
    Texture* decreaseValueButtonUp = nullptr;
    Texture* decreaseValueButtonDown = nullptr;

    // Textures for the button that increases scroll value (typically down or right buttons).
    Texture* increaseValueButtonUp = nullptr;
    Texture* increaseValueButtonDown = nullptr;

    // A tileable texture for the scrollbar backing, along with a color tint.
    // The backing texture is optional - if not specified, just the color is used, and default width/height is derived from button textures.
    Texture* scrollbarBacking = nullptr;
    Color32 scrollbarBackingColor = Color32::White;

    // Params controlling the appearance of the scrollbar handle.
    UINineSliceParams handleParams;
};

class UIScrollbar : public UIWidget
{
public:
    UIScrollbar(Actor* owner, const UIScrollbarParams& params);

    void SetValue(float normalizedValue);
    void SetValueSilently(float normalizedValue);

    void SetHandleSize(float size);
    void SetHandleNormalizedSize(float size);
    bool IsHandleBeingDragged() const;

    void SetDecreaseValueCallback(const std::function<void()>& callback) { mDecreaseValueCallback = callback; }
    void SetIncreaseValueCallback(const std::function<void()>& callback) { mIncreaseValueCallback = callback; }
    void SetValueChangeCallback(const std::function<void(float)>& callback) { mValueChangeCallback = callback; }

    void SetCanInteract(bool canInteract);

private:
    // The slider used for the scrollbar drag behavior.
    UISlider* mSlider = nullptr;

    // The handle that is dragged within the slider.
    UIDrag* mHandle = nullptr;

    // The area that the handle is dragged within. Needed for size calculations.
    RectTransform* mHandleBacking = nullptr;

    // Buttons for decreasing/increasing scroll.
    UIButton* mDecreaseValueButton = nullptr;
    UIButton* mIncreaseValueButton = nullptr;

    // Callbacks that are fired when the buttons to decrease/increase scroll value are pressed.
    std::function<void()> mDecreaseValueCallback = nullptr;
    std::function<void()> mIncreaseValueCallback = nullptr;

    // Callback that's fired when the scroll value changes.
    std::function<void(float)> mValueChangeCallback = nullptr;

    void OnDecreaseValueButtonPressed();
    void OnIncreaseValueButtonPressed();
    void OnSliderValueChanged(float value);
};

} // namespace GK3

#endif
