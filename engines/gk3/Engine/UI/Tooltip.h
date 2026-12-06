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

// A tooltip is a piece of text that displays when you hover your cursor over something for awhile.
// It usually provides extra context/info about what some other UI element does.
//
#ifndef GK3_ENGINE_UI_TOOLTIP_H
#define GK3_ENGINE_UI_TOOLTIP_H

#include "gk3/Engine/ObjectModel/Actor.h"
#include "math/vector4d.h"

namespace GK3 {

class Font;
class RectTransform;
class UILabel;
class UIWidget;

class Tooltip : public Actor {
public:
	static Tooltip *Get();

	// Forgets the tooltip instance (call after all actors have been deleted).
	static void ResetState();

	Tooltip();

	void Show(const Common::String &text, UIWidget *hoverWidget = nullptr, bool debug = false);
	void Hide();

protected:
	void OnUpdate(float deltaTime) override;

private:
	// The root of the tooltip.
	RectTransform *mRoot = nullptr;

	// The label in the tooltip.
	UILabel *mLabel = nullptr;

	// Fonts used for the tooltop. Tooltips usually show in non-debug mode, but it's an option!
	Font *mFont = nullptr;
	Font *mDebugFont = nullptr;

	// Delays before the tooltip fully shows.
	// The "quick" variant applies if Show was called when this tooltip was already previously showing.
	float mShowDelay = 0.6f;
	float mQuickShowDelay = 0.2f;

	// The amount of padding to put around the text within the tooltip frame/border.
	Math::Vector4d mTextPadding; // left, top, right, bottom

	// When "Show" is called, there is possibly a delay before we *actually* show.
	float mShowDelayTimer = 0.0f;

	// How long the tooltip has been hidden.
	float mHiddenTimer = 0.0f;

	// If set, the tooltip is associated with a specific widget that the mouse must be hovering.
	// If the mouse is no longer hovering this widget, the tooltip hides itself.
	UIWidget *mHoverWidget = nullptr;
};

} // namespace GK3

#endif
