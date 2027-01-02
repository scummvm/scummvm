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

#include "gk3/Engine/Primitives/RectUtil.h"

namespace GK3 {

Rect RectUtil::CalcAnchorRect(const Rect &parentRect, const Math::Vector2d &anchorMin, const Math::Vector2d &anchorMax) {
	// Get points correlating to min/max anchors in parent rect.
	// Then, construct a rect from those two points!
	return Rect(parentRect.GetPoint(anchorMin), parentRect.GetPoint(anchorMax));
}

Rect RectUtil::CalcLocalRect(const Rect &parentRect, const Math::Vector2d &anchorMin, const Math::Vector2d &anchorMax,
							 const Math::Vector2d &sizeDelta, const Math::Vector2d &pivot, bool pixelPerfect) {
	// Calculate the anchor rect, which is some rect relative to parent rect based on min/max anchors.
	Rect anchorRect = RectUtil::CalcAnchorRect(parentRect, anchorMin, anchorMax);

	// Calculate final rect width/height, which is just the anchor rect size plus the size delta.
	float rectWidth = anchorRect.GetSize().getX() + sizeDelta.getX();
	float rectHeight = anchorRect.GetSize().getY() + sizeDelta.getY();

	// Local x/y pos of the rect is dictated by pivot as well.
	// If pivot is (0,0), lower-left corner of rect is (0,0). If pivot is (1,1), lower-left corner is (-width, -height).
	float rectXPos = -(rectWidth * pivot.getX());
	float rectYPos = -(rectHeight * pivot.getY());

	// Especially when dealing with UI and 2D text rendering, it can be important to maintain "pixel perfect" positioning of rects.
	// For the time being, I'm going to do this for ALL rects, but it could make sense to add a "pixelPerfect" parameter, or do this in the caller when needed.
	if (pixelPerfect) {
		rectXPos = roundf(rectXPos);
		rectYPos = roundf(rectYPos);
		rectWidth = roundf(rectWidth);
		rectHeight = roundf(rectHeight);
	}

	// Construct the final thing - a rect relative to pivot point in local space!
	return Rect(rectXPos, rectYPos, rectWidth, rectHeight);
}

Math::Vector2d RectUtil::CalcLocalPosition(const Rect &parentRect, const Math::Vector2d &parentPivot, const Math::Vector2d &anchorMin, const Math::Vector2d &anchorMax,
										   const Math::Vector2d &anchoredPosition, const Math::Vector2d &pivot, bool pixelPerfect) {
	Math::Vector2d parentOriginPos = parentRect.GetPoint(parentPivot);

	// Calculate the anchor rect, which is some rect relative to parent rect based on min/max anchors.
	Rect anchorRect = RectUtil::CalcAnchorRect(parentRect, anchorMin, anchorMax);
	Math::Vector2d anchorPos = anchorRect.GetPoint(pivot) + anchoredPosition;

	Math::Vector2d localPosition = anchorPos - parentOriginPos;
	if (pixelPerfect) {
		localPosition.setX(roundf(localPosition.getX()));
		localPosition.setY(roundf(localPosition.getY()));
	}
	return localPosition;
}

} // namespace GK3
