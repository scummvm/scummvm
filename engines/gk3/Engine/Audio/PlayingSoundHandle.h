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

// A handle representing a playing sound. Returned by AudioManager.
//
// After sound stops/finishes, the handle is no longer valid. But it can still be passed around, used, and stored just fine.
// Calling functions on an invalid handle will have no effect.
//
#ifndef GK3_ENGINE_AUDIO_PLAYINGSOUNDHANDLE_H
#define GK3_ENGINE_AUDIO_PLAYINGSOUNDHANDLE_H

#include <cstdint>
#include <functional>

#include <fmod.hpp>

#include "Vector3.h"

namespace GK3 {

class PlayingSoundHandle
{
public:
    PlayingSoundHandle() = default;
    PlayingSoundHandle(FMOD::Channel* channel, FMOD::Sound* sound);

    void Stop(float fadeOutTime = 0.0f);
    void Pause();
    void Resume();
    bool IsPlaying() const;

    void SetVolume(float volume);
    void SetPosition(const Vector3& position);

private:
    friend class AudioManager; // Allow audio manager to access internals.

    // An FMOD "channel" represents a single playing sound. Channel* is returned by PlaySound.
    // Once returned, this pointer is always valid, even if the sound stops playing or the channel is reused.
    // In one of those scenarios, calls to channel functions start to return FMOD_ERR_INVALID_HANDLE or similar result codes.
    FMOD::Channel* channel = nullptr;

    // Sound data being played.
    FMOD::Sound* sound = nullptr;

    // Callback to execute when sound finishes playing (either naturally or via stop).
    std::function<void()> mFinishCallback = nullptr;

    // The frame this sound started on.
    uint32_t mStartFrame = 0;
};

} // namespace GK3

#endif
