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

// Base class for any UI element, called a "widget".
//
#ifndef GK3_ENGINE_UI_UIWIDGET_H
#define GK3_ENGINE_UI_UIWIDGET_H

#include "gk3/Engine/ObjectModel/Component.h"

#include "gk3/Engine/ObjectModel/RectTransform.h"
#include "math/matrix4.h"

namespace GK3 {

enum class UIWidgetInputMode {
	ReceivesNoInput,         // Widget can't receive any input.
	ReceivesInputWithinRect, // Widget receives input if pointer is over the widget's rect. Most common/normal approach.
	ReceivesAllInput         // Widget ALWAYS receives input. Used mainly for fullscreen input capture.
};

class UICanvas;

class UIWidget : public Component {
	TYPEINFO_SUB(UIWidget, Component);
	friend class UICanvas;

public:
	UIWidget(Actor *actor);
	virtual ~UIWidget();

	virtual void Render() {}

	// Called when pointer enters/exits the bounds of this widget.
	virtual void OnPointerEnter() {}
	virtual void OnPointerExit() {}

	// Called when pointer down/up when within the bounds of this widget.
	virtual void OnPointerDown() {}
	virtual void OnPointerUp() {}

	RectTransform *GetRectTransform() const { return mRectTransform; }

	void SetReceivesInput(bool receivesInput) { mInputMode = receivesInput ? UIWidgetInputMode::ReceivesInputWithinRect : UIWidgetInputMode::ReceivesNoInput; }
	bool ReceivesInput() const { return mInputMode != UIWidgetInputMode::ReceivesNoInput; }

	void SetInputMode(UIWidgetInputMode inputMode) { mInputMode = inputMode; }
	UIWidgetInputMode GetInputMode() const { return mInputMode; }

	virtual void SetDirty() {}

protected:
	Math::Matrix4 GetWorldTransformWithSizeForRendering();

private:
	// The canvas this widget is rendered and receives input from (if any). The widget removes itself from it when destroyed.
	// The canvas clears this if it is destroyed first.
	UICanvas *mCanvas = nullptr;

	// UI widgets usually rely heavily on a RectTransform.
	// So, we cache it here.
	RectTransform *mRectTransform = nullptr;

	// If a widget receives input, its "OnPointer" functions are called
	// AND it can block interaction with the scene (since it can "eat" inputs).
	UIWidgetInputMode mInputMode = UIWidgetInputMode::ReceivesNoInput;
};

} // namespace GK3

#endif
