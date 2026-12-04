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

#include "gk3/GK3/UI/PauseScreen.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Input/InputManager.h"
#include "gk3/Engine/Rendering/Texture.h"
#include "gk3/Engine/UI/UIImage.h"
#include "gk3/Engine/UI/UIUtil.h"

namespace GK3 {

PauseScreen::PauseScreen() : Actor("PauseScreen", TransformType::RectTransform),
    mLayer("PauseLayer")
{
    // When the pause screen shows, all underlying audio stops entirely.
    mLayer.OverrideAudioState(true);

    // Add a fullscreen canvas that tints whatever's under it.
    UI::AddCanvas(this, 39, Color32(0, 0, 0, 128));

    // Create background image.
    UIImage* background = UI::CreateWidgetActor<UIImage>("Paused", this);
    background->SetTexture(gAssetManager.LoadAsset<Texture>("PAUSED.BMP"), true);

    // Hide by default.
    SetActive(false);
}

void PauseScreen::Show()
{
    // Push layer onto stack.
    gLayerManager.PushLayer(&mLayer);
    SetActive(true);

    mInputDelayTimer = 0.1f;
}

void PauseScreen::Hide()
{
    // Pop layer off stack.
    gLayerManager.PopLayer(&mLayer);
    SetActive(false);
}

void PauseScreen::OnUpdate(float deltaTime)
{
    // Don't allow dismissing until a bit of time has passed.
    if(mInputDelayTimer > 0.0f)
    {
        mInputDelayTimer -= deltaTime;
        if(mInputDelayTimer > 0.0f)
        {
            return;
        }
    }

    // As far as I know, the only way to close the pause screen is to hit the "P" key.
    if(gInputManager.IsKeyLeadingEdge(SDL_SCANCODE_P))
    {
        Hide();
    }
}

} // namespace GK3
