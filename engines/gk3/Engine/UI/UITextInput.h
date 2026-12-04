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

// A text field allows the user to enter text.
//
#ifndef GK3_ENGINE_UI_UITEXTINPUT_H
#define GK3_ENGINE_UI_UITEXTINPUT_H

#include "gk3/Engine/UI/UILabel.h"

#include "gk3/Engine/Input/TextInput.h"

namespace GK3 {

class UITextInput : public UILabel
{
    TYPEINFO_SUB(UITextInput, UILabel);
public:
    UITextInput(Actor* owner);

    void Render() override;

    void Focus();
    void Unfocus();
    bool IsFocused() const { return mFocused; }
    void AllowInputToChangeFocus(bool allow) { mAllowInputToChangeFocus = allow; }

    void SetMaxLength(int maxLength) { mTextInput.SetMaxLength(maxLength); }

    void Clear();

    void SetCaret(UIWidget* caret);
    void SetCaretBlinkInterval(float interval) { mCaretBlinkInterval = interval; }

protected:
    void OnDisable() override;
    void OnUpdate(float deltaTime) override;

private:
    // If true, user input can change whether this text input is focused or not.
    bool mAllowInputToChangeFocus = true;

    // Is the text input field focused?
    // If so, typing text will fill in the input field!
    bool mFocused = false;

    // Contains our text input buffer.
    TextInput mTextInput;

    // Optionally, a caret (i.e. text cursor) can be provided.
    UIWidget* mCaret = nullptr;
    float mCaretBlinkInterval = 0.0f;
    float mCaretBlickTimer = 0.0f;

    void UpdateCaretPosition();
};

} // namespace GK3

#endif
