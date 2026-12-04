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

#include "gk3/GK3/Audio/Soundtrack.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Audio/Audio.h"
#include "gk3/GK3/GKObject.h"
#include "gk3/Engine/IO/Ini/IniReader.h"
#include "gk3/Engine/Math/Random.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/GK3/Scene/SceneManager.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

int WaitNode::Execute(Soundtrack* soundtrack, SoundtrackNodeResults& outResults)
{
    // Since a wait node does not actually have any audio, clear the provided sound handle to reflect this.
    outResults.soundHandle = PlayingSoundHandle();
    outResults.stopMethod = StopMethod::Immediate;
    outResults.fadeOutTimeMs = 0;

    // Do random check. If it fails, we don't execute.
    // But note execution count is still incremented!
    int randomCheck = Random::Range(1, 101);
    if(randomCheck > random) { return 0; }

    // We will execute this node. Decide wait time based on min/max.
    if(minWaitTimeMs == maxWaitTimeMs) { return minWaitTimeMs; }
    if(maxWaitTimeMs == 0 && minWaitTimeMs > 0) { return minWaitTimeMs; }
    if(maxWaitTimeMs != 0 && minWaitTimeMs > maxWaitTimeMs) { return minWaitTimeMs; }

    // Normal case - random between min and max.
    return Random::Range(minWaitTimeMs, maxWaitTimeMs);
}

int SoundNode::Execute(Soundtrack* soundtrack, SoundtrackNodeResults& outResults)
{
    // Do random check. If it fails, we don't execute.
    // But note execution count is still incremented!
    int randomCheck = Random::Range(1, 101);
    if(randomCheck > random) { return 0; }

    // Definitely want to play the sound, if it exists.
    Audio* audio = gAssetManager.LoadAsset<Audio>(soundName, soundtrack->GetScope());
    if(audio == nullptr) { return 0; }

    // Create audio play params struct.
    PlayAudioParams playParams;
    playParams.audio = audio;
    playParams.audioType = soundtrack->GetSoundType();

    // Fade in time is specified in milliseconds, but audio system wants it in seconds.
    playParams.fadeInTime = static_cast<float>(fadeInTimeMs) * 0.001f;

    // Volume is specified as 0-100, but audio system expects 0.0-1.0.
    playParams.volume = static_cast<float>(volume) * 0.01f;

    // Handle 3D parameters.
    playParams.is3d = is3d;
    if(is3d)
    {
        playParams.position = position;
        if(!followModelName.empty())
        {
            GKObject* obj = gSceneManager.GetScene()->GetSceneObjectByModelName(followModelName);
            if(obj != nullptr)
            {
                outResults.followObj = obj;
                playParams.position = obj->GetAudioPosition();
            }
        }

        playParams.minDist = minDist;
        playParams.maxDist = maxDist;
    }

    // Set looping or not.
    playParams.loopCount = loop ? -1 : 0;

    // Get the sound playing!
    outResults.soundHandle = gAudioManager.Play(playParams);

    // Let the caller know the desired stop method, in case the soundtrack needs to stop while this node is playing.
    outResults.stopMethod = stopMethod;
    outResults.fadeOutTimeMs = fadeOutTimeMs;

    // Return audio length. Gotta convert seconds to milliseconds.
    return (int)(audio->GetDuration() * 1000.0f);
}

int PrsNode::Execute(Soundtrack* soundtrack, SoundtrackNodeResults& outResults)
{
    if(soundNodes.empty()) { return 0; }

    size_t randomIndex = Random::RangeSize(0, soundNodes.size());
    return soundNodes[randomIndex]->Execute(soundtrack, outResults);
}

TYPEINFO_INIT(Soundtrack, Asset, GENERATE_TYPE_ID)
{

}

Soundtrack::~Soundtrack()
{
    // Delete dynamically allocated nodes.
    for(auto& node : mNodes)
    {
        delete node;
    }
}

void Soundtrack::Load(AssetData& data)
{
    IniReader parser(data.bytes.get(), data.length);
    IniSection section;
    std::vector<SoundNode*> prsSoundNodes;
    while(parser.ReadNextSection(section))
    {
        // If this isn't a PRS node, and we have just parsed one or more PRS nodes,
        // we need to generate the PRS node and add it to our list.
        if(!prsSoundNodes.empty() && !StringUtil::EqualsIgnoreCase(section.name, "PRS"))
        {
            PrsNode* prsNode = new PrsNode();
            prsNode->soundNodes = prsSoundNodes;
            mNodes.push_back(prsNode);
            prsSoundNodes.clear();
        }

        if(StringUtil::EqualsIgnoreCase(section.name, "WAIT"))
        {
            // Parse wait node keys and add to nodes list.
            WaitNode* node = new WaitNode();
            for(auto& line : section.lines)
            {
                IniKeyValue& entry = line.entries[0];
                if(StringUtil::EqualsIgnoreCase(entry.key, "MinWaitMs"))
                {
                    node->minWaitTimeMs = entry.GetValueAsInt();
                }
                else if(StringUtil::EqualsIgnoreCase(entry.key, "MaxWaitMs"))
                {
                    node->maxWaitTimeMs = entry.GetValueAsInt();
                }
                else if(StringUtil::EqualsIgnoreCase(entry.key, "Repeat"))
                {
                    node->repeat = entry.GetValueAsInt();
                }
                else if(StringUtil::EqualsIgnoreCase(entry.key, "Random"))
                {
                    node->random = entry.GetValueAsInt();
                }
                else
                {
                    LOG_WARNING("Unexpected WAIT key %s in Soundtrack %s.", entry.key.c_str(), mName.c_str());
                }
            }
            mNodes.push_back(node);
        }
        else if(StringUtil::EqualsIgnoreCase(section.name, "SOUND"))
        {
            // Parse sound node and add to node list.
            SoundNode* node = ParseSoundNodeFromSection(section);
            mNodes.push_back(node);
        }
        else if(StringUtil::EqualsIgnoreCase(section.name, "PRS"))
        {
            // Parse sound node.
            SoundNode* soundNode = ParseSoundNodeFromSection(section);

            // Repeat and loop are ignored for PRS.
            soundNode->repeat = 0;
            soundNode->loop = false;

            // Add it to prs sound nodes.
            prsSoundNodes.push_back(soundNode);
        }
        else if(StringUtil::EqualsIgnoreCase(section.name, "SOUNDTRACK"))
        {
            for(auto& line : section.lines)
            {
                IniKeyValue& entry = line.entries[0];
                if(StringUtil::EqualsIgnoreCase(entry.key, "SoundType"))
                {
                    if(StringUtil::EqualsIgnoreCase(entry.value, "Music"))
                    {
                        mSoundType = AudioType::Music;
                    }
                    else if(StringUtil::EqualsIgnoreCase(entry.value, "Ambient"))
                    {
                        mSoundType = AudioType::Ambient;
                    }
                    else if(StringUtil::EqualsIgnoreCase(entry.value, "SFX"))
                    {
                        mSoundType = AudioType::SFX;
                    }
                }
                else
                {
                    LOG_WARNING("Unexpected SOUNTRACK key %s in Soundtrack %s.", entry.key.c_str(), mName.c_str());
                }
            }
        }
        else
        {
            LOG_WARNING("Unexpected section %s in Soundtrack %s.", section.name.c_str(), mName.c_str());
        }
    }
}

SoundNode* Soundtrack::ParseSoundNodeFromSection(IniSection& section)
{
    SoundNode* node = new SoundNode();
    for(auto& line : section.lines)
    {
        IniKeyValue& entry = line.entries[0];
        if(StringUtil::EqualsIgnoreCase(entry.key, "Name"))
        {
            node->soundName = entry.value;
        }
        else if(StringUtil::EqualsIgnoreCase(entry.key, "Volume"))
        {
            node->volume = entry.GetValueAsInt();
        }
        else if(StringUtil::EqualsIgnoreCase(entry.key, "Repeat"))
        {
            node->repeat = entry.GetValueAsInt();
        }
        else if(StringUtil::EqualsIgnoreCase(entry.key, "Random"))
        {
            node->random = entry.GetValueAsInt();
        }
        else if(StringUtil::EqualsIgnoreCase(entry.key, "Loop"))
        {
            node->loop = entry.GetValueAsInt() != 0;
        }
        else if(StringUtil::EqualsIgnoreCase(entry.key, "FadeInMs"))
        {
            node->fadeInTimeMs = entry.GetValueAsInt();
        }
        else if(StringUtil::EqualsIgnoreCase(entry.key, "StopMethod"))
        {
            // Three stop methods are supported.
            // Default to first one if unknown value is passed.
            int stopMethod = entry.GetValueAsInt();
            switch(stopMethod)
            {
            default:
            case 0:
                node->stopMethod = StopMethod::PlayToEnd;
                break;

            case 1:
                node->stopMethod = StopMethod::FadeOut;
                break;

            case 2:
                node->stopMethod = StopMethod::Immediate;
                break;
            }
        }
        else if(StringUtil::EqualsIgnoreCase(entry.key, "FadeOutMs"))
        {
            node->fadeOutTimeMs = entry.GetValueAsInt();
        }
        else if(StringUtil::EqualsIgnoreCase(entry.key, "3D"))
        {
            node->is3d = entry.GetValueAsInt() != 0;
        }
        else if(StringUtil::EqualsIgnoreCase(entry.key, "MinDist"))
        {
            node->minDist = entry.GetValueAsFloat();
        }
        else if(StringUtil::EqualsIgnoreCase(entry.key, "MaxDist"))
        {
            node->maxDist = entry.GetValueAsFloat();
        }
        else if(StringUtil::EqualsIgnoreCase(entry.key, "X"))
        {
            node->position.x = entry.GetValueAsFloat();
        }
        else if(StringUtil::EqualsIgnoreCase(entry.key, "Y"))
        {
            node->position.y = entry.GetValueAsFloat();
        }
        else if(StringUtil::EqualsIgnoreCase(entry.key, "Z"))
        {
            node->position.z = entry.GetValueAsFloat();
        }
        else if(StringUtil::EqualsIgnoreCase(entry.key, "Follow"))
        {
            node->followModelName = entry.value;
        }
        else
        {
            LOG_WARNING("Unexpected sound node key %s in Soundtrack %s.", entry.key.c_str(), mName.c_str());
        }
    }
    return node;
}

} // namespace GK3
