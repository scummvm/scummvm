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

// This is a popup that shows Gabe/Grace typing some input into a popup.
// It's "fake" because the in-game character types, not the player - it's all performative.
//
// It's non-interactive, but it's complex enough and used in multiple spots in the UI.
// So a helper class makes sense.
//
#ifndef GK3_GK3_UI_SIDNEY_COMPONENTS_SIDNEYFAKEINPUTPOPUP_H
#define GK3_GK3_UI_SIDNEY_COMPONENTS_SIDNEYFAKEINPUTPOPUP_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include "gk3/Engine/Util/Function.h"
#include "common/str.h"
#include "math/vector2d.h"

namespace GK3 {

class SidneyButton;
class UILabel;

class SidneyFakeInputPopup : public Actor {
public:
	SidneyFakeInputPopup(Actor *parent, const Common::String &name);

	void Show(const Common::String &headerText, const Common::String &promptText, const Common::String &textToType, Function<void()> doneCallback = nullptr);
	void Hide();

protected:
	void OnUpdate(float deltaTime) override;

private:
	// A header explaining what this popup is (e.g. "Input Complete" or "Add Text Label").
	UILabel *mHeaderLabel = nullptr;

	// A label that displays what is being inputed (e.g. "File Name:" or "Enter Text:").
	UILabel *mPromptLabel = nullptr;

	// The input that is being entered.
	UILabel *mInputLabel = nullptr;

	// A button to confirm the input.
	SidneyButton *mOKButton = nullptr;

	// The in-game character "types" the name of the file before adding it.
	// We use these variables to track the state of the text being typed.
	Common::String mTextToType;
	int mTextToTypeLength = 0;
	int mTextToTypeIndex = -1;

	// To simulate distinct keystrokes while typing, we use a timer with randomized duration.
	const Math::Vector2d kMinMaxTypeInterval = Math::Vector2d(0.2f, 0.5f);
	float mTextToTypeTimer = 0.0f;

	// A callback to fire when the fake typing is done.
	Function<void()> mDoneCallback = nullptr;
};

} // namespace GK3

#endif
