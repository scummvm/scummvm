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

#include "gk3/GK3/UI/Sidney/Components/SidneyButton.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Audio/AudioManager.h"
#include "gk3/Engine/Audio/Audio.h"
#include "gk3/Engine/UI/Font.h"
#include "gk3/GK3/UI/Sidney/Components/SidneyUtil.h"
#include "gk3/Engine/UI/UIButton.h"
#include "gk3/Engine/UI/UICanvas.h"
#include "gk3/Engine/UI/UIImage.h"
#include "gk3/Engine/UI/UINineSlice.h"
#include "gk3/Engine/UI/UIUtil.h"

namespace GK3 {

SidneyButton::SidneyButton(const std::string& name, Actor* parent) : Actor(name, TransformType::RectTransform)
{
    // Set as a child of the passed in parent right away (so UI components get added to canvas).
    GetTransform()->SetParent(parent->GetTransform());

    // All of these buttons have a solid black background.
    UIImage* backgroundImage = AddComponent<UIImage>();
    backgroundImage->SetColor(Color32::Black);

    // Add label.
    mLabel = UI::CreateWidgetActor<UILabel>("Label", this);
    mLabel->SetHorizonalAlignment(HorizontalAlignment::Center);
    mLabel->SetVerticalAlignment(VerticalAlignment::Center);
    mLabel->GetRectTransform()->SetAnchor(AnchorPreset::CenterStretch);
    mLabel->GetRectTransform()->SetSizeDelta(-12.0f, 0.0f);

    // Add outer border box in gray.
    mBorder = UI::CreateWidgetActor<UINineSlice>("Box", this, SidneyUtil::GetGrayBoxParams(Color32::Clear));
    mBorder->GetRectTransform()->SetAnchor(AnchorPreset::CenterStretch);
    mBorder->GetRectTransform()->SetSizeDelta(0.0f, 0.0f);

    // Add button over the entire thing.
    mButton = mBorder->GetOwner()->AddComponent<UIButton>();
    mButton->SetPressCallback([this](UIButton* button){
        Press();
    });

    // Use a default button press sound.
    mPressAudio = gAssetManager.LoadAsset<Audio>("SIDBUTTON5.WAV");

    // Set default fonts.
    SetFont(gAssetManager.LoadAsset<Font>("SID_PDN_10_L.FON"), gAssetManager.LoadAsset<Font>("SID_PDN_10_UL.FON"));
}

SidneyButton::SidneyButton(Actor* parent) : SidneyButton("SidneyButton", parent)
{

}

void SidneyButton::PrepareToDestroy()
{
    // This WHOLE function is basically a HACK because widgets do not properly remove themselves from canvases when they are destroyed.
    // Can remove this function when that's fixed.
    //HACK: we need to manually remove buttons from their widgets, for now.
    UICanvas* canvas = GetComponentInParents<UICanvas>();
    if(canvas != nullptr)
    {
        std::vector<UIWidget*> widgets;
        GetComponents<UIWidget>(widgets, true);
        for(UIWidget* widget : widgets)
        {
            canvas->RemoveWidget(widget);
        }
    }
}

void SidneyButton::OnUpdate(float deltaTime)
{
    // If no press anim is occurring, just change the border color when hovering.
    mLabel->SetFont(mButton->CanInteract() ? mFont : mDisabledFont);
    if(!mButton->CanInteract())
    {
        mBorder->SetTexturesAndColors(SidneyUtil::GetGrayBoxParams(Color32::Clear), true);
    }
    else if(mPressAnimTimer <= 0.0f)
    {
        if(mButton->IsHovered() || mSelected)
        {
            mBorder->SetTexturesAndColors(SidneyUtil::GetGoldBoxParams(Color32::Clear), true);
        }
        else
        {
            mBorder->SetTexturesAndColors(SidneyUtil::GetGrayBoxParams(Color32::Clear), true);
        }
    }
    else
    {
        // During a press animation, decrement the timer.
        mPressAnimTimer -= deltaTime;

        // Calculate whether the button border should be gold or gray. During this anim, it flashes back and forth quickly.
        // Since the timer is short (~0.3f), multiplying by 10.0f causes a blink about every 0.1 seconds.
        // Using values greater than 10.0f will make it blink faster and more often.
        int blinkDiv = static_cast<int>(mPressAnimTimer * 20.0f);
        if(blinkDiv % 2 == 0)
        {
            mBorder->SetTexturesAndColors(SidneyUtil::GetGoldBoxParams(Color32::Clear), true);
        }
        else
        {
            mBorder->SetTexturesAndColors(SidneyUtil::GetGrayBoxParams(Color32::Clear), true);
        }

        // If the anim is over, execute the actual callback.
        if(mPressAnimTimer <= 0.0f)
        {
            if(mPressCallback != nullptr)
            {
                mPressCallback();
            }
        }
    }
}

void SidneyButton::SetFont(Font* font, Font* disabledFont)
{
    mFont = font;
    mDisabledFont = disabledFont;
    if(mDisabledFont == nullptr)
    {
        mDisabledFont = font;
    }

    // Note: assuming that a valid size is used.
    mLabel->SetFont(font);

    // Use the font's glyph height by default.
    GetRectTransform()->SetSizeDeltaY(font->GetGlyphHeight());
}

void SidneyButton::SetText(const std::string& text)
{
    mLabel->SetText(text);
}

void SidneyButton::SetTextAlignment(HorizontalAlignment alignment)
{
    mLabel->SetHorizonalAlignment(alignment);
}

void SidneyButton::Press()
{
    if(mPressAnimTimer <= 0.0f)
    {
        if(mButton->CanInteract())
        {
            gAudioManager.PlaySFX(mPressAudio);
            mPressAnimTimer = 0.3f;
        }
    }
}

} // namespace GK3
