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

// A UI that appears when the the player needs to choose an action to
// perform, either during a conversation (picking a topic) or when exploring
// the environment (examining, opening, taking, etc).
//
#ifndef GK3_GK3_ACTIONS_ACTIONBAR_H
#define GK3_GK3_ACTIONS_ACTIONBAR_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include "gk3/Engine/Util/Function.h"
#include "common/stack.h"
#include "common/str.h"
#include "common/array.h"

#include "gk3/GK3/Actions/ActionManager.h"
#include "gk3/GK3/Actions/NVC.h"

namespace GK3 {

struct VerbIcon;
class RectTransform;
class UIButton;

class ActionBar : public Actor {
public:
	ActionBar();

	void Show(const Common::String &noun, VerbType verbType, Common::Array<const Action *> actions,
			  Function<void(const Action *)> executeCallback, Function<void()> cancelCallback,
			  bool centerOnPointer = false);
	void Hide(bool cancel);
	bool IsShowing() const;

	bool HasVerb(const Common::String &verb) const;
	int GetVerbIndex(const Common::String &verb) const;
	void AddVerbToFront(const Common::String &verb, const Function<void()> &callback);
	void AddVerbToBack(const Common::String &verb, const Function<void()> &callback);
	void AddVerbAtIndex(const Common::String &verb, int index, const Function<void()> &callback);
	void SetVerbEnabled(const Common::String &verb, bool enabled);
	void RemoveVerb(const Common::String &verb);

	void SetAllowCancel(bool allowCancel) { mAllowCancel = allowCancel; }

	void SetAllowDismiss(bool allowDismiss) { mAllowDismiss = allowDismiss; }
	bool CanDismiss() const { return mAllowDismiss; }
	void Dismiss();

protected:
	void OnUpdate(float deltaTime) override;

private:
	// If true, a cancel button is displayed. Pressing it will hide the action bar.
	// This may be disabled in situations where the bar is not allowed to be canceled.
	bool mAllowCancel = true;

	// If true, the bar can be dismissed by clicking outside of it, or pressing escape.
	// This may be disabled when the bar can't be dismissed (forced to make a choice).
	bool mAllowDismiss = true;

	// A large clickable area behind the action bar that stops scene interaction while visible.
	UIButton *mSceneBlockerButton = nullptr;

	// A transform that is parent for all buttons.
	RectTransform *mButtonHolder = nullptr;

	// Buttons that are created, but not shown. These can be reused when needed.
	Common::Stack<UIButton *> mFreeButtons;

	// The buttons currently showing on the action bar, in order left-to-right.
	struct ActionButton {
		Common::String verb;
		UIButton *button = nullptr;
	};
	Common::Array<ActionButton> mButtons;

	// Currently showing inventory button?
	bool mHasInventoryItemButton = false;

	// Callback that executes if the action bar is canceled.
	// This IS NOT the same as hiding! Cancel only happens if cancel button is pressed, click outside action bar, or press backspace.
	Function<void()> mCancelCallback = nullptr;

	UIButton *AddButton(int index, const VerbIcon &buttonIcon, const Common::String &verb);
	void RefreshButtonLayout();

	void CenterOnPointer();
	void KeepOnScreen();

	void OnCancelButtonPressed();
};

} // namespace GK3

#endif
