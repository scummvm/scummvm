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

// Similar to a UI button, but tapping it toggles an internal value on or off.
// Internally, this IS a button, but the "up" texture is changed based on the value being used.
//
#ifndef GK3_ENGINE_UI_UITOGGLE_H
#define GK3_ENGINE_UI_UITOGGLE_H

#include "gk3/Engine/UI/UIButton.h"

#include <functional>

namespace GK3 {

class Texture;

class UIToggle : public UIButton
{
    TYPEINFO_SUB(UIToggle, UIButton);
public:
    UIToggle(Actor* owner);

    void SetOnTexture(Texture* texture);
    void SetOffTexture(Texture* texture);

    void SetValue(bool isOn);

    void SetToggleCallback(std::function<void(bool)> callback) { mToggleCallback = callback; }

private:
    // Toggle's value.
    bool mIsOn = false;

    // Textures to use for value on/off.
    Texture* mOnTexture = nullptr;
    Texture* mOffTexture = nullptr;

    // Callback to execute when toggle value changes.
    std::function<void(bool)> mToggleCallback;

    void OnPressed();
};

} // namespace GK3

#endif
