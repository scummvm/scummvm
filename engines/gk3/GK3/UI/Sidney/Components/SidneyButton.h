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

// Throughout Sidney, there is a recurring button that has some special behavior:
// 1) Uses a nine-slice gray/yellow border.
// 2) The border highlights when hovered.
// 3) Clicking the button plays a short animation before actually performing the button action.
// 4) The button can be clicked programmatically for some short cutscenes.
//
// This class encompasses that behavior in a reusable Actor.
//
#ifndef GK3_GK3_UI_SIDNEY_COMPONENTS_SIDNEYBUTTON_H
#define GK3_GK3_UI_SIDNEY_COMPONENTS_SIDNEYBUTTON_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include "gk3/Engine/Util/Function.h"

#include "gk3/Engine/UI/UILabel.h"

namespace GK3 {

class Audio;
class Font;
class RectTransform;
class UIButton;
class UINineSlice;

class SidneyButton : public Actor {
public:
	SidneyButton(const Common::String &name, Actor *parent);
	SidneyButton(Actor *parent);

	RectTransform *GetRectTransform() const { return static_cast<RectTransform *>(GetTransform()); }
	float GetWidth() const { return GetRectTransform()->GetSizeDelta().getX(); }
	void SetWidth(float width) { GetRectTransform()->SetSizeDeltaX(width); }
	float GetHeight() const { return GetRectTransform()->GetSizeDelta().getY(); }
	void SetHeight(float height) { GetRectTransform()->SetSizeDeltaY(height); }

	UILabel *GetLabel() const { return mLabel; }
	void SetFont(Font *font, Font *disabledFont = nullptr);
	void SetText(const Common::String &text);
	void SetTextAlignment(HorizontalAlignment alignment);

	UIButton *GetButton() const { return mButton; }
	void SetPressCallback(const Function<void()> &callback) { mPressCallback = callback; }
	void SetPressAudio(Audio *audio) { mPressAudio = audio; }
	void Press();

	bool IsAnimating() const { return mPressAnimTimer > 0.0f; }

	void SetSelected(bool selected) { mSelected = selected; }

protected:
	void OnUpdate(float deltaTime) override;

private:
	// Text label on the button.
	UILabel *mLabel = nullptr;

	// Fonts to use when button is interactable and not.
	Font *mFont = nullptr;
	Font *mDisabledFont = nullptr;

	// Colored border around the button.
	UINineSlice *mBorder = nullptr;

	// Clickable/hoverable area of the button.
	UIButton *mButton = nullptr;

	// When you press this button, the callback doesn't occur right away.
	// A short "blink" anim with some SFX plays, and then the callback executes.
	float mPressAnimTimer = 0.0f;
	Function<void()> mPressCallback;

	// The audio to play when the button is pressed.
	// This is actually super inconsistent in the original game - unclear what the rhyme or reason is.
	Audio *mPressAudio = nullptr;

	// If a Sidney button is "selected", it means that it will stay highlighted gold, even after pressing it or no longer hovering it.
	// This is used to simulate "radio button group" style behavior.
	bool mSelected = false;
};

} // namespace GK3

#endif
