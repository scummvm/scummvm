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

// Helpers for fading in/out audio.
//
#ifndef GK3_ENGINE_AUDIO_FADER_H
#define GK3_ENGINE_AUDIO_FADER_H

#include <fmod.hpp>

namespace GK3 {

// Handles fading in/out audio volume.
struct Fader
{
    float fadeDuration = 0.0f;
    float fadeTimer = 0.0f;
    float fadeTo = 0.0f;
    float fadeFrom = 0.0f;
    FMOD::ChannelControl* channelControl = nullptr;

    Fader() = default;
    Fader(FMOD::ChannelControl* cc) : channelControl(cc) { }

    bool Update(float deltaTime);
    void SetFade(float fadeTime, float targetVolume, float startVolume = -1.0f);
};

// Handles crossfading two sets of playing audio.
struct Crossfader
{
    // The channel group. The fade groups are inputs to this, and this outputs to master.
    // This allows modifying volume in a consistent way regardless of the fade state of the fade groups.
    FMOD::ChannelGroup* channelGroup = nullptr;

    // Two channel groups that feed into the above channel group.
    // These are swapped between to enable crossfading of audio tracks.
    FMOD::ChannelGroup* faderChannelGroups[2] { nullptr, nullptr };
    Fader faders[2];
    int fadeIndex = 0;

    bool Init(FMOD::System* system, const char* name);
    void Update(float deltaTime);
    void Swap();
    FMOD::ChannelGroup* GetActive() const { return faderChannelGroups[fadeIndex]; }
};

} // namespace GK3

#endif
