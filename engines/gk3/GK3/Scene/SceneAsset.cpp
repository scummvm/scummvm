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

#include "gk3/GK3/Scene/SceneAsset.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/IO/Ini/IniReader.h"
#include "gk3/Engine/Rendering/Renderer.h"
#include "gk3/Engine/Rendering/Skybox.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

void SceneAsset::FixGK3SkyboxTextures(SkyboxTextures& textures)
{
    // GK3 puts the front texture in the -Z direction, and the back texture in the +Z direction.
    // I have no idea why this is the case, but even in the original game, this is true.
    std::swap(textures.named.back, textures.named.front);

    // GK3 up/down textures are rotated counter-clockwise 90 degrees.
    // Not sure why this choice was made, but it's required for skybox seams to match up.
    // Note that we can ONLY do this operation here if the textures have SCENE scope.
    // If not, then re-entering the scene would rotate the textures again, giving wrong results.
    if(textures.named.bottom != nullptr && textures.named.bottom->GetScope() == AssetScope::Scene)
    {
        textures.named.bottom->RotateCounterclockwise();
    }
    if(textures.named.top != nullptr && textures.named.top->GetScope() == AssetScope::Scene)
    {
        textures.named.top->RotateCounterclockwise();
    }
}

TYPEINFO_INIT(SceneAsset, Asset, GENERATE_TYPE_ID)
{
    TYPEINFO_VAR(SceneAsset, VariableType::String, mBspName);
}

SceneAsset::~SceneAsset()
{
    delete mSkybox;
}

void SceneAsset::Load(AssetData& data)
{
    ParseFromData(data.bytes.get(), data.length);
}

void SceneAsset::ParseFromData(uint8_t* data, uint32_t dataLength)
{
    IniReader parser(data, dataLength);
    parser.SetMultipleKeyValuePairsPerLine(false);

    IniSection section;
    while(parser.ReadNextSection(section))
    {
        if(section.name.empty())
        {
            for(auto& line : section.lines)
            {
                IniKeyValue& entry = line.entries.front();
                if(StringUtil::EqualsIgnoreCase(entry.key, "bsp"))
                {
                    mBspName = entry.value;
                }
            }
        }
        else if(StringUtil::EqualsIgnoreCase(section.name, "Skybox"))
        {
            if(!section.lines.empty())
            {
                SkyboxTextures skyboxTextures;
                float azimuth = 0.0f;
                for(auto& line : section.lines)
                {
                    IniKeyValue& entry = line.entries.front();
                    if(StringUtil::EqualsIgnoreCase(entry.key, "left"))
                    {
                        skyboxTextures.named.left = gRenderer.LoadSceneTexture(entry.value, GetScope());
                    }
                    else if(StringUtil::EqualsIgnoreCase(entry.key, "right"))
                    {
                        skyboxTextures.named.right = gRenderer.LoadSceneTexture(entry.value, GetScope());
                    }
                    else if(StringUtil::EqualsIgnoreCase(entry.key, "back"))
                    {
                        skyboxTextures.named.back = gRenderer.LoadSceneTexture(entry.value, GetScope());
                    }
                    else if(StringUtil::EqualsIgnoreCase(entry.key, "front"))
                    {
                        skyboxTextures.named.front = gRenderer.LoadSceneTexture(entry.value, GetScope());
                    }
                    else if(StringUtil::EqualsIgnoreCase(entry.key, "down"))
                    {
                        skyboxTextures.named.bottom = gRenderer.LoadSceneTexture(entry.value, GetScope());
                    }
                    else if(StringUtil::EqualsIgnoreCase(entry.key, "up"))
                    {
                        skyboxTextures.named.top = gRenderer.LoadSceneTexture(entry.value, GetScope());
                    }
                    else if(StringUtil::EqualsIgnoreCase(entry.key, "azimuth"))
                    {
                        azimuth = Math::ToRadians(entry.GetValueAsFloat());
                    }
                }

                // GK3 does some non-standard stuff with the skybox textures.
                FixGK3SkyboxTextures(skyboxTextures);

                // Create the skybox.
                mSkybox = new Skybox(skyboxTextures);
                mSkybox->SetAzimuth(azimuth);
            }
        }
        else if(StringUtil::EqualsIgnoreCase(section.name, "Lights") || StringUtil::EqualsIgnoreCase(section.name, "Models"))
        {
            // We are not doing anything with these sections right now - except ignoring them.
        }
        else
        {
            /*
            // Any other section MUST BE (as far as I know) a light definition.
            mLights.emplace_back();
            mLights.back().name = section.name;

            for(auto& line : section.lines)
            {
                IniKeyValue& entry = line.entries.front();
                if(StringUtil::EqualsIgnoreCase(entry.key, "Type"))
                {
                    mLights.back().type = entry.GetValueAsInt();
                }
                else if(StringUtil::EqualsIgnoreCase(entry.key, "Position"))
                {
                    mLights.back().position = entry.GetValueAsVector3();
                }
                else if(StringUtil::EqualsIgnoreCase(entry.key, "Direction"))
                {
                    mLights.back().direction = entry.GetValueAsVector3();
                }
                else if(StringUtil::EqualsIgnoreCase(entry.key, "Color"))
                {
                    // Colors in SCN are floating point.
                    // Since we don't yet have support for that, just read in as floats and convert to Color32.
                    Vector3 color = entry.GetValueAsVector3();
                    mLights.back().color = Color32(static_cast<int>(color.x * 255),
                                                   static_cast<int>(color.y * 255),
                                                   static_cast<int>(color.z * 255));
                }
                else if(StringUtil::EqualsIgnoreCase(entry.key, "Hotspot"))
                {
                    mLights.back().hotspot = entry.GetValueAsFloat();
                }
                else if(StringUtil::EqualsIgnoreCase(entry.key, "Falloff"))
                {
                    mLights.back().falloff = entry.GetValueAsFloat();
                }
                else if(StringUtil::EqualsIgnoreCase(entry.key, "AttenStart"))
                {
                    mLights.back().attenuationStart = entry.GetValueAsFloat();
                }
                else if(StringUtil::EqualsIgnoreCase(entry.key, "AttenEnd"))
                {
                    mLights.back().attenuationEnd = entry.GetValueAsFloat();
                }
                else if(StringUtil::EqualsIgnoreCase(entry.key, "UseAtten"))
                {
                    mLights.back().useAttenuation = entry.GetValueAsInt() != 0;
                }
                else if(StringUtil::EqualsIgnoreCase(entry.key, "CastShadows"))
                {
                    mLights.back().castShadows = entry.GetValueAsInt() != 0;
                }
                else if(StringUtil::EqualsIgnoreCase(entry.key, "Overshoot"))
                {
                    mLights.back().overshoot = entry.GetValueAsInt() != 0;
                }
                else if(StringUtil::EqualsIgnoreCase(entry.key, "Intensity"))
                {
                    mLights.back().intensity = entry.GetValueAsFloat();
                }
                else if(StringUtil::EqualsIgnoreCase(entry.key, "Radius"))
                {
                    mLights.back().radius = entry.GetValueAsFloat();
                }
                else if(StringUtil::EqualsIgnoreCase(entry.key, "DecayType"))
                {
                    mLights.back().decayType = entry.GetValueAsInt();
                }
            }
            */
        }
    }

    // If no BSP name was specified in the SCN file, default to the asset name with no extension.
    if(mBspName.empty())
    {
        mBspName = GetNameNoExtension();
    }
}

} // namespace GK3
