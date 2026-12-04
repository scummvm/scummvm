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

// A UI element that can be touched/clicked to execute some action.
//
#ifndef GK3_ENGINE_UI_UIBUTTON_H
#define GK3_ENGINE_UI_UIBUTTON_H

#include "gk3/Engine/UI/UIWidget.h"

#include <functional>

#include "gk3/Engine/Rendering/Color32.h"
#include "gk3/Engine/Rendering/Material.h"

namespace GK3 {

class Audio;
class Texture;

class UIButton : public UIWidget
{
    TYPEINFO_SUB(UIButton, UIWidget);
public:
    UIButton(Actor* actor);

    void Render() override;

    void SetUpTexture(Texture* texture, const Color32& color = Color32::White);
    void SetDownTexture(Texture* texture, const Color32& color = Color32::White);
    void SetHoverTexture(Texture* texture, const Color32& color = Color32::White);
    void SetDisabledTexture(Texture* texture, const Color32& color = Color32::White);

    void SetPressCallback(const std::function<void(UIButton*)>& callback) { mPressCallback = callback; }

    void SetHoverSound(Audio* sound) { mHoverSound = sound; }
    bool IsHovered() const { return mPointerOver; }
    bool IsPressedDown() const { return sDownButton == this; }

    void OnPointerEnter() override;
    void OnPointerExit() override;

    void OnPointerDown() override;
    void OnPointerUp() override;

    void Press();
    void AnimatePress(float duration = 0.25f);

    bool CanInteract() const { return mCanInteract; }
    void SetCanInteract(bool canInteract) { mCanInteract = canInteract; }

    void SetResizeBasedOnTexture(bool resize) { mResizeBasedOnTexture = resize; }
    void SetHighlightCursorOnHover(bool highlight) { mForceCursorHighlightOnHover = highlight; }

    void SetTooltipText(const std::string& tooltipText) { mTooltipText = tooltipText; }

protected:
    void OnUpdate(float deltaTime) override;

private:
    // When a button is down, it gets some special treatment/logic. So, we need to keep track of it!
    static UIButton* sDownButton;

    // Defines what the button looks like in each state.
    struct State
    {
        Texture* texture = nullptr;
        Color32 color = Color32::Clear;
        bool IsSet() const { return texture != nullptr || color != Color32::Clear; }
    };
    State mUpState;
    State mDownState;
    State mHoverState;
    State mDisabledState;

    // Is the button interactive?
    // If not, it appears as a "disabled" button (e.g. grayed out) if a disabled texture is provided.
    bool mCanInteract = true;

    // If true, button is resized based on texture used for the current state.
    // If false, we assume the button size is manually set, or driven by anchors and parenting.
    bool mResizeBasedOnTexture = true;

    // Material used for rendering.
    Material mMaterial;

    // Callback to execute when the button is pressed.
    std::function<void(UIButton*)> mPressCallback;

    // Tracks pointer enter/exit and up/down for visual state and press checks.
    bool mPointerOver = false;
    bool mPointerDown = false;

    // Optional hover audio.
    Audio* mHoverSound = nullptr;

    // If set, this button will ALWAYS show highlighted cursor when hovered, even if not image-based.
    bool mForceCursorHighlightOnHover = false;

    // An optional tooltip that is shown when this button is hovered.
    std::string mTooltipText;

    // If non-zero, the button should appear to be pressed to graphically show a programmatic press occurred.
    float mProgrammaticPressTimer = 0.0f;

    Texture* GetDefaultTexture();
    void UpdateMaterial();

    void ShowTooltip();
    void HideTooltip();
};

} // namespace GK3

#endif
