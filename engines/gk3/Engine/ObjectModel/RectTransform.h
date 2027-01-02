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

// A transform that transforms not just a point in 3D space,
// but a rectangular area. Most useful for UI.
//
#ifndef GK3_ENGINE_OBJECTMODEL_RECTTRANSFORM_H
#define GK3_ENGINE_OBJECTMODEL_RECTTRANSFORM_H

#include "gk3/Engine/ObjectModel/Transform.h"

#include "gk3/Engine/Primitives/Rect.h"
#include "math/matrix4.h"
#include "math/vector2d.h"

namespace GK3 {

enum class AnchorPreset {
	TopLeft,
	Top,
	TopStretch,
	TopRight,

	Left,
	LeftStretch,
	Center,
	CenterStretch,
	Right,
	RightStretch,

	BottomLeft,
	Bottom,
	BottomStretch,
	BottomRight,
};

class RectTransform : public Transform {
	TYPEINFO_SUB(RectTransform, Transform);

public:
	// HACK: setting anchors/pivots/sizes can be a bit hard to visualize and error-prone.
	// By setting this to true, this RT will show its debug visualization.
	bool debugVisualizeRect = false;

	RectTransform(Actor *owner);

	void SetSizeDelta(float x, float y);
	void SetSizeDelta(const Math::Vector2d &size);
	void SetSizeDeltaX(float x);
	void SetSizeDeltaY(float y);
	const Math::Vector2d &GetSizeDelta() const { return mSizeDelta; }

	void SetPivot(float x, float y);
	void SetPivot(const Math::Vector2d &pivot);
	const Math::Vector2d &GetPivot() const { return mPivot; }

	void SetAnchor(AnchorPreset preset, bool setPivot = true);
	void SetAnchor(float x, float y) { SetAnchor(Math::Vector2d(x, y)); }
	void SetAnchor(const Math::Vector2d &anchor);

	void SetAnchorMin(const Math::Vector2d &anchorMin);
	void SetAnchorMax(const Math::Vector2d &anchorMax);
	void SetAnchorMin(float x, float y) { SetAnchorMin(Math::Vector2d(x, y)); }
	void SetAnchorMax(float x, float y) { SetAnchorMax(Math::Vector2d(x, y)); }
	const Math::Vector2d &GetAnchorMin() const { return mAnchorMin; }
	const Math::Vector2d &GetAnchorMax() const { return mAnchorMax; }

	void SetAnchoredPosition(float x, float y);
	void SetAnchoredPosition(const Math::Vector2d &anchoredPosition);
	const Math::Vector2d &GetAnchoredPosition() const { return mAnchoredPosition; }

	// Rect width/height
	Math::Vector2d GetSize() const { return GetRect().GetSize(); }

	// Rects!
	Rect GetRect() const;
	Rect GetWorldRect(bool includeChildren = false);
	Math::Matrix4 GetRectToLocalMatrix();

	// Sometimes, you want to make sure a RectTransform is inside of some Rect area.
	// Good example: a UI widget (action bar, option bar) that you want to keep within the screen rect.
	Math::Vector2d MoveInsideRect(const Rect &otherWorldRect);

	void SetPixelPerfect(bool pixelPerfect);

	void SetDirty() override;

protected:
	void OnUpdate(float deltaTime) override;

private:
	// Identifies an anchor rect that is used to position & size this RectTransform relative to its parent's Rect.
	// If values are equal, the anchor is a single point (anchored position defines offset from that point).
	// If values aren't equal, the anchor is 2 or 4 points. In this case, size is controlled by min/max and anchor offsets. Anchored position is an offset from the midpoint.
	Math::Vector2d mAnchorMin = Math::Vector2d(0.5f, 0.5f); // Equates to left/bottom
	Math::Vector2d mAnchorMax = Math::Vector2d(0.5f, 0.5f); // Equates to right/top

	// The pivot identifies this transform's origin. Another way to look at it is that it defines the position of the Rect relative to the local origin.
	// Pivot is a normalized value (0-1). (0, 0) is bottom-left, (1, 1) is top-right, (0.5, 0.5) is center.
	// Values beyond 0-1 are also possible - this will put the pivot outside the rect by some amount (every "1" unit equates to the width/height of the rect).
	Math::Vector2d mPivot = Math::Vector2d(0.5f, 0.5f);

	// When anchor axis has equal values, this defines an offset from that value.
	// When anchor axis has unequal values, this defines an offset from the midpoint of the two anchors.
	Math::Vector2d mAnchoredPosition = Math::Vector2d();

	// The size of the rect area (width/height).
	// This can usually be set as desired, but it may be overridden by anchor logic in some cases.
	Math::Vector2d mSizeDelta = Math::Vector2d(100.0f, 100.0f);

	// If true, the RectTransform will only use whole numbers for the x/y local position and rect size calculations.
	bool mPixelPerfect = true;
};

} // namespace GK3

#endif
