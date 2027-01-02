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

#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Math/MatrixUtil.h"
#include "math/matrix4.h"
#include "math/vector3d.h"
#include "math/vector2d.h"
#include "gk3/Engine/ObjectModel/RectTransform.h"

#include "gk3/Engine/Debug.h"
#include "gk3/Engine/Primitives/RectUtil.h"
#include "gk3/Engine/Rendering/Window.h"

namespace GK3 {

TYPEINFO_INIT(RectTransform, Transform, 3) {
	TYPEINFO_VAR(RectTransform, VariableType::Vector2, mAnchorMin);
	TYPEINFO_VAR(RectTransform, VariableType::Vector2, mAnchorMax);
	TYPEINFO_VAR(RectTransform, VariableType::Vector2, mPivot);
	TYPEINFO_VAR(RectTransform, VariableType::Vector2, mAnchoredPosition);
	TYPEINFO_VAR(RectTransform, VariableType::Vector2, mSizeDelta);
}

RectTransform::RectTransform(Actor *owner) : Transform(owner) {
	SetDirty();
}

void RectTransform::SetSizeDelta(float x, float y) {
	SetSizeDelta(Math::Vector2d(x, y));
}

void RectTransform::SetSizeDelta(const Math::Vector2d &size) {
	mSizeDelta = size;
	SetDirty();
}

void RectTransform::SetSizeDeltaX(float x) {
	mSizeDelta.setX(x);
	SetDirty();
}

void RectTransform::SetSizeDeltaY(float y) {
	mSizeDelta.setY(y);
	SetDirty();
}

void RectTransform::SetPivot(float x, float y) {
	SetPivot(Math::Vector2d(x, y));
}

void RectTransform::SetPivot(const Math::Vector2d &pivot) {
	mPivot = pivot;
	SetDirty();
}

void RectTransform::SetAnchor(AnchorPreset preset, bool setPivot) {
	switch (preset) {
	case AnchorPreset::TopLeft:
		SetAnchor(Math::Vector2d(0.0f, 1.0f));
		if (setPivot) {
			SetPivot(Math::Vector2d(0.0f, 1.0f));
		}
		break;

	case AnchorPreset::Top:
		SetAnchor(Math::Vector2d(0.5f, 1.0f));
		if (setPivot) {
			SetPivot(Math::Vector2d(0.5f, 1.0f));
		}
		break;

	case AnchorPreset::TopStretch:
		SetAnchorMin(Math::Vector2d(0.0f, 1.0f));
		SetAnchorMax(Math::Vector2d(1.0f, 1.0f));
		if (setPivot) {
			SetPivot(Math::Vector2d(0.5f, 1.0f));
		}
		break;

	case AnchorPreset::TopRight:
		SetAnchor(Math::Vector2d(1.0f, 1.0f));
		if (setPivot) {
			SetPivot(Math::Vector2d(1.0f, 1.0f));
		}
		break;

	case AnchorPreset::Left:
		SetAnchor(Math::Vector2d(0.0f, 0.5f));
		if (setPivot) {
			SetPivot(Math::Vector2d(0.0f, 0.5f));
		}
		break;

	case AnchorPreset::LeftStretch:
		SetAnchorMin(Math::Vector2d(0.0f, 0.0f));
		SetAnchorMax(Math::Vector2d(0.0f, 1.0f));
		if (setPivot) {
			SetPivot(Math::Vector2d(0.0f, 0.5f));
		}
		break;

	case AnchorPreset::Center:
		SetAnchor(Math::Vector2d(0.5f, 0.5f));
		if (setPivot) {
			SetPivot(Math::Vector2d(0.5f, 0.5f));
		}
		break;

	case AnchorPreset::CenterStretch:
		SetAnchorMin(Math::Vector2d(0.0f, 0.0f));
		SetAnchorMax(Math::Vector2d(1.0f, 1.0f));
		if (setPivot) {
			SetPivot(Math::Vector2d(0.5f, 0.5f));
		}
		break;

	case AnchorPreset::Right:
		SetAnchor(Math::Vector2d(1.0f, 0.5f));
		if (setPivot) {
			SetPivot(Math::Vector2d(1.0f, 0.5f));
		}
		break;

	case AnchorPreset::RightStretch:
		SetAnchorMin(Math::Vector2d(1.0f, 0.0f));
		SetAnchorMax(Math::Vector2d(1.0f, 1.0f));
		if (setPivot) {
			SetPivot(Math::Vector2d(1.0f, 0.5f));
		}
		break;

	case AnchorPreset::BottomLeft:
		SetAnchor(Math::Vector2d(0.0f, 0.0f));
		if (setPivot) {
			SetPivot(Math::Vector2d(0.0f, 0.0f));
		}
		break;

	case AnchorPreset::Bottom:
		SetAnchor(Math::Vector2d(0.5f, 0.0f));
		if (setPivot) {
			SetPivot(Math::Vector2d(0.5f, 0.0f));
		}
		break;

	case AnchorPreset::BottomStretch:
		SetAnchorMin(Math::Vector2d(0.0f, 0.0f));
		SetAnchorMax(Math::Vector2d(1.0f, 0.0f));
		if (setPivot) {
			SetPivot(Math::Vector2d(0.5f, 0.0f));
		}
		break;

	case AnchorPreset::BottomRight:
		SetAnchor(Math::Vector2d(1.0f, 0.0f));
		if (setPivot) {
			SetPivot(Math::Vector2d(1.0f, 0.0f));
		}
		break;
	}
}

void RectTransform::SetAnchor(const Math::Vector2d &anchor) {
	mAnchorMin = anchor;
	mAnchorMax = anchor;
	SetDirty();
}

void RectTransform::SetAnchorMin(const Math::Vector2d &anchorMin) {
	mAnchorMin = anchorMin;
	SetDirty();
}

void RectTransform::SetAnchorMax(const Math::Vector2d &anchorMax) {
	mAnchorMax = anchorMax;
	SetDirty();
}

void RectTransform::SetAnchoredPosition(float x, float y) {
	SetAnchoredPosition(Math::Vector2d(x, y));
}

void RectTransform::SetAnchoredPosition(const Math::Vector2d &anchoredPosition) {
	mAnchoredPosition = anchoredPosition;
	SetDirty();
}

Rect RectTransform::GetRect() const {
	Rect parentRect;
	if (mParent == nullptr || !mParent->IsA<RectTransform>()) {
		Math::Vector2d windowSize = Window::GetSize();
		parentRect = Rect(0.0f, 0.0f, windowSize.getX(), windowSize.getY());
	} else {
		RectTransform *parent = static_cast<RectTransform *>(mParent);
		parentRect = parent->GetRect();
	}
	return RectUtil::CalcLocalRect(parentRect, mAnchorMin, mAnchorMax, mSizeDelta, mPivot, mPixelPerfect);
}

Rect RectTransform::GetWorldRect(bool includeChildren) {
	Rect localRect = GetRect();

	// "min" and "max" here should correlate to the min and max of the quad used for rendering.
	// Ex: A quad centered on origin should use min of -(mSize / 2) and max of (mSize / 2).
	// Ex: A quad with bottom-left corner at origin should use (0, 0, 0) and mSize respectively.
	// Our UI quad has a min of (0, 0) and a max of (1, 1).
	Math::Vector2d min = localRect.GetMin();
	Math::Vector2d max = localRect.GetMax();

	// Transform those points based on this transform's parents and scale/rotation/translation.
	min = MathUtil::ToVector2(LocalToWorldPoint(min.toVector3d()));
	max = MathUtil::ToVector2(LocalToWorldPoint(max.toVector3d()));
	Rect worldRect(min, max);

	// Let's say you want to get the world rect for a RectTransform, but it has a bunch of children that make up its contents.
	// This allows you to get a rect that contains all the children as well.
	if (includeChildren) {
		for (auto &child : mChildren) {
			if (child->IsA<RectTransform>() && child->IsActiveAndEnabled()) {
				RectTransform *childRT = static_cast<RectTransform *>(child);
				worldRect.Contain(childRT->GetWorldRect(true));
			}
		}
	}

	// Return the rect.
	return worldRect;
}

Math::Matrix4 RectTransform::GetRectToLocalMatrix() {
	// In addition to the usual "local to world" transformation that all transforms do,
	// A rect transform may also need to first do an initial "rect to local" transformation.

	// This takes the quad used for rendering and does two things:
	// 1) Repositions the quad based on the pivot. If pivot is in bottom left, the rect min is (0, 0). If elsewhere, there's an offset.
	// 2) Scale the quad based on the rect size.
	Rect rect = GetRect();
	return MatrixUtil::MakeTranslate(rect.GetMin().toVector3d()) * MatrixUtil::MakeScale(rect.GetSize().toVector3d());
}

Math::Vector2d RectTransform::MoveInsideRect(const Rect &otherWorldRect) {
	// Calculate our rect, taking into account children.
	Rect ourWorldRect = GetWorldRect(true);

	// Get our min/max.
	Math::Vector2d min = ourWorldRect.GetMin();
	Math::Vector2d max = ourWorldRect.GetMax();

	// Get other's min/max.
	Math::Vector2d otherMin = otherWorldRect.GetMin();
	Math::Vector2d otherMax = otherWorldRect.GetMax();

	// If our rect is outside of other rect, calculate a diff to move it back inside.
	// BUT don't do this if we are wider/taller than the other rect - we can only be inside a rect if its bigger than us.
	Math::Vector2d diff = Math::Vector2d();
	if (max.getX() - min.getX() < otherMax.getX() - otherMin.getX()) // we are smaller than the other rect on x-axis
	{
		if (min.getX() < otherMin.getX()) {
			diff.setX(diff.getX() + (otherMin.getX() - min.getX()));
		}
		if (max.getX() > otherMax.getX()) {
			diff.setX(diff.getX() + (otherMax.getX() - max.getX()));
		}
	}
	if (max.getY() - min.getY() < otherMax.getY() - otherMin.getY()) // we are smaller than the other rect on y-axis
	{
		if (min.getY() < otherMin.getY()) {
			diff.setY(diff.getY() + (otherMin.getY() - min.getY()));
		}
		if (max.getY() > otherMax.getY()) {
			diff.setY(diff.getY() + (otherMax.getY() - max.getY()));
		}
	}

	// The diff is in world space, but we want to apply it in local space.
	Math::Vector2d localDiff = MathUtil::ToVector2(MatrixUtil::TransformVector(GetWorldToLocalMatrix(), diff.toVector3d()));
	SetAnchoredPosition(GetAnchoredPosition() + localDiff);

	// Can be helpful to visualize how this works.
	// Debug::DrawScreenRect(ourRect, Color32::Green);
	// Debug::DrawScreenRect(other, Color32::Red);

	// Returning the diff can help caller know if this RT was moved and by how much.
	return localDiff;
}

void RectTransform::SetPixelPerfect(bool pixelPerfect) {
	mPixelPerfect = pixelPerfect;
	SetDirty();
}

void RectTransform::SetDirty() {
	// Figure out parent rect and pivot.
	Rect parentRect;
	Math::Vector2d parentPivot;
	if (mParent == nullptr || !mParent->IsA<RectTransform>()) {
		Math::Vector2d windowSize = Window::GetSize();
		parentRect = Rect(0.0f, 0.0f, windowSize.getX(), windowSize.getY());
		parentPivot = Math::Vector2d(0.0f, 0.0f);
	} else {
		RectTransform *parent = static_cast<RectTransform *>(mParent);
		parentRect = parent->GetRect();
		parentPivot = parent->GetPivot();
	}

	// Update local pos x/y components.
	// Don't overwrite the z-component, which can be set freely.
	Math::Vector2d localPos = RectUtil::CalcLocalPosition(parentRect, parentPivot, mAnchorMin, mAnchorMax, mAnchoredPosition, mPivot, mPixelPerfect);
	mLocalPosition.x() = localPos.getX();
	mLocalPosition.y() = localPos.getY();

	// Call base class version.
	Transform::SetDirty();
}

void RectTransform::OnUpdate(float deltaTime) {
	// For debugging: visualize min/max of the rect calculated for this RectTransform.
	if (Debug::RenderRectTransformRects() || debugVisualizeRect) {
		// For UI, "world space" is really "screen space". Confusing, I know.
		Rect screenRect = GetWorldRect();
		Debug::DrawScreenRect(screenRect, Color32::Cyan);
	}
}

} // namespace GK3
