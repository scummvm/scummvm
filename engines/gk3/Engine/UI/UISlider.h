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

// A UI element that can be clicked and dragged to change a numeric value.
//
#ifndef GK3_ENGINE_UI_UISLIDER_H
#define GK3_ENGINE_UI_UISLIDER_H

#include "gk3/Engine/UI/UIWidget.h"

#include <functional>

namespace GK3 {

class Texture;
class UIDrag;

enum class SliderOrientation
{
    LeftRight,
    RightLeft,
    BottomUp,
    TopDown
};

class UISlider : public UIWidget
{
    TYPEINFO_SUB(UISlider, UIWidget);
public:
    UISlider(Actor* owner);

    void SetOrientation(SliderOrientation orientation);
    void SetHandleActor(Actor* handle);

    void SetValueChangeCallback(const std::function<void(float)>& callback) { mValueChangeCallback = callback; }

    void SetValue(float value);
    void SetValueSilently(float value);
    float GetValue() const { return mValue; }

    bool IsDragging() const;

protected:
    void OnUpdate(float deltaTime) override;

private:
    // The orientation of the slider.
    SliderOrientation mOrientation = SliderOrientation::LeftRight;

    // Draggable object that represents the handle.
    UIDrag* mHandle = nullptr;

    // The *normalized* value of the slider.
    float mValue = 0.0f;

    // Called when the value of the slider changes.
    std::function<void(float)> mValueChangeCallback = nullptr;

    void SetHandleFromValue();
    void SetValueFromHandle();
};

} // namespace GK3

#endif
