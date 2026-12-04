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

#include "gk3/Engine/UI/UIButton.h"

#include "gk3/Engine/ObjectModel/Actor.h"
#include "gk3/Engine/Audio/AudioManager.h"
#include "gk3/Engine/UI/CursorManager.h"
#include "gk3/Engine/Debug.h"
#include "gk3/Engine/Input/InputManager.h"
#include "gk3/Engine/Rendering/Mesh.h"
#include "gk3/Engine/ObjectModel/RectTransform.h"
#include "gk3/Engine/Rendering/Texture.h"
#include "gk3/Engine/UI/Tooltip.h"

namespace GK3 {

extern Mesh* uiQuad;

UIButton* UIButton::sDownButton = nullptr;

TYPEINFO_INIT(UIButton, UIWidget, 16)
{

}

UIButton::UIButton(Actor* owner) : UIWidget(owner)
{
    // By default, a button ought to receive input.
    SetReceivesInput(true);

    // Tell material to use white texture by default.
    // As a result, if a texture is never set (color-only button), it'll still work.
    mMaterial.SetDiffuseTexture(&Texture::White);
}

void UIButton::Render()
{
    // Update the texture to use.
    UpdateMaterial();

    // Render the button quad.
    mMaterial.Activate(GetWorldTransformWithSizeForRendering());
    uiQuad->Render();
}

void UIButton::SetUpTexture(Texture* texture, const Color32& color)
{
    mUpState.texture = texture;
    mUpState.color = color;

    // Set texture and update.
    // It's important to update material here b/c it updates the dimensions of the widget.
    // If not called here, dimensions aren't updated until next render, which can cause layout issues for one frame.
    UpdateMaterial();
}

void UIButton::SetDownTexture(Texture* texture, const Color32& color)
{
    mDownState.texture = texture;
    mDownState.color = color;
    UpdateMaterial();
}

void UIButton::SetHoverTexture(Texture* texture, const Color32& color)
{
    mHoverState.texture = texture;
    mHoverState.color = color;
    UpdateMaterial();
}

void UIButton::SetDisabledTexture(Texture* texture, const Color32& color)
{
    mDisabledState.texture = texture;
    mDisabledState.color = color;
    UpdateMaterial();
}

void UIButton::OnPointerEnter()
{
    // If pointer was pressed down on a button, and it wasn't this button, ignore any pointer enters.
    // The pressed down button becomes "focused"/exclusive (so to speak) until the pointer is released, allowing selecting any button again.
    if(sDownButton != nullptr && sDownButton != this && sDownButton->IsActiveAndEnabled()) { return; }

    // Record pointer over.
    mPointerOver = true;

    // Only show interaction prompts (visual cursor change, audio) if we can actually interact with it.
    if(mCanInteract)
    {
        // If button has a texture, use cursor highlight.
        // If button has no texture (so, perhaps an input blocker or invisible click detector), no highlight.
        const Color32* color = mMaterial.GetColor("uColor");
        if(mForceCursorHighlightOnHover ||
           (mMaterial.GetDiffuseTexture() != nullptr && color != nullptr && color->a > 0))
        {
            gCursorManager.UseHighlightCursor();
        }
        else
        {
            gCursorManager.UseDefaultCursor();
        }

        // Play hover sound, if set.
        if(mHoverSound != nullptr)
        {
            gAudioManager.PlaySFX(mHoverSound);
        }

        // Show tooltip, if any.
        ShowTooltip();
    }
}

void UIButton::OnPointerExit()
{
    gCursorManager.UseDefaultCursor();
    mPointerOver = false;

    // Hide tooltip.
    Tooltip::Get()->Hide();
}

void UIButton::OnPointerDown()
{
    mPointerDown = true;

    // Got the pointer down event, so we must be the down button now.
    sDownButton = this;

    // Hide tooltip on pointer down.
    Tooltip::Get()->Hide();
}

void UIButton::OnPointerUp()
{
    // Pointer up after also receiving the pointer down event means...you pressed it!
    if(mPointerDown)
    {
        Press();
    }
    mPointerDown = false;

    // Pointer is up, so we are no longer down.
    sDownButton = nullptr;

    // If the pointer is no longer down, and we're still hovered, the tooltip may reappear.
    if(IsHovered())
    {
        ShowTooltip();
    }
}

void UIButton::Press()
{
    if(mPressCallback && IsEnabled() && CanInteract())
    {
        mPressCallback(this);
    }
}

void UIButton::AnimatePress(float duration)
{
    mProgrammaticPressTimer = duration;
}

void UIButton::OnUpdate(float deltaTime)
{
    UIWidget::OnUpdate(deltaTime);

    if(mProgrammaticPressTimer > 0.0f)
    {
        mProgrammaticPressTimer -= deltaTime;
        if(mProgrammaticPressTimer <= 0.0f)
        {
            Press();
        }
    }
}

Texture* UIButton::GetDefaultTexture()
{
    if(mUpState.texture != nullptr) { return mUpState.texture; }
    if(mHoverState.texture != nullptr) { return mHoverState.texture; }
    if(mDownState.texture != nullptr) { return mDownState.texture; }
    return mDisabledState.texture;
}

void UIButton::UpdateMaterial()
{
    // If marked as pointer down, but pointer was released, clear that flag.
    // This can happen if mouse is pressed down on this widget, but released outside of the widget.
    if(mPointerDown && !gInputManager.IsMouseButtonPressed(InputManager::MouseButton::Left))
    {
        mPointerDown = false;

        // Since pointer is up, there's no way there can be any down button right now.
        sDownButton = nullptr;
    }

    // Figure out which state to use.
    State* state = &mDisabledState;
    if(mCanInteract)
    {
        // The button shows as down when pressed down, but only if pointer is also over the button.
        // You can press down on a button and then move the pointer all over before releasing it!
        if((mPointerDown && mPointerOver) || mProgrammaticPressTimer > 0.1f)
        {
            state = &mDownState;
        }
        // When in pointer down state, but moving pointer all over, the button should still show as hovered.
        else if(mPointerOver || mPointerDown)
        {
            state = &mHoverState;
        }
        else
        {
            state = &mUpState;
        }
    }

    // Try to find fallback state if this state is not set.
    if(!state->IsSet())
    {
        if(mUpState.IsSet())
        {
            state = &mUpState;
        }
        else if(mHoverState.IsSet())
        {
            state = &mHoverState;
        }
        else if(mDownState.IsSet())
        {
            state = &mDownState;
        }
        else
        {
            state = &mDisabledState;
        }
    }

    // Set color - easy enough.
    mMaterial.SetColor(state->color);

    // If we have a texture, use it!
    if(state != nullptr && state->texture != nullptr)
    {
        // If our rect transform's anchors are equal, we'll assume we want the size of the rect to equal the texture size.
        // However, if NOT equal, then size is dictated by parent and anchors, so don't mess with it. (On the Map screen, for example).
        if(mResizeBasedOnTexture && GetRectTransform()->GetAnchorMin() == GetRectTransform()->GetAnchorMax())
        {
            GetRectTransform()->SetSizeDelta(state->texture->GetWidth(), state->texture->GetHeight());
        }

        // Set texture.
        mMaterial.SetDiffuseTexture(state->texture);
    }
}

void UIButton::ShowTooltip()
{
    if(!mTooltipText.empty())
    {
        Tooltip::Get()->Show(mTooltipText, this);
    }
}

void UIButton::HideTooltip()
{
    if(!mTooltipText.empty())
    {
        Tooltip::Get()->Hide();
    }
}

} // namespace GK3
