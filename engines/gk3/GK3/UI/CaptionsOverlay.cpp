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

#include "gk3/GK3/UI/CaptionsOverlay.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/UI/Font.h"
#include "gk3/Engine/IO/Ini/IniReader.h"
#include "gk3/Engine/Persistence/SaveManager.h"
#include "gk3/GK3/Scene/Scene.h"
#include "gk3/Engine/Assets/TextAsset.h"
#include "gk3/Engine/Rendering/Texture.h"
#include "gk3/Engine/UI/UICanvas.h"
#include "gk3/Engine/UI/UIImage.h"
#include "gk3/Engine/UI/UILabel.h"
#include "gk3/Engine/UI/UIUtil.h"

/*static*/ int CaptionsOverlay::sCaptionsEnabled = -1;

/*static*/ bool CaptionsOverlay::CaptionsEnabled()

namespace GK3 {

{
    if(sCaptionsEnabled == -1)
    {
        bool enableCaptions = gSaveManager.GetPrefs()->GetBool(PREFS_ENGINE, PREF_CAPTIONS, false);
        sCaptionsEnabled = enableCaptions ? 1 : 0;
    }
    return sCaptionsEnabled == 1;
}

/*static*/ void CaptionsOverlay::SetCaptionsEnabled(bool enabled)
{
    sCaptionsEnabled = enabled ? 1 : 0;
    gSaveManager.GetPrefs()->Set(PREFS_ENGINE, PREF_CAPTIONS, enabled);
}

CaptionsOverlay::CaptionsOverlay() : Actor("CaptionsOverlay", TransformType::RectTransform)
{
    // Draw order should be equal to the status overlay.
    UI::AddCanvas(this, 16);

    // Load font data.
    TextAsset* fontColors = gAssetManager.LoadAsset<TextAsset>("FONTCOLOR.TXT", AssetScope::Manual);
    {
        IniReader parser(fontColors->GetText(), fontColors->GetTextLength());
        parser.ReadAll();

        IniSection section = parser.GetSection("FONTCOLORS");
        for(auto& line : section.lines)
        {
            for(auto& entry : line.entries)
            {
                if(StringUtil::EqualsIgnoreCase(entry.key, "NOTLISTED"))
                {
                    mDefaultFont = gAssetManager.LoadAsset<Font>("F_" + entry.value);
                }
                else
                {
                    mSpeakerToFont[entry.key] = gAssetManager.LoadAsset<Font>("F_" + entry.value);
                }
            }
        }
    }
    delete fontColors;
}

void CaptionsOverlay::AddCaption(const std::string& captionText, const std::string& speaker)
{
    // Don't do anything if captions are turned off.
    if(!CaptionsEnabled()) { return; }

    Caption caption;
    if(mFreeCaptions.empty())
    {
        // Make a new one.
        caption.actor = new Actor("Caption", TransformType::RectTransform);
        caption.actor->GetTransform()->SetParent(GetTransform());

        // Add backing image. This is just a fully opaque black background.
        caption.backing = caption.actor->AddComponent<UIImage>();
        caption.backing->SetTexture(&Texture::Black);

        // Add label. This should fill space horizontally, with horizontal centering, top alignment.
        caption.label = caption.actor->AddComponent<UILabel>();
        caption.label->SetHorizonalAlignment(HorizontalAlignment::Center);
        caption.label->SetHorizontalOverflow(HorizontalOverflow::Wrap);
        caption.label->SetVerticalAlignment(VerticalAlignment::Bottom);

        // The caption should stretch to fill horizontal screen space.
        // But vertically, it is anchored to the bottom of the screen.
        RectTransform* rt = caption.backing->GetRectTransform();
        rt->SetAnchorMin(Vector2::Zero);
        rt->SetAnchorMax(Vector2(1.0f, 0.0f));
        rt->SetSizeDelta(0.0f, 0.0f);
        rt->SetPivot(0.5f, 0.0f); // Pivot at bottom-center.
        rt->SetAnchoredPosition(0.0f, 0.0f);
    }
    else
    {
        // Reuse an existing one.
        caption = mFreeCaptions.back();
        mFreeCaptions.pop_back();
    }

    // Make sure the caption object is active, especially when recycling.
    caption.actor->SetActive(true);

    // Determine which font to use.
    // There's an initial default that's used if no other case matches.
    Font* font = mDefaultFont;

    // If "UNKNOWN" is specified, we assume the speaker is whoever is Ego.
    // Otherwise, grab from the font list.
    std::string_map_ci<Font*>::iterator fontIt;
    if(StringUtil::EqualsIgnoreCase(speaker, "UNKNOWN"))
    {
        fontIt = mSpeakerToFont.find(Scene::GetEgoName());
    }
    else
    {
        fontIt = mSpeakerToFont.find(speaker);
    }
    if(fontIt != mSpeakerToFont.end())
    {
        font = fontIt->second;
    }

    // Set font based on speaker.
    caption.label->SetFont(font);

    // GK3 captions use double spaces after sentences, which aren't as common these days.
    // There are even some TRIPLE spaces, which I think must be typos...
    // Anyway, this bit converts them to use single spaces instead.
    std::string modifiedCaptionText = captionText;
    StringUtil::ReplaceAll(modifiedCaptionText, "   ", " ");
    StringUtil::ReplaceAll(modifiedCaptionText, "  ", " ");

    // Set text.
    caption.label->SetText(modifiedCaptionText);

    // Set caption rect height based on font used and amount of text lines needed.
    float height = static_cast<float>(font->GetGlyphHeight() * caption.label->GetLineCount());
    caption.backing->GetRectTransform()->SetSizeDeltaY(height);

    // Add to active captions.
    mActiveCaptions.push_back(caption);

    // New captions are added to the bottom of the UI.
    // So, each time we add a new caption, we must refresh the layout.
    RefreshLayout();
}

void CaptionsOverlay::AdvanceCaption(float delay)
{
    // Don't do anything if captions are turned off.
    if(!CaptionsEnabled()) { return; }

    // If there was a previous advance delay already in progress, go ahead and finish that one.
    if(mAdvanceTimer > 0.0f)
    {
        RemoveOldestCaption();
        mAdvanceTimer = 0.0f;
    }

    // Only bothet if there's actually stuff to remove!
    if(!mActiveCaptions.empty())
    {
        // If there's a delay, just save it.
        // If no delay, remove immediately.
        if(delay > 0.0f)
        {
            mAdvanceTimer = delay;
        }
        else
        {
            RemoveOldestCaption();
        }
    }
}

void CaptionsOverlay::HideAll()
{
    while(!mActiveCaptions.empty())
    {
        // Move all active captions to free.
        mFreeCaptions.push_back(mActiveCaptions.back());
        mActiveCaptions.pop_back();

        // Deactivate the freed caption so it's no longer visible.
        mFreeCaptions.back().actor->SetActive(false);
    }

    // Clear advance timer, since all are hidden.
    mAdvanceTimer = 0.0f;
}

void CaptionsOverlay::OnUpdate(float deltaTime)
{
    if(mAdvanceTimer > 0.0f)
    {
        mAdvanceTimer -= deltaTime;
        if(mAdvanceTimer <= 0.0f)
        {
            RemoveOldestCaption();
        }
    }
}

void CaptionsOverlay::RemoveOldestCaption()
{
    if(!mActiveCaptions.empty())
    {
        // Move caption from active to free list.
        mFreeCaptions.push_back(mActiveCaptions.front());
        mActiveCaptions.erase(mActiveCaptions.begin());

        // Deactivate the freed caption so it's no longer visible.
        mFreeCaptions.back().actor->SetActive(false);

        // Refresh the layout, since it just changed.
        RefreshLayout();
    }
}

void CaptionsOverlay::RefreshLayout()
{
    float yPos = 0.0f;
    for(int i = mActiveCaptions.size() - 1; i >= 0; --i)
    {
        mActiveCaptions[i].backing->GetRectTransform()->SetAnchoredPosition(0.0f, yPos);
        yPos += mActiveCaptions[i].backing->GetRectTransform()->GetRect().GetSize().y;
    }
}

} // namespace GK3
