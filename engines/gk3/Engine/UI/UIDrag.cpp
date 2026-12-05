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

#include "gk3/Engine/UI/UIDrag.h"

#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Math/MatrixUtil.h"

#include "gk3/Engine/UI/CursorManager.h"
#include "gk3/Engine/Input/InputManager.h"

namespace GK3 {

TYPEINFO_INIT(UIDrag, UIWidget, 18) {
}

UIDrag::UIDrag(Actor *owner) : UIWidget(owner) {
	SetReceivesInput(true);
}

void UIDrag::Render() {
	// Anything?
}

void UIDrag::OnPointerEnter() {
	mPointerHovering = true;
	UpdateCursor();
}

void UIDrag::OnPointerExit() {
	mPointerHovering = false;
	UpdateCursor();
}

void UIDrag::OnPointerDown() {
	mDragging = true;
	UpdateCursor();
}

void UIDrag::OnPointerUp() {
	mDragging = false;
	UpdateCursor();
}

void UIDrag::OnUpdate(float deltaTime) {
	// If dragging, update transform to follow pointer.
	if (mDragging) {
		Math::Vector2d mouseDelta = gInputManager->GetMouseDelta();
		if (mouseDelta.getSquareMagnitude() > 0.0f) {
			// If a drag direction restriction is present, limit the mouse delta to only the parts in that direction.
			// We use a vector operation known as "scalar projection" here (dot product of a unit vector with a non-unit vector) to achieve this.
			// The effect of scalar projection is to isolate the magnitude of the non-unit vector in the direction of the unit vector.
			if (mAllowedDragDirection.getSquareMagnitude() > 0) {
				float distInDragDir = mouseDelta.dotProduct(mAllowedDragDirection);
				mouseDelta = mAllowedDragDirection * distInDragDir;
			}

			// To account for scaled parent transforms, we need to convert delta from world space to local space.
			Math::Vector3d localMouseDelta = MatrixUtil::TransformVector(GetRectTransform()->GetWorldToLocalMatrix(), mouseDelta.toVector3d());

			// Move anchored position to match mouse change.
			Math::Vector2d anchoredPos = GetRectTransform()->GetAnchoredPosition();
			anchoredPos += MathUtil::ToVector2(localMouseDelta);
			GetRectTransform()->SetAnchoredPosition(anchoredPos);

			// Keep within boundary rect, if rect is valid/set.
			if (mBoundaryRectTransform != nullptr) {
				// If the boundary rect is the direct parent of the UIDrag, we can clamp anchored position in local space to keep within boundary.
				// TODO: This code assumes the pivot corresponds to the anchor, which is usually the case.
				// TODO: This code assumes a singular anchor - no stretching. AnchorMin == AnchorMax.
				if (GetRectTransform()->GetParent() == mBoundaryRectTransform &&
					MathUtil::AreEqual(GetRectTransform()->GetPivot(), GetRectTransform()->GetAnchorMin()) &&
					MathUtil::AreEqual(GetRectTransform()->GetAnchorMin(), GetRectTransform()->GetAnchorMax())) {
					// If anchor of UIDrag is bottom-left, MinX/MinY would be zero. If top-right, MinX/MinY are (-sizeDiff.x, -sizeDiff.y).
					// So multiplying by the pivot (assuming pivot corresponds to anchor position) gives correct min values.
					Math::Vector2d boundaryRectSize = mBoundaryRectTransform->GetSize();
					Math::Vector2d handleSize = GetRectTransform()->GetSize();
					float minX = (boundaryRectSize.getX() - handleSize.getX()) * -GetRectTransform()->GetPivot().getX();
					float minY = (boundaryRectSize.getY() - handleSize.getY()) * -GetRectTransform()->GetPivot().getY();

					// If anchor is bottom-left, MaxX/MaxY are just the size diff. If top-right, MaxX/MaxY are zero.
					// So multiplying by (1-pivot) (assuming pivot corresponds to anchor position) gives correct max value.
					float maxX = (boundaryRectSize.getX() - handleSize.getX()) * (1.0f - GetRectTransform()->GetPivot().getX());
					float maxY = (boundaryRectSize.getY() - handleSize.getY()) * (1.0f - GetRectTransform()->GetPivot().getY());

					// And then we can clamp anchored position and use that.
					anchoredPos.setX(MIN(maxX, MAX(anchoredPos.getX(), minX)));
					anchoredPos.setY(MIN(maxY, MAX(anchoredPos.getY(), minY)));
					GetRectTransform()->SetAnchoredPosition(anchoredPos);
				} else {
					// The clamping approach is nice because it does everything in a single coordinate space and is very accurate.
					// But if it can't be achieved, we can do everything in world space.
					// This introduces some floating point inaccuracies that can cause jitter, but it has to do worst case.
					GetRectTransform()->MoveInsideRect(mBoundaryRectTransform->GetWorldRect());
				}
			}
		}

		// Failsafe: in some edge cases, you can move the mouse in such a way (while releasing the mouse button) to avoid the OnPointerUp callback.
		// To combat this, if dragging, check for mouse up to cancel drag.
		if (!gInputManager->IsMouseButtonPressed(InputManager::MouseButton::Left)) {
			mDragging = false;
			UpdateCursor();
		}
	}
}

void UIDrag::UpdateCursor() const {
	if (mUseHighlightCursor && (mDragging || mPointerHovering)) {
		gCursorManager->UseHighlightCursor();
	} else {
		gCursorManager->UseDefaultCursor();
	}
}

} // namespace GK3
