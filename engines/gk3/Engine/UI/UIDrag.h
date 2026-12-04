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

// Attach to a UI component to enable clicking/dragging the thing.
//
#ifndef GK3_ENGINE_UI_UIDRAG_H
#define GK3_ENGINE_UI_UIDRAG_H

#include "gk3/Engine/UI/UIWidget.h"

#include "gk3/Engine/Primitives/Rect.h"
#include "Vector2.h"

namespace GK3 {

class UIDrag : public UIWidget
{
    TYPEINFO_SUB(UIDrag, UIWidget);
public:
    UIDrag(Actor* owner);

    void Render() override;

    void OnPointerEnter() override;
    void OnPointerExit() override;

    void OnPointerDown() override;
    void OnPointerUp() override;

    void SetUseHighlightCursor(bool useHighlightCursor) { mUseHighlightCursor = useHighlightCursor; }

    void SetBoundaryRectTransform(RectTransform* rectTransform) { mBoundaryRectTransform = rectTransform; }
    void SetAllowedDragDirection(const Vector2& direction) { mAllowedDragDirection = Vector2::Normalize(direction); }

    bool IsDragging() const { return mDragging; }

protected:
    void OnUpdate(float deltaTime) override;

private:
    // If true, the widget is being actively dragged.
    bool mDragging = false;

    // Is pointer over this widget?
    bool mPointerHovering = false;

    // If set, the dragged object will stay within this rect.
    RectTransform* mBoundaryRectTransform = nullptr;

    // If non-zero, dragging will be limited to only this direction (and opposite direction).
    // For example, set this to (1, 0) to only allow horizontal dragging.
    Vector2 mAllowedDragDirection;

    // If true, use highlight cursor to indicate this is interactive.
    bool mUseHighlightCursor = true;

    void UpdateCursor() const;
};

} // namespace GK3

#endif
