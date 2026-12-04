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

#include "gk3/Engine/UI/UIWidget.h"

#include "gk3/Engine/ObjectModel/Actor.h"
#include "gk3/Engine/UI/UICanvas.h"

namespace GK3 {

TYPEINFO_INIT(UIWidget, Component, 15)
{

}


UIWidget::UIWidget(Actor* owner) : Component(owner)
{
    // Get RectTransform attached to this owner.
    mRectTransform = GetOwner()->GetComponent<RectTransform>();
    assert(mRectTransform != nullptr);

    // Notify nearest canvas (if any) in transform hierarchy that widget was just added.
    UICanvas* canvas = GetOwner()->GetComponentInParents<UICanvas>();
    if(canvas != nullptr)
    {
        canvas->AddWidget(this);
    }
}

UIWidget::~UIWidget()
{
    // This is definitely a HACK - probably can be improved by refactoring how Widgets/Canvases interact.
    UICanvas::NotifyWidgetDestruct(this);
}

Matrix4 UIWidget::GetWorldTransformWithSizeForRendering()
{
    // In addition to normal local to world matrix, first offset by local rect offset to get rect in right spot.
    // And afterwards, apply size to deal with rect that isn't perfect square.
    return mRectTransform->GetLocalToWorldMatrix() * mRectTransform->GetRectToLocalMatrix();
}

} // namespace GK3
