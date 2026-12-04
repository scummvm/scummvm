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

#include "gk3/GK3/Actors/FootstepManager.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Audio/Audio.h"
#include "gk3/Engine/IO/Ini/IniReader.h"
#include "gk3/Engine/Util/Loader.h"
#include "gk3/Engine/Math/Random.h"
#include "gk3/Engine/Assets/TextAsset.h"

namespace GK3 {

FootstepManager gFootstepManager;

void FootstepManager::Init()
{
    Loader::Load([this](){
        // STEP 1: FLOORMAP maps texture names to a floor type.
        {
            // Get FLOORMAP text file as a raw buffer.
            TextAsset* textFile = gAssetManager.LoadAsset<TextAsset>("FLOORMAP.TXT", AssetScope::Manual);

            // Pass that along to INI parser, since it is plain text and in INI format.
            IniReader parser(textFile->GetText(), textFile->GetTextLength());

            // There's only one section in this file - FloorMap.
            IniSection section;
            while(parser.ReadNextSection(section))
            {
                for(auto& line : section.lines)
                {
                    // Key of first entry is the floor type.
                    std::string floorType = line.entries[0].key;

                    // All values are texture names (with no extension).
                    // Note the value of the first entry is also used (it is a valid texture name too).
                    // Map them to the floor type.
                    for(size_t i = 0; i < line.entries.size(); ++i)
                    {
                        IniKeyValue& current = line.entries[i];
                        mTextureNameToFloorType[current.value] = floorType;
                    }
                }
            }

            // Done with this asset.
            delete textFile;
        }

        // STEP 2: FOOTSTEPS maps floor types to audio files for footsteps.
        {
            // Next up: read in all the footstep data.
            TextAsset* textFile = gAssetManager.LoadAsset<TextAsset>("FOOTSTEPS.TXT", AssetScope::Manual);

            // Again, it's just an INI text file.
            IniReader footstepParser(textFile->GetText(), textFile->GetTextLength());

            // Each section in this file correlates to a shoe type.
            IniSection section;
            while(footstepParser.ReadNextSection(section))
            {
                // Section name is the shoe type.
                std::string shoeType = section.name;

                // This will either return an existing list or create a new one.
                ShoeSounds& shoeSounds = mShoeTypeToShoeSounds[shoeType];

                // Each entry maps a floor type to an audio file name.
                for(auto& line : section.lines)
                {
                    // Key of first entry is the floor type.
                    std::string floorType = line.entries[0].key;

                    // Grab the audio vector for this floor type.
                    // Gets an existing list or creates a new empty one.
                    auto& footsteps = shoeSounds.floorTypeToFootsteps[floorType];

                    // All values are audio files that go along with this shoeType/floorType pair.
                    for(size_t i = 0; i < line.entries.size(); ++i)
                    {
                        IniKeyValue& current = line.entries[i];
                        Audio* audio = gAssetManager.LoadAsset<Audio>(current.value);
                        if(audio != nullptr)
                        {
                            footsteps.push_back(audio);
                        }
                    }
                }
            }

            // Done with this asset.
            delete textFile;
        }

        // STEP 3: FOOTSCUFFS maps floor types to audio files for footscuffs.
        {
            // Finally, very similar thing with the footscuff data.
            TextAsset* textFile = gAssetManager.LoadAsset<TextAsset>("FOOTSCUFFS.TXT", AssetScope::Manual);

            // Again, it's just an INI text file.
            IniReader footscuffParser(textFile->GetText(), textFile->GetTextLength());

            // Each section in this file correlates to a shoe type.
            IniSection section;
            while(footscuffParser.ReadNextSection(section))
            {
                // Section name is the shoe type.
                std::string shoeType = section.name;

                // This will either return an existing list or create a new one.
                ShoeSounds& shoeSounds = mShoeTypeToShoeSounds[shoeType];

                // Each entry maps a floor type to an audio file name.
                for(auto& line : section.lines)
                {
                    // Key of first entry is the floor type.
                    std::string floorType = line.entries[0].key;

                    // Grab the audio vector for this floor type.
                    // Again, gets an existing list or creates a new empty one.
                    auto& footscuffs = shoeSounds.floorTypeToFootscuffs[floorType];

                    // All values are audio files that go along with this shoeType/floorType pair.
                    for(size_t i = 0; i < line.entries.size(); ++i)
                    {
                        IniKeyValue& current = line.entries[i];
                        Audio* audio = gAssetManager.LoadAsset<Audio>(current.value);
                        if(audio != nullptr)
                        {
                            footscuffs.push_back(audio);
                        }
                    }
                }
            }

            // Done with this asset.
            delete textFile;
        }
    });
}

Audio* FootstepManager::GetFootstep(const std::string& shoeType, const std::string& floorTextureName)
{
    // First off, look up the floor type that correlates to this floor texture.
    // If we can't find it, no footstep sound!
    auto floorTypeIt = mTextureNameToFloorType.find(floorTextureName);
    if(floorTypeIt == mTextureNameToFloorType.end())
    {
        return nullptr;
    }

    // Look up the shoe sounds based on shoe type.
    // Again, if we can't find it, no footstep sound!
    auto shoeTypeIt = mShoeTypeToShoeSounds.find(shoeType);
    if(shoeTypeIt == mShoeTypeToShoeSounds.end())
    {
        return nullptr;
    }

    // For this shoe type, grab the list of sounds we can use for this floor type.
    // Yet again, if we can't find any sounds, no footstep sound!
    auto& floorTypeToFootsteps = shoeTypeIt->second.floorTypeToFootsteps;
    auto footstepSoundsIt = floorTypeToFootsteps.find(floorTypeIt->second);
    if(footstepSoundsIt == floorTypeToFootsteps.end())
    {
        return nullptr;
    }

    // We finally have the list of sounds. Hopefully it's not empty...
    auto& footstepSounds = footstepSoundsIt->second;
    if(footstepSounds.size() <= 0) { return nullptr; }

    // Return one randomly.
    return footstepSounds[Random::Range(0, (int)footstepSounds.size())];
}

Audio* FootstepManager::GetFootscuff(const std::string& shoeType, const std::string& floorTextureName)
{
    // First off, look up the floor type that correlates to this floor texture.
    // If we can't find it, no footstep sound!
    auto floorTypeIt = mTextureNameToFloorType.find(floorTextureName);
    if(floorTypeIt == mTextureNameToFloorType.end())
    {
        return nullptr;
    }

    // Look up the shoe sounds based on shoe type.
    // Again, if we can't find it, no footstep sound!
    auto shoeTypeIt = mShoeTypeToShoeSounds.find(shoeType);
    if(shoeTypeIt == mShoeTypeToShoeSounds.end())
    {
        return nullptr;
    }

    // For this shoe type, grab the list of sounds we can use for this floor type.
    // Yet again, if we can't find any sounds, no footstep sound!
    auto& floorTypeToFootscuffs = shoeTypeIt->second.floorTypeToFootscuffs;
    auto footscuffSoundsIt = floorTypeToFootscuffs.find(floorTypeIt->second);
    if(footscuffSoundsIt == floorTypeToFootscuffs.end())
    {
        return nullptr;
    }

    // We finally have the list of sounds. Hopefully it's not empty...
    auto& footscuffSounds = footscuffSoundsIt->second;
    if(footscuffSounds.size() <= 0) { return nullptr; }

    // Return one randomly.
    return footscuffSounds[Random::Range(0, static_cast<int>(footscuffSounds.size()))];
}

} // namespace GK3
