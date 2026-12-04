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

// UI that shows "closed-captioning", or subtitles, on-screen to match narration or voiceover.
//
#ifndef GK3_GK3_UI_CAPTIONSOVERLAY_H
#define GK3_GK3_UI_CAPTIONSOVERLAY_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include <vector>

#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

class Font;
class UIImage;
class UILabel;

class CaptionsOverlay : public Actor
{
public:
    static bool CaptionsEnabled();
    static void SetCaptionsEnabled(bool enabled);

    CaptionsOverlay();

    void AddCaption(const std::string& caption, const std::string& speaker);
    void AdvanceCaption(float delay);

    void HideAll();

protected:
    void OnUpdate(float deltaTime);

private:
    // Are captions enabled? This is an int b/c we need to represent more than 2 values (not loaded, disabled, enabled).
    static int sCaptionsEnabled;

    // Mapping from speaker NOUN to font.
    // Used to decide which font to use depending on who is speaking.
    std::string_map_ci<Font*> mSpeakerToFont;

    // A default font to use as a fallback.
    Font* mDefaultFont = nullptr;

    // A caption instance.
    // These are created and reused when a new caption is shown.
    struct Caption
    {
        Actor* actor = nullptr;
        UIImage* backing = nullptr;
        UILabel* label = nullptr;
    };

    // Captions that were created, but are now available for reuse.
    std::vector<Caption> mFreeCaptions;

    // Captions that are actively showing.
    std::vector<Caption> mActiveCaptions;

    // When the game tells us that the oldest caption should be hidden, it can also specify a short delay.
    float mAdvanceTimer = 0.0f;

    void RemoveOldestCaption();
    void RefreshLayout();
};

} // namespace GK3

#endif
