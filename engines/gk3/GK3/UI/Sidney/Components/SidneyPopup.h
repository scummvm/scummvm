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

// A popup in the Sidney UI. Supports many popup variations.
//
#ifndef GK3_GK3_UI_SIDNEY_COMPONENTS_SIDNEYPOPUP_H
#define GK3_GK3_UI_SIDNEY_COMPONENTS_SIDNEYPOPUP_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include <functional>
#include <string>

#include "gk3/Engine/UI/UILabel.h"

namespace GK3 {

class SidneyButton;
class Texture;
class UIImage;
class UITextInput;

class SidneyPopup : public Actor
{
public:
    SidneyPopup(Actor* parent);

    void ResetToDefaults();

    void SetWindowPosition(const Vector2& position);
    void SetWindowSize(const Vector2& size);

    void SetText(const std::string& message);
    void SetTextAlignment(HorizontalAlignment textAlignment);

    void SetImage(Texture* texture);

    void ShowNoButton();
    void ShowOneButton(const std::function<void()>& callback = nullptr);
    void ShowTwoButton(const std::function<void()>& yesCallback);
    void ShowThreeButton(const std::function<void(int)>& callback);
    void ShowTextInput(const std::function<void(const std::string&)>& submitCallback);

    void Hide();

protected:
    void OnUpdate(float deltaTime) override;

private:
    // Popup window; contains the content and buttons within the larger screen area.
    Actor* mWindow = nullptr;

    // A message displayed in the popup window.
    UILabel* mMessage = nullptr;

    // An image that is optionally displayed above the message.
    UIImage* mImage = nullptr;

    // For one button variant, the button to press to confirm message.
    SidneyButton* mOKButton = nullptr;

    // For the two button variant, yes and no buttons to press.
    SidneyButton* mYesButton = nullptr;
    SidneyButton* mNoButton = nullptr;

    // For the three button variant...
    SidneyButton* mLeftButton = nullptr;
    SidneyButton* mCenterButton = nullptr;
    SidneyButton* mRightButton = nullptr;

    // For the text input version of the popup, a text input field.
    UITextInput* mTextInput = nullptr;

    // A callback for when the text input is submitted.
    std::function<void(const std::string&)> mTextInputSubmitCallback = nullptr;
};

} // namespace GK3

#endif
