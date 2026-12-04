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

#include "gk3/GK3/UI/StatusOverlay.h"

#include "gk3/GK3/Actions/ActionManager.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/UI/Font.h"
#include "gk3/GK3/GameProgress.h"
#include "gk3/Engine/Input/InputManager.h"
#include "gk3/Engine/Localizer.h"
#include "gk3/GK3/LocationManager.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "gk3/Engine/UI/UILabel.h"
#include "gk3/Engine/UI/UIUtil.h"

namespace GK3 {

StatusOverlay::StatusOverlay() : Actor("StatusOverlay", TransformType::RectTransform)
{
    // Needs to be a canvas so it can render stuff.
    UI::AddCanvas(this, 10);

    // Create status text actor at top of screen.
    mStatusLabel = UI::CreateWidgetActor<UILabel>("Label", this);
    mStatusLabel->SetFont(gAssetManager.LoadAsset<Font>("F_STATUS_FADE"));
    mStatusLabel->SetVerticalAlignment(VerticalAlignment::Top);

    // Status text is anchored to top of screen with pivot at top-center.
    // The size of this RT is the "hover area" for showing the status text.
    mStatusLabel->GetRectTransform()->SetAnchor(AnchorPreset::TopStretch);

    // Make tall enough to fit the text.
    // Reduce horizontal space a bit to give some padding on left/right edges of screen.
    mStatusLabel->GetRectTransform()->SetSizeDelta(-8.0f, 20.0f);

    // Move down a little bit to give padding on top.
    mStatusLabel->GetRectTransform()->SetAnchoredPosition(0.0f, -6.0f);

    // Refresh text with latest location, timeblock, score, etc.
    Refresh();
}

void StatusOverlay::Refresh()
{
    std::string locationName = gLocationManager.GetLocationDisplayName();
    std::string timeblockName = gGameProgress.GetTimeblockDisplayName();

    std::string scoreLoc = gLocalizer.GetText("ScoreText");
    std::string scoreText = StringUtil::Format(scoreLoc.c_str(),
                                               gGameProgress.GetScore(),
                                               gGameProgress.GetMaxScore());

    // Set status label using retrieved location, timeblock, and score data.
    // In one case (map), there is no location name, so exclude the location name if it's invalid!
    std::string statusText;
    if(StringUtil::StartsWithIgnoreCase(locationName, "loc_"))
    {
        statusText = StringUtil::Format("%s, %s", timeblockName.c_str(), scoreText.c_str());
    }
    else
    {
        statusText = StringUtil::Format("%s, %s, %s", locationName.c_str(), timeblockName.c_str(), scoreText.c_str());
    }
    mStatusLabel->SetText(statusText);

    // Refreshing the text should force the overlay to show.
    mShowTimer = kShowTime;
}

void StatusOverlay::OnUpdate(float deltaTime)
{
    // Force show the status label if mouse is over it.
    if(mStatusLabel->GetRectTransform()->GetWorldRect().Contains(gInputManager.GetMousePosition()))
    {
        mShowTimer = kShowTime;
    }

    // Decrement timer for showing status overlay.
    // BUT don't decrement during action skip, so you can see the point change if you skipped an action.
    if(mShowTimer > 0.0f && !gActionManager.IsSkippingCurrentAction())
    {
        mShowTimer -= deltaTime;
    }

    // Update status color based on time remaining.
    Color32 color = mStatusLabel->GetColor();
    float t = Math::Clamp(mShowTimer / kStartFadeTime, 0.0f, 1.0f);
    color.a = Math::Lerp<uint8_t>(0, 255, t);
    mStatusLabel->SetColor(color);
}

} // namespace GK3
