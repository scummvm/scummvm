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

#include "gk3/GK3/Audio/SoundtrackPlayer.h"

#include "gk3/GK3/Actions/ActionManager.h"
#include "gk3/Engine/ObjectModel/Actor.h"
#include "gk3/GK3/GKObject.h"
#include "gk3/Engine/Persistence/PersistState.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

PlayingSoundtrack::PlayingSoundtrack(Soundtrack* soundtrack, bool nonLooping) :
    mSoundtrack(soundtrack),
    mNonLooping(nonLooping)
{

}

void PlayingSoundtrack::Play()
{
    // Make sure all nodes are reset.
    mExecutionCounts.clear();
    mExecutionCounts.resize(mSoundtrack->GetNodes().size());

    // Get things rolling.
    ProcessNextNode();
}

void PlayingSoundtrack::Stop(bool force)
{
    // If a sound is currently playing as part of this soundtrack, we need to stop it in the desired fashion.
    if(mSoundtrackNodeResults.stopMethod == StopMethod::Immediate)
    {
        mSoundtrackNodeResults.soundHandle.Stop();
    }
    else if(mSoundtrackNodeResults.stopMethod == StopMethod::FadeOut)
    {
        mSoundtrackNodeResults.soundHandle.Stop(static_cast<float>(mSoundtrackNodeResults.fadeOutTimeMs) * 0.001f);
    }
    else if(mSoundtrackNodeResults.stopMethod == StopMethod::PlayToEnd && force)
    {
        // In some cases, a soundtrack is forced to stop, such as when moving to a new scene.
        // In these cases, even "play to end" sounds will stop.
        mSoundtrackNodeResults.soundHandle.Stop();
    }
}

void PlayingSoundtrack::Update(float deltaTime)
{
    // If the previous node designated a follow object, keep the playing sound's 3D position updated to "follow" that object.
    if(mSoundtrackNodeResults.followObj != nullptr)
    {
        mSoundtrackNodeResults.soundHandle.SetPosition(mSoundtrackNodeResults.followObj->GetAudioPosition());
    }

    // If the current node is looping, we can early out - there is NO way to advance past a looping node.
    // The actual looping behavior is controlled by the audio system.
    if(mCurrentNodeIndex >= 0 && mSoundtrack->GetNodes()[mCurrentNodeIndex]->IsLooping())
    {
        return;
    }

    // Decrement timer. When it gets to zero, we move onto the next node.
    if(mTimer >= 0.0f)
    {
        mTimer -= deltaTime;
        if(mTimer <= 0.0f)
        {
            ProcessNextNode();
        }
    }
}

bool PlayingSoundtrack::AllNodesHitRepeatLimit() const
{
    auto& nodes = mSoundtrack->GetNodes();
    if(mNonLooping)
    {
        // For non-looping soundtracks, we're done if all nodes have one or more executions.
        // If any node has zero executions, we haven't finished yet.
        for(int i = 0; i < nodes.size(); ++i)
        {
            if(mExecutionCounts[i] == 0)
            {
                return false;
            }
        }
    }
    else
    {
        // For looping soundtracks, we're done if all nodes have hit their repeat limit.
        // Note that plenty of soundtracks don't define repeat limits, so they'll never return false here.
        for(int i = 0; i < nodes.size(); ++i)
        {
            if(nodes[i]->repeat == 0 || nodes[i]->repeat - mExecutionCounts[i] > 0)
            {
                return false;
            }
        }
    }
    return true;
}

void PlayingSoundtrack::ProcessNextNode()
{
    // If no nodes, can't do anything!
    auto& nodes = mSoundtrack->GetNodes();
    if(nodes.empty())
    {
        mTimer = 0.0f;
        return;
    }

    // The previous node must have finished executing at this point, so increment its execution count before going on to the next node.
    int prevNodeIndex = mCurrentNodeIndex;
    if(prevNodeIndex >= 0 && prevNodeIndex < nodes.size())
    {
        mExecutionCounts[prevNodeIndex]++;
    }

    // Update to next node index.
    mCurrentNodeIndex++;

    // If this is a non-looping soundtrack, and we've played all nodes, we can early out - we're done.
    if(mNonLooping && mCurrentNodeIndex >= nodes.size())
    {
        mTimer = 0.0f;
        return;
    }

    // Otherwise, we are looping, so wraparound.
    mCurrentNodeIndex %= nodes.size();

    // Grab the node from the list.
    SoundtrackNode* node = nodes[mCurrentNodeIndex];

    // If this node has a repeat limit, check whether it has been surpassed.
    // If so, just move on to the next node right away.
    if(node->repeat > 0 && node->repeat - mExecutionCounts[mCurrentNodeIndex] <= 0)
    {
        mTimer = 0.0f;
        return;
    }

    // Ok, execute the thing.
    int waitMilliseconds = node->Execute(mSoundtrack, mSoundtrackNodeResults);
    mTimer = static_cast<float>(waitMilliseconds) / 1000.0f;
}

TYPEINFO_INIT(SoundtrackPlayer, Component, 5)
{

}

SoundtrackPlayer::SoundtrackPlayer(Actor* owner) : Component(owner)
{

}

SoundtrackPlayer::~SoundtrackPlayer()
{
    // When a soundtrack player is destructed, all its playing soundtracks should stop.
    // This causes audio to either end immediately or fade out.
    //
    // For sounds with a stop mode of "PlayToEnd", they WILL actually continue to play - that's expected!
    // Any "PlayToEnd" sound that should be stopped when the player is destroyed should have Stop explicitly called with the force flag set.
    StopAll();
}

void SoundtrackPlayer::Play(Soundtrack* soundtrack, bool nonLooping)
{
    if(soundtrack == nullptr) { return; }

    // See if already playing. If so, don't do anything!
    for(auto& playing : mPlaying)
    {
        if(playing.mSoundtrack == soundtrack)
        {
            return;
        }
    }

    // Ok, we are going to play this thing.
    mPlaying.emplace_back(soundtrack, nonLooping);
    mPlaying.back().Play();
}

void SoundtrackPlayer::Stop(Soundtrack* soundtrack, bool force)
{
    if(soundtrack == nullptr) { return; }

    // Find and remove.
    for(auto it = mPlaying.begin(); it != mPlaying.end(); ++it)
    {
        if(it->mSoundtrack == soundtrack)
        {
            // Stop the soundtrack.
            // How the audio stops depends on the "Stop Method" of the current soundtrack node.
            it->Stop(force);

            // Erase from list.
            mPlaying.erase(it);
            return;
        }
    }
}

void SoundtrackPlayer::Stop(const std::string& soundtrackName, bool force)
{
    // Find and remove.
    for(auto it = mPlaying.begin(); it != mPlaying.end(); ++it)
    {
        if(StringUtil::EqualsIgnoreCase(it->mSoundtrack->GetName(), soundtrackName) ||
           StringUtil::EqualsIgnoreCase(it->mSoundtrack->GetNameNoExtension(), soundtrackName))
        {
            // Stop the soundtrack.
            // How the audio stops depends on the "Stop Method" of the current soundtrack node.
            it->Stop(force);

            // Erase from list.
            mPlaying.erase(it);
            return;
        }
    }
}

void SoundtrackPlayer::StopAll(bool force)
{
    // Stop all playing soundtracks.
    for(PlayingSoundtrack& playing : mPlaying)
    {
        playing.Stop(force);
    }
    mPlaying.clear();
}

void SoundtrackPlayer::OnPersist(PersistState& ps)
{
    // Get all currently playing soundtracks.
    std::vector<Soundtrack*> soundtracks;
    if(ps.IsSaving())
    {
        for(PlayingSoundtrack& playing : mPlaying)
        {
            // Only save looping soundtracks.
            // Non-looping soundtracks are only used for one-off sounds, which shouldn't restart on load.
            if(playing.IsLooping())
            {
                soundtracks.push_back(playing.mSoundtrack);
            }
        }
    }

    // Either save or load the entire list of soundtracks.
    ps.Xfer(PERSIST_VAR(soundtracks));

    // If we're loading, start playing the loaded soundtracks.
    // This DOES mean loaded games always play soundtracks from the beginning.
    // As it turns out, this is also how the original game behaves.
    if(ps.IsLoading())
    {
        StopAll(true);
        for(Soundtrack* st : soundtracks)
        {
            Play(st);
        }
    }
}

void SoundtrackPlayer::OnUpdate(float deltaTime)
{
    if(gActionManager.IsSkippingCurrentAction()) { return; }

    // Update each playing soundtrack in turn.
    for(PlayingSoundtrack& playing : mPlaying)
    {
        playing.Update(deltaTime);
    }

    // Most of the time, soundtracks play indefinitely, looping and playing nodes over and over.
    // However, a few soundtracks define repeat limits for all nodes, so they hit a point where they will never play again.
    // If that happens, stop and remove from playing soundtracks.
    for(int i = mPlaying.size() - 1; i >= 0; --i)
    {
        if(mPlaying[i].AllNodesHitRepeatLimit())
        {
            mPlaying[i].Stop();
            mPlaying.erase(mPlaying.begin() + i);
        }
    }
}

} // namespace GK3
