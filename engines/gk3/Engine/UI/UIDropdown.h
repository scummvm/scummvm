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

// A dropdown allows you to select a text option from a list of choices.
//
#ifndef GK3_ENGINE_UI_UIDROPDOWN_H
#define GK3_ENGINE_UI_UIDROPDOWN_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include <functional>
#include <string>
#include <vector>

namespace GK3 {

class RectTransform;
class UIButton;
class UIImage;
class UILabel;
class UIScrollbar;

class UIDropdown : public Actor
{
public:
    UIDropdown(const std::string& name, Actor* parent);
    UIDropdown(Actor* parent);

    void SetMaxVisibleChoices(int max) { mMaxVisibleChoices = max; }

    void SetChoices(const std::vector<std::string>& choices);
    void SetCurrentChoice(const std::string& choice);

    void SetCallback(std::function<void(int)> callback) { mCallback = callback; }

protected:
    void OnUpdate(float deltaTime) override;

private:
    // The button you press to expand the dropdown and show the choice box.
    UIButton* mExpandButton = nullptr;

    // The text showing the currently selected choice.
    UILabel* mCurrentChoiceLabel = nullptr;

    // The box that contains the choices you can select. Appears when expand button is pressed.
    RectTransform* mChoiceBoxRT = nullptr;

    // A giant button that blocks all input when the choice box is up.
    // When a dropdown choice box is opened, no other UI or scene element is interactive.
    UIButton* mChoiceBoxInputBlocker = nullptr;

    // The UI elements for each choice.
    struct ChoiceUI
    {
        RectTransform* transform = nullptr;
        UILabel* label = nullptr;
        UIButton* button = nullptr;
    };
    std::vector<ChoiceUI> mChoiceUIs;

    // A scrollbar that displays when there are more options than can be seen at once in the dropdown.
    UIScrollbar* mScrollbar = nullptr;

    // All choices that can be selected.
    std::vector<std::string> mChoices;

    // A callback for when the dropdown selection changes.
    // Passes the index of the choice that was selected, and caller can decide what to do with that.
    std::function<void(int)> mCallback;

    // Max choices to show at one time. Additional choices are available by scrolling. 0 means no maximum...
    int mMaxVisibleChoices = 0;

    // This is the offset/index of the selection at the top of the list; mainly used while scrolling.
    int mChoicesOffset = 0;

    void ShowChoiceBox();
    void HideChoiceBox();

    void DecrementChoiceOffset();
    void IncrementChoiceOffset();

    void RefreshChoicesUI();

    void OnExpandButtonPressed();
    void OnSelectionPressed(UIButton* button);

    void RefreshScrollbarPosition();
    void OnScrollbarUpArrowPressed();
    void OnScrollbarDownArrowPressed();
    void OnScrollbarValueChanged(float value);
};

} // namespace GK3

#endif
