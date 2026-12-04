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

#include "gk3/Engine/ObjectModel/RectTransform.h"

#include "gk3/Engine/Debug.h"
#include "gk3/Engine/Primitives/RectUtil.h"
#include "gk3/Engine/Rendering/Window.h"

namespace GK3 {

TYPEINFO_INIT(RectTransform, Transform, 3)
{
    TYPEINFO_VAR(RectTransform, VariableType::Vector2, mAnchorMin);
    TYPEINFO_VAR(RectTransform, VariableType::Vector2, mAnchorMax);
    TYPEINFO_VAR(RectTransform, VariableType::Vector2, mPivot);
    TYPEINFO_VAR(RectTransform, VariableType::Vector2, mAnchoredPosition);
    TYPEINFO_VAR(RectTransform, VariableType::Vector2, mSizeDelta);
}

RectTransform::RectTransform(Actor* owner) : Transform(owner)
{
    SetDirty();
}

void RectTransform::SetSizeDelta(float x, float y)
{
    SetSizeDelta(Vector2(x, y));
}

void RectTransform::SetSizeDelta(const Vector2& size)
{
    mSizeDelta = size;
    SetDirty();
}

void RectTransform::SetSizeDeltaX(float x)
{
    mSizeDelta.x = x;
    SetDirty();
}

void RectTransform::SetSizeDeltaY(float y)
{
    mSizeDelta.y = y;
    SetDirty();
}

void RectTransform::SetPivot(float x, float y)
{
    SetPivot(Vector2(x, y));
}

void RectTransform::SetPivot(const Vector2& pivot)
{
    mPivot = pivot;
    SetDirty();
}

void RectTransform::SetAnchor(AnchorPreset preset, bool setPivot)
{
    switch(preset)
    {
    case AnchorPreset::TopLeft:
        SetAnchor(Vector2(0.0f, 1.0f));
        if(setPivot) { SetPivot(Vector2(0.0f, 1.0f)); }
        break;

    case AnchorPreset::Top:
        SetAnchor(Vector2(0.5f, 1.0f));
        if(setPivot) { SetPivot(Vector2(0.5f, 1.0f)); }
        break;

    case AnchorPreset::TopStretch:
        SetAnchorMin(Vector2(0.0f, 1.0f));
        SetAnchorMax(Vector2(1.0f, 1.0f));
        if(setPivot) { SetPivot(Vector2(0.5f, 1.0f)); }
        break;

    case AnchorPreset::TopRight:
        SetAnchor(Vector2(1.0f, 1.0f));
        if(setPivot) { SetPivot(Vector2(1.0f, 1.0f)); }
        break;

    case AnchorPreset::Left:
        SetAnchor(Vector2(0.0f, 0.5f));
        if(setPivot) { SetPivot(Vector2(0.0f, 0.5f)); }
        break;

    case AnchorPreset::LeftStretch:
        SetAnchorMin(Vector2(0.0f, 0.0f));
        SetAnchorMax(Vector2(0.0f, 1.0f));
        if(setPivot) { SetPivot(Vector2(0.0f, 0.5f)); }
        break;

    case AnchorPreset::Center:
        SetAnchor(Vector2(0.5f, 0.5f));
        if(setPivot) { SetPivot(Vector2(0.5f, 0.5f)); }
        break;

    case AnchorPreset::CenterStretch:
        SetAnchorMin(Vector2(0.0f, 0.0f));
        SetAnchorMax(Vector2(1.0f, 1.0f));
        if(setPivot) { SetPivot(Vector2(0.5f, 0.5f)); }
        break;

    case AnchorPreset::Right:
        SetAnchor(Vector2(1.0f, 0.5f));
        if(setPivot) { SetPivot(Vector2(1.0f, 0.5f)); }
        break;

    case AnchorPreset::RightStretch:
        SetAnchorMin(Vector2(1.0f, 0.0f));
        SetAnchorMax(Vector2(1.0f, 1.0f));
        if(setPivot) { SetPivot(Vector2(1.0f, 0.5f)); }
        break;

    case AnchorPreset::BottomLeft:
        SetAnchor(Vector2(0.0f, 0.0f));
        if(setPivot) { SetPivot(Vector2(0.0f, 0.0f)); }
        break;

    case AnchorPreset::Bottom:
        SetAnchor(Vector2(0.5f, 0.0f));
        if(setPivot) { SetPivot(Vector2(0.5f, 0.0f)); }
        break;

    case AnchorPreset::BottomStretch:
        SetAnchorMin(Vector2(0.0f, 0.0f));
        SetAnchorMax(Vector2(1.0f, 0.0f));
        if(setPivot) { SetPivot(Vector2(0.5f, 0.0f)); }
        break;

    case AnchorPreset::BottomRight:
        SetAnchor(Vector2(1.0f, 0.0f));
        if(setPivot) { SetPivot(Vector2(1.0f, 0.0f)); }
        break;
    }
}

void RectTransform::SetAnchor(const Vector2& anchor)
{
    mAnchorMin = anchor;
    mAnchorMax = anchor;
    SetDirty();
}

void RectTransform::SetAnchorMin(const Vector2& anchorMin)
{
    mAnchorMin = anchorMin;
    SetDirty();
}

void RectTransform::SetAnchorMax(const Vector2& anchorMax)
{
    mAnchorMax = anchorMax;
    SetDirty();
}

void RectTransform::SetAnchoredPosition(float x, float y)
{
    SetAnchoredPosition(Vector2(x, y));
}

void RectTransform::SetAnchoredPosition(const Vector2& anchoredPosition)
{
    mAnchoredPosition = anchoredPosition;
    SetDirty();
}

Rect RectTransform::GetRect() const
{
    Rect parentRect;
    if(mParent == nullptr || !mParent->IsA<RectTransform>())
    {
        Vector2 windowSize = Window::GetSize();
        parentRect = Rect(0.0f, 0.0f, windowSize.x, windowSize.y);
    }
    else
    {
        RectTransform* parent = static_cast<RectTransform*>(mParent);
        parentRect = parent->GetRect();
    }
    return RectUtil::CalcLocalRect(parentRect, mAnchorMin, mAnchorMax, mSizeDelta, mPivot, mPixelPerfect);
}

Rect RectTransform::GetWorldRect(bool includeChildren)
{
    Rect localRect = GetRect();

    // "min" and "max" here should correlate to the min and max of the quad used for rendering.
    // Ex: A quad centered on origin should use min of -(mSize / 2) and max of (mSize / 2).
    // Ex: A quad with bottom-left corner at origin should use (0, 0, 0) and mSize respectively.
    // Our UI quad has a min of (0, 0) and a max of (1, 1).
    Vector2 min = localRect.GetMin();
    Vector2 max = localRect.GetMax();

    // Transform those points based on this transform's parents and scale/rotation/translation.
    min = LocalToWorldPoint(min);
    max = LocalToWorldPoint(max);
    Rect worldRect(min, max);

    // Let's say you want to get the world rect for a RectTransform, but it has a bunch of children that make up its contents.
    // This allows you to get a rect that contains all the children as well.
    if(includeChildren)
    {
        for(auto& child : mChildren)
        {
            if(child->IsA<RectTransform>() && child->IsActiveAndEnabled())
            {
                RectTransform* childRT = static_cast<RectTransform*>(child);
                worldRect.Contain(childRT->GetWorldRect(true));
            }
        }
    }

    // Return the rect.
    return worldRect;
}

Matrix4 RectTransform::GetRectToLocalMatrix()
{
    // In addition to the usual "local to world" transformation that all transforms do,
    // A rect transform may also need to first do an initial "rect to local" transformation.

    // This takes the quad used for rendering and does two things:
    // 1) Repositions the quad based on the pivot. If pivot is in bottom left, the rect min is (0, 0). If elsewhere, there's an offset.
    // 2) Scale the quad based on the rect size.
    Rect rect = GetRect();
    return Matrix4::MakeTranslate(rect.GetMin()) * Matrix4::MakeScale(rect.GetSize());
}

Vector2 RectTransform::MoveInsideRect(const Rect& otherWorldRect)
{
    // Calculate our rect, taking into account children.
    Rect ourWorldRect = GetWorldRect(true);

    // Get our min/max.
    Vector2 min = ourWorldRect.GetMin();
    Vector2 max = ourWorldRect.GetMax();

    // Get other's min/max.
    Vector2 otherMin = otherWorldRect.GetMin();
    Vector2 otherMax = otherWorldRect.GetMax();

    // If our rect is outside of other rect, calculate a diff to move it back inside.
    // BUT don't do this if we are wider/taller than the other rect - we can only be inside a rect if its bigger than us.
    Vector2 diff = Vector2::Zero;
    if(max.x - min.x < otherMax.x - otherMin.x) // we are smaller than the other rect on x-axis
    {
        if(min.x < otherMin.x)
        {
            diff.x += (otherMin.x - min.x);
        }
        if(max.x > otherMax.x)
        {
            diff.x += (otherMax.x - max.x);
        }
    }
    if(max.y - min.y < otherMax.y - otherMin.y) // we are smaller than the other rect on y-axis
    {
        if(min.y < otherMin.y)
        {
            diff.y += (otherMin.y - min.y);
        }
        if(max.y > otherMax.y)
        {
            diff.y += (otherMax.y - max.y);
        }
    }

    // The diff is in world space, but we want to apply it in local space.
    Vector3 localDiff = GetWorldToLocalMatrix().TransformVector(diff);
    SetAnchoredPosition(GetAnchoredPosition() + localDiff);

    // Can be helpful to visualize how this works.
    //Debug::DrawScreenRect(ourRect, Color32::Green);
    //Debug::DrawScreenRect(other, Color32::Red);

    // Returning the diff can help caller know if this RT was moved and by how much.
    return localDiff;
}

void RectTransform::SetPixelPerfect(bool pixelPerfect)
{
    mPixelPerfect = pixelPerfect;
    SetDirty();
}

void RectTransform::SetDirty()
{
    // Figure out parent rect and pivot.
    Rect parentRect;
    Vector2 parentPivot;
    if(mParent == nullptr || !mParent->IsA<RectTransform>())
    {
        Vector2 windowSize = Window::GetSize();
        parentRect = Rect(0.0f, 0.0f, windowSize.x, windowSize.y);
        parentPivot = Vector2(0.0f, 0.0f);
    }
    else
    {
        RectTransform* parent = static_cast<RectTransform*>(mParent);
        parentRect = parent->GetRect();
        parentPivot = parent->GetPivot();
    }

    // Update local pos x/y components.
    // Don't overwrite the z-component, which can be set freely.
    Vector2 localPos = RectUtil::CalcLocalPosition(parentRect, parentPivot, mAnchorMin, mAnchorMax, mAnchoredPosition, mPivot, mPixelPerfect);
    mLocalPosition.x = localPos.x;
    mLocalPosition.y = localPos.y;

    // Call base class version.
    Transform::SetDirty();
}

void RectTransform::OnUpdate(float deltaTime)
{
    // For debugging: visualize min/max of the rect calculated for this RectTransform.
    if(Debug::RenderRectTransformRects() || debugVisualizeRect)
    {
        // For UI, "world space" is really "screen space". Confusing, I know.
        Rect screenRect = GetWorldRect();
        Debug::DrawScreenRect(screenRect, Color32::Cyan);
    }
}

} // namespace GK3
