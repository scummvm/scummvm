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

#include "gk3/Engine/UI/UIToggle.h"

namespace GK3 {

TYPEINFO_INIT(UIToggle, UIButton, 29)
{

}

UIToggle::UIToggle(Actor* owner) : UIButton(owner)
{
    SetPressCallback([this](UIButton* button) {
        OnPressed();
    });
}

void UIToggle::SetOnTexture(Texture* texture)
{
    mOnTexture = texture;
    SetValue(mIsOn);
}

void UIToggle::SetOffTexture(Texture* texture)
{
    mOffTexture = texture;
    SetValue(mIsOn);
}

void UIToggle::SetValue(bool isOn)
{
    // Change value.
    mIsOn = isOn;

    // Update texture used.
    SetUpTexture(mIsOn ? mOnTexture : mOffTexture);
}

void UIToggle::OnPressed()
{
    SetValue(!mIsOn);

    if(mToggleCallback)
    {
        mToggleCallback(mIsOn);
    }
}

} // namespace GK3
