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

#include "gk3/GK3/UI/FinishedScreen.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/GEngine.h"
#include "gk3/GK3/GKPrefs.h"
#include "gk3/Engine/UI/UICanvas.h"
#include "gk3/Engine/UI/UIImage.h"
#include "gk3/Engine/UI/UIUtil.h"
#include "gk3/Engine/Rendering/Window.h"

namespace GK3 {

FinishedScreen::FinishedScreen() : Actor(TransformType::RectTransform)
{
    // Add canvas taking up entire screen with black background.
    mCanvas = UI::AddCanvas(this, 20, Color32::Black);

    // Add finished image.
    mBackgroundImage = UI::CreateWidgetActor<UIImage>("Image", this);
    mBackgroundImage->SetTexture(gAssetManager.LoadAsset<Texture>("FINISHED.BMP"), true);
}

void FinishedScreen::Show()
{
    SetActive(true);
    mWaitForNoInput.Reset();
    RefreshUIScaling();
}

void FinishedScreen::OnUpdate(float deltaTime)
{
    // The finished screen stays up until any input is received while on the finished screen.
    if(mWaitForNoInput.IsAnyKeyLeadingEdge() || mWaitForNoInput.IsAnyMouseButtonLeadingEdge())
    {
        // This one actually is a direct quit call - no quit popup in this instance.
        GEngine::Instance()->Quit();
    }
}

void FinishedScreen::RefreshUIScaling()
{
    // The original game actually does scale this UI up to match the current resolution.
    // The logic is similar to the title screen, though this screen's a lot simpler because it has no buttons to position.
    if(Prefs::UseOriginalUIScalingLogic())
    {
        // Turn off canvas autoscaling. This sets canvas scale to 1, and width/height equal to window width/height.
        mCanvas->SetAutoScale(false);

        // Resize background image to fit within window size, preserving aspect ratio.
        mBackgroundImage->ResizeToFitPreserveAspect(Window::GetSize());
    }
    else // not using original game's logic.
    {
        // In this case, just use 640x480 and have it auto-scale when the resolution gets too big.
        mCanvas->SetAutoScale(true);
        mBackgroundImage->ResizeToTexture();
    }
}

} // namespace GK3
