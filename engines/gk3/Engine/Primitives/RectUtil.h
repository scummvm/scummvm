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

// Utilities for dealing with Rects, primarily in relation to RectTransforms.
//
#ifndef GK3_ENGINE_PRIMITIVES_RECTUTIL_H
#define GK3_ENGINE_PRIMITIVES_RECTUTIL_H

#include "gk3/Engine/Primitives/Rect.h"
#include "Vector2.h"
#include "Vector3.h"

namespace GK3 {

namespace RectUtil
{
    // Given parent rect and child anchors, calculates child's anchor rect in parent's local space.
    Rect CalcAnchorRect(const Rect& parentRect, const Vector2& anchorMin, const Vector2& anchorMax);

    // Given parent rect and child anchors/size/pivot, calculates rect in child's local space.
    Rect CalcLocalRect(const Rect& parentRect, const Vector2& anchorMin, const Vector2& anchorMax,
                       const Vector2& sizeDelta, const Vector2& pivot, bool pixelPerfect = true);

    // Given parent rect/pivot and child's anchors/anchorPos/pivot, calculates child's local position in parent's space.
    Vector2 CalcLocalPosition(const Rect& parentRect, const Vector2& parentPivot, const Vector2& anchorMin, const Vector2& anchorMax,
                              const Vector2& anchoredPosition, const Vector2& pivot, bool pixelPerfect = true);
}

} // namespace GK3

#endif
