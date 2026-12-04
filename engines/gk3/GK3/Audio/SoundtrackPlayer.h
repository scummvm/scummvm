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

// A component that can play a Soundtrack asset.
//
// A Soundtrack asset is a fairly complicated node-based list structure
// that is used to create a complicated musical composition from smaller
// chunks of audio.
//
// The logic for playing a soundtrack asset is fairly specialized,
// so a custom component for the purpose seems reasonable.
//
#ifndef GK3_GK3_AUDIO_SOUNDTRACKPLAYER_H
#define GK3_GK3_AUDIO_SOUNDTRACKPLAYER_H

#include "gk3/Engine/ObjectModel/Component.h"

#include <vector>

#include "gk3/GK3/Audio/Soundtrack.h"

namespace GK3 {

class PersistState;

struct PlayingSoundtrack
{
public:
    // The soundtrack currently being played.
    Soundtrack* mSoundtrack = nullptr;

    PlayingSoundtrack(Soundtrack* soundtrack, bool nonLooping);

    void Play();
    void Stop(bool force = false);

    void Update(float deltaTime);

    bool AllNodesHitRepeatLimit() const;
    bool IsLooping() const { return !mNonLooping; }

private:
    void ProcessNextNode();

    // If true, this soundtrack doesn't loop.
    bool mNonLooping = false;

    // The results from executing the most recent soundtrack node.
    SoundtrackNodeResults mSoundtrackNodeResults;

    // Some nodes have repeat limits, so we need to know how many times we've executed each node.
    std::vector<int> mExecutionCounts;

    // Current index within soundtrack nodes that we are processing.
    int mCurrentNodeIndex = -1;

    // A timer we'll use to determine when we should move on from current node.
    float mTimer = 0.0f;
};

class SoundtrackPlayer : public Component
{
    TYPEINFO_SUB(SoundtrackPlayer, Component);
public:
    SoundtrackPlayer(Actor* owner);
    ~SoundtrackPlayer();

    void Play(Soundtrack* soundtrack, bool nonLooping = false);
    void Stop(Soundtrack* soundtrack, bool force = false);
    void Stop(const std::string& soundtrackName, bool force = false);
    void StopAll(bool force = false);

    void OnPersist(PersistState& ps);

protected:
    void OnUpdate(float deltaTime) override;

private:
    std::vector<PlayingSoundtrack> mPlaying;
};

} // namespace GK3

#endif
