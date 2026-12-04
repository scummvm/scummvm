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

#include "gk3/Engine/Audio/PlayingSoundHandle.h"

#include <fmod_errors.h>

#include "gk3/Engine/Audio/AudioManager.h"
#include "gk3/Engine/GEngine.h"
#include "gk3/Engine/Reports/ReportManager.h"

namespace GK3 {

PlayingSoundHandle::PlayingSoundHandle(FMOD::Channel* channel, FMOD::Sound* sound) :
    channel(channel),
    sound(sound)
{
    mStartFrame = GEngine::Instance()->GetFrameNumber();
}

void PlayingSoundHandle::Stop(float fadeOutTime)
{
    gAudioManager.Stop(*this, fadeOutTime);
}

void PlayingSoundHandle::Pause()
{
    if(channel != nullptr)
    {
        FMOD_RESULT result = channel->setPaused(true);
        if(result != FMOD_OK)
        {
            LOG_ERROR("FMOD failed to pause channel: %s", FMOD_ErrorString(result));
        }
    }
}

void PlayingSoundHandle::Resume()
{
    if(channel != nullptr)
    {
        FMOD_RESULT result = channel->setPaused(false);
        if(result != FMOD_OK)
        {
            LOG_ERROR("FMOD failed to resume channel: %s", FMOD_ErrorString(result));
        }
    }
}

bool PlayingSoundHandle::IsPlaying() const
{
    // No channel means not playing.
    if(channel == nullptr) { return false; }

    // Query whether channel is playing.
    bool isPlaying = false;
    FMOD_RESULT result = channel->isPlaying(&isPlaying);

    // If result is not OK, assume the sound is not playing.
    // Some reasons it might not be OK:
    //  - sound has stopped playing (FMOD_ERR_INVALID_HANDLE)
    //  - channel stolen b/c trying to play more sounds than there are channels (FMOD_ERR_CHANNEL_STOLEN)
    if(result != FMOD_OK)
    {
        return false;
    }

    // Assuming OK was returned, either the channel is playing or not!
    return isPlaying;
}

void PlayingSoundHandle::SetVolume(float volume)
{
    // This may fail if the channel handle is no longer valid.
    // But that means we're trying to set volume for a sound that's not playing. So...it doesn't matter.
    if(channel != nullptr)
    {
        channel->setVolume(Math::Clamp(volume, 0.0f, 1.0f));
    }
}

void PlayingSoundHandle::SetPosition(const Vector3& position)
{
    if(channel != nullptr)
    {
        channel->set3DAttributes((const FMOD_VECTOR*)&position, nullptr);
    }
}

} // namespace GK3
