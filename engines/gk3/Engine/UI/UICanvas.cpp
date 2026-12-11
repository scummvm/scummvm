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

#include "gk3/Engine/UI/UICanvas.h"

#include "gk3/Engine/Math/MathUtil.h"

#include "gk3/Engine/ObjectModel/Actor.h"
#include "gk3/Engine/Rendering/Graphics/GAPI.h"
#include "gk3/GK3/GKPrefs.h"
#include "gk3/Engine/Input/InputManager.h"
#include "gk3/Engine/Primitives/Rect.h"
#include "gk3/Engine/UI/UIUtil.h"
#include "gk3/Engine/UI/UIWidget.h"
#include "gk3/Engine/Rendering/Window.h"

namespace GK3 {

/*static*/ Common::Array<UICanvas *> &UICanvas::Canvases() {
	static Common::Array<UICanvas *> canvases;
	return canvases;
}

UIWidget *UICanvas::sMouseOverWidget = nullptr;

/*static*/ void UICanvas::UpdateMouseInput() {
	// Iterate canvases back-to-front. Since canvases at end of list are rendered last,
	// they should be the first to receive input events.
	for (int i = static_cast<int>(Canvases().size() - 1); i >= 0; --i) {
		// Ignore canvases that aren't active & enabled.
		UICanvas *canvas = Canvases()[i];
		if (!canvas->IsActiveAndEnabled()) {
			continue;
		}

		// If this canvas is masked, the pointer must be within the canvas rect.
		// If the pointer is not within the rect, then anything its over in this canvas isn't visible, so we should ignore it.
		if (canvas->IsMasked() && !canvas->GetRectTransform()->GetWorldRect().Contains(gInputManager->GetMousePosition())) {
			continue;
		}

		// Same thing for widgets on each canvas - iterate back-to-front.
		// Same reason as above: last widgets render on top of everything, so they should receive input events first.
		for (int j = static_cast<int>(canvas->mWidgets.size() - 1); j >= 0; --j) {
			// Ignore widgets that aren't active and enabled.
			UIWidget *widget = canvas->mWidgets[j];
			if (!widget->IsActiveAndEnabled()) {
				continue;
			}

			// Widgets that are not receiving inputs should be ignored.
			if (!widget->ReceivesInput()) {
				continue;
			}

			// See whether the pointer is over this widget.
			bool widgetReceivesInput = false;
			if (widget->GetInputMode() == UIWidgetInputMode::ReceivesAllInput) {
				widgetReceivesInput = true;
			} else if (widget->GetInputMode() == UIWidgetInputMode::ReceivesInputWithinRect) {
				widgetReceivesInput = widget->GetRectTransform()->GetWorldRect().Contains(gInputManager->GetMousePosition());
			}

			// If widget should receive the input, do some processing.
			if (widgetReceivesInput) {
				// Pointer is over this widget, but it is not the "over" widget yet!
				if (sMouseOverWidget != widget) {
					// Any previous "over" widget no longer has the pointer over it.
					if (sMouseOverWidget != nullptr) {
						sMouseOverWidget->OnPointerExit();
					}

					// All hail the new widget with the pointer over it.
					sMouseOverWidget = widget;
					sMouseOverWidget->OnPointerEnter();
				}

				// If pointer goes down or up this frame, notify whatever widget the pointer is currently over.
				if (sMouseOverWidget != nullptr) {
					if (gInputManager->IsMouseButtonLeadingEdge(InputManager::MouseButton::Left)) {
						sMouseOverWidget->OnPointerDown();
					} else if (gInputManager->IsMouseButtonTrailingEdge(InputManager::MouseButton::Left)) {
						sMouseOverWidget->OnPointerUp();
					}
				}

				// Inputs on further widgets or canvases are not possible, since this widget "ate" the input.
				return;
			}
		}
	}

	// If we get here, the pointer is not over ANY widget.
	// So, if we had a saved widget, the pointer is clearly no longer over it either...
	if (sMouseOverWidget != nullptr) {
		sMouseOverWidget->OnPointerExit();
		sMouseOverWidget = nullptr;
	}
}

/*static*/ void UICanvas::RenderCanvases() {
// For debugging purposes, it can be handy to sort the canvases each frame, in case we change the draw order via in-editor tools.
#if defined(DEBUG)
	Common::sort(Canvases().begin(), Canvases().end(), [](UICanvas *a, UICanvas *b) {
		return a->mDrawOrder < b->mDrawOrder;
	});
#endif

	for (UICanvas *canvas : Canvases()) {
		canvas->Render();
	}
}

TYPEINFO_INIT(UICanvas, Component, 14) {
	TYPEINFO_VAR(UICanvas, VariableType::Int, mDrawOrder);
	TYPEINFO_VAR(UICanvas, VariableType::Bool, mAutoScale);
}

UICanvas::UICanvas(Actor *owner) : Component(owner) {
	// Get RectTransform for this canvas.
	mRectTransform = GetOwner()->GetComponent<RectTransform>();
	assert(mRectTransform != nullptr);

	// Set scale correctly on creation.
	RefreshScale();

	// Add to list of canvases.
	Canvases().push_back(this);
}

UICanvas::UICanvas(Actor *owner, int order) : Component(owner),
											  mDrawOrder(order) {
	// Get RectTransform for this canvas.
	mRectTransform = GetOwner()->GetComponent<RectTransform>();
	assert(mRectTransform != nullptr);

	// Set scale correctly on creation.
	// TODO: This assumes that the owner is parented correctly before UICanvas component is added.
	// TODO: We may want to be notified if transform parent changes?
	RefreshScale();

	// Attempt to find an ideal spot to slot in this canvas, based on desired draw order.
	for (int i = 0; i < static_cast<int>(Canvases().size()); ++i) {
		if (mDrawOrder <= Canvases()[i]->mDrawOrder) {
			Canvases().insert(Canvases().begin() + i, this);
			return;
		}
	}

	// If we get here, the draw order is higher than everything in the canvases list.
	// So...just shove it on back!
	Canvases().push_back(this);
}

UICanvas::~UICanvas() {
	// Widgets that outlive their canvas must not try to remove themselves from it.
	for (UIWidget *widget : mWidgets) {
		widget->mCanvas = nullptr;
		if (sMouseOverWidget == widget) {
			sMouseOverWidget = nullptr;
		}
	}

	auto it = Common::find(Canvases().begin(), Canvases().end(), this);
	if (it != Canvases().end()) {
		Canvases().erase(it);
	}
}

void UICanvas::Render() {
	if (IsActiveAndEnabled()) {
		// If masked, set a scissor rect on our world rect.
		// This means that anything outside of our world rect doesn't render.
		if (mMasked) {
			GAPI::Get()->SetScissorRect(true, mRectTransform->GetWorldRect());
		}

		// Render all our widgets.
		for (auto &widget : mWidgets) {
			if (widget->IsActiveAndEnabled()) {
				widget->Render();
			}
		}

		// Unset mask if we are using one.
		if (mMasked) {
			GAPI::Get()->SetScissorRect(false, Rect());
		}
	}
}

void UICanvas::AddWidget(UIWidget *widget) {
	mWidgets.push_back(widget);
}

void UICanvas::RemoveWidget(UIWidget *widget) {
	// Find the widget and erase it from our widget list.
	auto it = Common::find(mWidgets.begin(), mWidgets.end(), widget);
	if (it != mWidgets.end()) {
		mWidgets.erase(it);
	}
	widget->mCanvas = nullptr;

	// A widget that is gone can't have the pointer over it. The next mouse update finds out what is under the pointer now.
	if (sMouseOverWidget == widget) {
		sMouseOverWidget = nullptr;
	}
}

float UICanvas::GetScaleFactor() const {
	// Only autoscale if enabled for this canvas AND enabled globally.
	float scaleFactor = 1.0f;
	if (mAutoScale && Prefs::ScaleUIAtHighResolutions()) {
		scaleFactor = UI::GetScaleFactor(Prefs::GetMinimumScaleUIHeight(), Prefs::UsePixelPerfectUIScaling(), Prefs::GetUIScalingBias());
	}
	return scaleFactor;
}

void UICanvas::OnEnable() {
	RefreshScale();
}

void UICanvas::OnUpdate(float deltaTime) {
	// When active/enabled, refresh scale every frame to ensure it stays at the correct scale even if resolution changes.
	// TODO: Perhaps a more efficient option would be to only do this if the window resolution changes (event-based approach).
	RefreshScale();
}

void UICanvas::RefreshScale() {
	// Scaling behavior only applies for root-level canvases.
	// Canvases that are children of other transforms (usually for masking behavior) are assumed to be manually sized as desired for now.
	if (GetOwner()->GetParent() == nullptr) {
		uint32_t windowWidth = Window::GetWidth();
		uint32_t windowHeight = Window::GetHeight();
		if (mAutoScale) {
			// Anchor must be at bottom left in this mode, for simplicity.
			// This aligns with how the UI world coordinate system has origin in bottom left.
			mRectTransform->SetAnchor(AnchorPreset::BottomLeft);
		}

		// Calculate scale factor.
		float scaleFactor = GetScaleFactor();

		// Only update transform properties of scale factor or window height has changed. This avoids dirtying transforms every frame.
		if (!MathUtil::AreEqual(mLastScaleFactor, scaleFactor) || mLastWindowHeight != windowHeight || mLastWindowWidth != windowWidth) {
			mLastScaleFactor = scaleFactor;
			mLastWindowWidth = windowWidth;
			mLastWindowHeight = windowHeight;

			// Now here's the magic: we scale UP the rect transform by some factor...
			mRectTransform->SetScale(Math::Vector3d(scaleFactor, scaleFactor, 1.0f));

			// ...but at the same time, scale DOWN the width/height of this transform.
			Math::Vector2d sizeDelta = Window::GetSize() / scaleFactor;
			mRectTransform->SetSizeDelta(sizeDelta);
		}
	}
}

} // namespace GK3
