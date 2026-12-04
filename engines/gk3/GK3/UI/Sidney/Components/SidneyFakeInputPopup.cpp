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

#include "gk3/GK3/UI/Sidney/Components/SidneyFakeInputPopup.h"

#include "gk3/GK3/Actions/ActionManager.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Audio/AudioManager.h"
#include "gk3/Engine/Audio/Audio.h"
#include "gk3/Engine/UI/Font.h"
#include "gk3/Engine/Math/Random.h"
#include "gk3/GK3/UI/Sidney/Components/SidneyButton.h"
#include "gk3/GK3/UI/Sidney/Components/SidneyUtil.h"
#include "gk3/Engine/Util/TextEncoding/TextEncode.h"
#include "gk3/Engine/UI/UIButton.h"
#include "gk3/Engine/UI/UICanvas.h"
#include "gk3/Engine/UI/UILabel.h"
#include "gk3/Engine/UI/UINineSlice.h"
#include "gk3/Engine/UI/UIUtil.h"

namespace GK3 {

SidneyFakeInputPopup::SidneyFakeInputPopup(Actor* parent, const std::string& name) : Actor(name, TransformType::RectTransform)
{
    // Make a child of the passed in parent.
    GetTransform()->SetParent(parent->GetTransform());

    // Add a canvas.
    AddComponent<UICanvas>(2);

    // The size is consistent in all use-cases in the game.
    // (Added one extra pixel of width so border is pixel-aligned.)
    GetComponent<RectTransform>()->SetSizeDelta(241.0f, 105.0f);

    // Add a box with border around it.
    UINineSlice* boxImage = UI::CreateWidgetActor<UINineSlice>("Box", this, SidneyUtil::GetGrayBoxParams(Color32::Black));
    boxImage->GetRectTransform()->SetAnchor(AnchorPreset::CenterStretch);

    {
        mHeaderLabel = UI::CreateWidgetActor<UILabel>("HeaderLabel", this);
        mHeaderLabel->SetFont(gAssetManager.LoadAsset<Font>("SID_TEXT_14.FON"));
        mHeaderLabel->SetText("");
        mHeaderLabel->SetVerticalAlignment(VerticalAlignment::Top);

        mHeaderLabel->GetRectTransform()->SetAnchor(AnchorPreset::TopLeft);
        mHeaderLabel->GetRectTransform()->SetAnchoredPosition(15.0f, -12.5f); // .5 to keep it pixel-perfect (since height of box is odd)
        mHeaderLabel->GetRectTransform()->SetSizeDelta(226.0f, 42.0f);
    }
    {
        mPromptLabel = UI::CreateWidgetActor<UILabel>("PromptLabel", this);
        mPromptLabel->SetFont(gAssetManager.LoadAsset<Font>("SID_TEXT_14.FON"));
        mPromptLabel->SetText("");
        mPromptLabel->SetVerticalAlignment(VerticalAlignment::Top);

        mPromptLabel->GetRectTransform()->SetAnchor(AnchorPreset::TopLeft);
        mPromptLabel->GetRectTransform()->SetAnchoredPosition(15.0f, -34.5f); // .5 to keep it pixel-perfect (since height of box is odd)
        mPromptLabel->GetRectTransform()->SetSizeDelta(226.0f, 42.0f);
    }
    {
        mInputLabel = UI::CreateWidgetActor<UILabel>("InputLabel", this);
        mInputLabel->SetFont(gAssetManager.LoadAsset<Font>("SID_TEXT_14.FON"));
        mInputLabel->SetText("");
        mInputLabel->SetVerticalAlignment(VerticalAlignment::Top);

        mInputLabel->GetRectTransform()->SetAnchor(AnchorPreset::TopLeft);
        mInputLabel->GetRectTransform()->SetAnchoredPosition(15.0f, -56.5f); // .5 to keep it pixel-perfect (since height of box is odd)
        mInputLabel->GetRectTransform()->SetSizeDelta(226.0f, 16.0f);

        mOKButton = new SidneyButton("OKButton", this);
        mOKButton->SetFont(gAssetManager.LoadAsset<Font>("SID_PDN_10_L.FON"));
        mOKButton->SetText(SidneyUtil::GetAddDataLocalizer().GetText("OKButton"));
        mOKButton->GetButton()->SetCanInteract(false);

        mOKButton->GetRectTransform()->SetAnchor(AnchorPreset::TopLeft);
        mOKButton->GetRectTransform()->SetAnchoredPosition(15.0f, -77.5f);
        mOKButton->SetWidth(40.0f);
        mOKButton->SetHeight(13.0f);
    }

    // Hide by default.
    Hide();
}

void SidneyFakeInputPopup::Show(const std::string& headerText, const std::string& promptText, const std::string& textToType, std::function<void()> doneCallback)
{
    // Set header and prompt label texts.
    mHeaderLabel->SetText(headerText);
    mPromptLabel->SetText(promptText);

    // Save the text that will be typed onto the screen.
    mTextToType = textToType;
    mTextToTypeLength = utf8::distance(mTextToType.begin(), mTextToType.end());

    // Save done callback.
    mDoneCallback = doneCallback;

    // Reset type text.
    mInputLabel->SetText("");

    // Start typing at first letter after some random amount of time has passed.
    mTextToTypeIndex = 0;
    mTextToTypeTimer = Random::Range(kMinMaxTypeInterval.x, kMinMaxTypeInterval.y);

    // Activate this UI.
    SetActive(true);

    // During typing, this popup counts as an action (causes the "wait" cursor to show, game is non-interactive).
    gActionManager.StartManualAction();
}

void SidneyFakeInputPopup::Hide()
{
    SetActive(false);

    // Done typing, finish the manual action we started in Show.
    gActionManager.FinishManualAction();
}

void SidneyFakeInputPopup::OnUpdate(float deltaTime)
{
    // Wait until enough time has passed to type the next letter.
    if(mTextToTypeTimer > 0.0f)
    {
        mTextToTypeTimer -= deltaTime;
        if(mTextToTypeTimer <= 0.0f)
        {
            // We have more text to type?
            if(mTextToTypeIndex < mTextToTypeLength)
            {
                // Add a letter.
                mInputLabel->SetText(Utf8::Substring(mTextToType, 0, mTextToTypeIndex + 1));
                ++mTextToTypeIndex;

                // Reroll timer for next letter.
                if(mTextToTypeIndex < mTextToTypeLength)
                {
                    mTextToTypeTimer = Random::Range(kMinMaxTypeInterval.x, kMinMaxTypeInterval.y);
                }
                else
                {
                    // When all letters are typed, always use a constant one-second delay before closing the box.
                    mTextToTypeTimer = 1.0f;
                }

                // Play random "key press" SFX from set of sounds.
                int index = Random::Range(1, 5);
                Audio* audio = gAssetManager.LoadAsset<Audio>("COMPKEYSIN" + std::to_string(index), AssetScope::Scene);
                gAudioManager.PlaySFX(audio);
            }
            else
            {
                // We typed everything and waited a moment.
                // Programmatically press the OK button and hide the box.
                mOKButton->SetPressCallback([this]() {
                    Hide();
                    mOKButton->GetButton()->SetCanInteract(false);
                    if(mDoneCallback != nullptr)
                    {
                        mDoneCallback();
                    }
                });
                mOKButton->GetButton()->SetCanInteract(true);
                mOKButton->Press();

                // The game also plays like an "enter key press" sound at this point.
                gAudioManager.PlaySFX(gAssetManager.LoadAsset<Audio>("COMPKEYSPACE.WAV", AssetScope::Scene));
            }
        }
    }
}

} // namespace GK3
