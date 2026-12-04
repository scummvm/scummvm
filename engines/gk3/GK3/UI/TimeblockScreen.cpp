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

#include "gk3/GK3/UI/TimeblockScreen.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Audio/Audio.h"
#include "gk3/GK3/UI/GK3UI.h"
#include "gk3/Engine/Input/InputManager.h"
#include "gk3/GK3/LocationManager.h"
#include "gk3/GK3/Scene/SceneManager.h"
#include "gk3/GK3/Animation/Sequence.h"
#include "gk3/GK3/Audio/SoundtrackPlayer.h"
#include "gk3/GK3/Timeblock.h"
#include "gk3/Engine/Rendering/Texture.h"
#include "gk3/Engine/UI/UIButton.h"
#include "gk3/Engine/UI/UIImage.h"
#include "gk3/Engine/UI/UIUtil.h"

namespace GK3 {

namespace
{
    // Each timeblock screen has an image-based animation that shows the name of the current timeblock (e.g. Day 1, 10AM).
    // Unfortunately, the positioning of that text is NOT consistent for each timeblock. Feels sloppy, but what can you do.
    // So, I'm going to hardcode the offsets for each timeblock for now.
    std::pair<Timeblock, Vector2> timeblockTextPositions[] = {
        { Timeblock(1, 10), Vector2(14.0f, 64.0f) },
        { Timeblock(1, 12), Vector2(14.0f, 63.0f) },
        { Timeblock(1, 14), Vector2(8.0f,  63.0f) },
        { Timeblock(1, 16), Vector2(14.0f, 63.0f) },
        { Timeblock(1, 18), Vector2(14.0f, 64.0f) },
        { Timeblock(2, 2),  Vector2(14.0f, 64.0f) },
        { Timeblock(2, 7),  Vector2(14.0f, 64.0f) },
        { Timeblock(2, 10), Vector2(14.0f, 65.0f) },
        { Timeblock(2, 12), Vector2(14.0f, 64.0f) },
        { Timeblock(2, 14), Vector2(14.0f, 63.0f) },
        { Timeblock(2, 17), Vector2(14.0f, 64.0f) },
        { Timeblock(3, 7),  Vector2(14.0f, 64.0f) },
        { Timeblock(3, 10), Vector2(14.0f, 63.0f) },
        { Timeblock(3, 12), Vector2(13.0f, 64.0f) },
        { Timeblock(3, 15), Vector2(14.0f, 64.0f) },
        { Timeblock(3, 18), Vector2(14.0f, 64.0f) },
        { Timeblock(3, 21), Vector2(14.0f, 64.0f) }
    };

    UIButton* CreateButton(Actor* parent, const std::string& buttonId)
    {
        UIButton* button = UI::CreateWidgetActor<UIButton>(buttonId, parent);
        button->SetUpTexture(gAssetManager.LoadAsset<Texture>(buttonId + "_U.BMP"));
        button->SetDownTexture(gAssetManager.LoadAsset<Texture>(buttonId + "_D.BMP"));
        button->SetHoverTexture(gAssetManager.LoadAsset<Texture>(buttonId + "_H.BMP"));
        button->SetDisabledTexture(gAssetManager.LoadAsset<Texture>(buttonId + "_X.BMP"));
        return button;
    }
}

TimeblockScreen::TimeblockScreen() : Actor("TimeblockScreen", TransformType::RectTransform),
    mLayer("TimeblockLayer")
{
    UI::AddCanvas(this, 20, Color32::Black);

    // Add background image.
    mBackgroundImage = UI::CreateWidgetActor<UIImage>("Background", this);

    // Add timeblock text image.
    mTextImage = UI::CreateWidgetActor<UIImage>("Text", mBackgroundImage);
    mTextImage->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
    mTextImage->GetRectTransform()->SetAnchoredPosition(14.0f, 64.0f);

    // Add "continue" button.
    mContinueButton = CreateButton(mBackgroundImage->GetOwner(), "TB_CONT");
    mContinueButton->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
    mContinueButton->GetRectTransform()->SetAnchoredPosition(90.0f, 16.0f);
    mContinueButton->SetPressCallback([this](UIButton* button){
        Hide();
        if(mCallback) { mCallback(); }
    });

    // Add "save" button.
    mSaveButton = CreateButton(mBackgroundImage->GetOwner(), "TB_SAVE");
    mSaveButton->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
    mSaveButton->GetRectTransform()->SetAnchoredPosition(180.0f, 16.0f);
    mSaveButton->SetPressCallback([](UIButton* button){
        gGK3UI.ShowSaveScreen();
    });
}

void TimeblockScreen::Show(const Timeblock& timeblock, float timer, bool loadingSave, const std::function<void()>& callback)
{
    mScreenTimer = timer;
    mCallback = callback;

    // Show the screen.
    gLayerManager.PushLayer(&mLayer);
    SetActive(true);

    // Load background image for this timeblock.
    std::string timeblockString = timeblock.ToString();
    mBackgroundImage->SetTexture(gAssetManager.LoadAsset<Texture>("TBT" + timeblockString + ".BMP"), true);

    // Position the text image. This is unfortunately not consistent for every timeblock!
    mTextImage->GetRectTransform()->SetAnchoredPosition(0.0f, 0.0f);
    for(auto& pair : timeblockTextPositions)
    {
        if(pair.first == timeblock)
        {
            mTextImage->GetRectTransform()->SetAnchoredPosition(pair.second);
        }
    }

    // Load sequence containing animation.
    mAnimSequence = gAssetManager.LoadAsset<Sequence>("D" + timeblockString, AssetScope::Scene);
    mTextImage->SetEnabled(mAnimSequence != nullptr);
    mAnimTimer = 0.0f;

    // Populate first image in text animation sequence.
    if(mAnimSequence != nullptr)
    {
        // If loading a save, the animation doesn't play - just force to show the final text image.
        // Otherwise, start at first one.
        if(loadingSave)
        {
            mAnimTimer = mAnimSequence->GetTextureCount() - 1;
            mTextImage->SetTexture(mAnimSequence->GetTexture(static_cast<int>(mAnimTimer)), true);
        }
        else
        {
            mTextImage->SetTexture(mAnimSequence->GetTexture(0), true);
        }
    }

    // Play "tick tock" sound effect (when not loading a save).
    if(!loadingSave)
    {
        gAudioManager.PlaySFX(gAssetManager.LoadAsset<Audio>("CLOCKTIMEBLOCK.WAV"));
    }

    // Hide buttons if this screen is on a timer.
    mContinueButton->SetEnabled(mScreenTimer <= 0.0f);
    mSaveButton->SetEnabled(mScreenTimer <= 0.0f);

    // Fade out any soundtrack from the previous scene as well.
    Scene* scene = gSceneManager.GetScene();
    if(scene != nullptr)
    {
        SoundtrackPlayer* stp = scene->GetSoundtrackPlayer();
        if(stp != nullptr)
        {
            stp->StopAll();
        }
    }

    // Don't allow shortcut keys until no input is detected.
    mWaitForNoInput.Reset();
}

void TimeblockScreen::Hide()
{
    if(!IsActive()) { return; }
    gLayerManager.PopLayer(&mLayer);
    SetActive(false);

    // If leaving this screen to the MAP location, make sure the driving screen is showing!
    // Important when timeblock change occurs when entering map.
    if(StringUtil::EqualsIgnoreCase(gLocationManager.GetLocation(), "MAP"))
    {
        gGK3UI.ShowDrivingScreen();
    }
}

void TimeblockScreen::OnUpdate(float deltaTime)
{
    // Other screens (like save/load screen) can appear above this one.
    // Don't update this screen unless there's no screen above us.
    if(!gLayerManager.IsTopLayer(&mLayer)) { return; }

    // Shortcut key for pressing continue button.
    if(mContinueButton->IsEnabled() && (mWaitForNoInput.IsKeyLeadingEdge(SDL_SCANCODE_C) || mWaitForNoInput.IsKeyLeadingEdge(SDL_SCANCODE_ESCAPE)))
    {
        mContinueButton->AnimatePress();
    }

    // Pressing "s" is a shortcut for the save button.
    if(mSaveButton->IsEnabled() && mWaitForNoInput.IsKeyLeadingEdge(SDL_SCANCODE_S))
    {
        mSaveButton->AnimatePress();
    }

    // Animate the timeblock text sequence.
    if(mAnimSequence != nullptr)
    {
        mAnimTimer += mAnimSequence->GetFramesPerSecond() * deltaTime;

        int frameIndex = Math::Clamp(static_cast<int>(mAnimTimer), 0, mAnimSequence->GetTextureCount() - 1);
        mTextImage->SetTexture(mAnimSequence->GetTexture(frameIndex), true);
    }

    // If a timer was specified, count down until we automatically exit.
    if(mScreenTimer > 0.0f)
    {
        mScreenTimer -= deltaTime;
        if(mScreenTimer <= 0.0f)
        {
            Hide();
            if(mCallback) { mCallback(); }
        }
    }
}

} // namespace GK3
