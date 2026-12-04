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

// This popup shows a message with yes/no buttons.
//
#ifndef GK3_GK3_UI_CONFIRMPOPUP_H
#define GK3_GK3_UI_CONFIRMPOPUP_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include <functional>

#include "gk3/GK3/Layers/LayerManager.h"

namespace GK3 {

class RectTransform;
class UIButton;
class UILabel;

class ConfirmPopup : public Actor
{
public:
    ConfirmPopup();

    void Show(const std::string& message, const std::function<void(bool)>& callback);
    void Hide();

protected:
    void OnUpdate(float deltaTime) override;

private:
    Layer mLayer;

    // The transform for the popup box.
    RectTransform* mPopupTransform = nullptr;

    // The amount the text is offset from the top of the box.
    float mTextOffsetY = 0.0f;

    // The label that shows whatever message has been passed in.
    UILabel* mMessageLabel = nullptr;

    // The two buttons that can be pressed.
    UIButton* mYesButton = nullptr;
    UIButton* mNoButton = nullptr;

    // A callback to call when the user has pressed the yes/no buttons.
    std::function<void(bool)> mCallback = nullptr;

    void OnYesButtonPressed();
    void OnNoButtonPressed();
};

} // namespace GK3

#endif
