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

// A "scene" asset. Mainly indicates BSP and light positions for a scene.
// The term "scene" is a bit overloaded...but this is just a small text asset that defines some geometry features of the scene.
//
// In-memory representation of a .SCN asset.
//
#ifndef GK3_GK3_SCENE_SCENEASSET_H
#define GK3_GK3_SCENE_SCENEASSET_H

#include "gk3/Engine/Assets/Asset.h"

#include <string>
#include <vector>

#include "gk3/Engine/Rendering/Color32.h"
#include "Vector3.h"

namespace GK3 {

class Skybox;
struct SkyboxTextures;

/*
// SCN assets often have fairly complex lighting definitions in them.
// However, after experimenting with the original game, as far as I can tell, they are not used at all for lighting at runtime.
// Perhaps they were used for lightmap generation?
struct SceneLight
{
    std::string name;
    int type = 0;
    Vector3 position;
    Vector3 direction;
    Color32 color;
    float hotspot = 0.0f;
    float falloff = 0.0f;
    float attenuationStart = 0.0f;
    float attenuationEnd = 0.0f;
    bool useAttenuation = false;
    bool castShadows = false;
    bool overshoot = false;
    float intensity = 1.0f;
    float radius = 1.0f;
    int decayType = 0;
};
*/

class SceneAsset : public Asset
{
    TYPEINFO_SUB(SceneAsset, Asset);
public:
    static void FixGK3SkyboxTextures(SkyboxTextures& skyboxTextures);

    SceneAsset(const std::string& name, AssetScope scope) : Asset(name, scope) { }
    ~SceneAsset();

    void Load(AssetData& data);

    const std::string& GetBSPName() const { return mBspName; }
    Skybox* GetSkybox() const { return mSkybox; }

private:
    // Often, the BSP name is equal to the SCN name.
    std::string mBspName;

    // A skybox to use for the scene. This might also be specified in the SIF.
    Skybox* mSkybox = nullptr;

    // Lights defined for this scene.
    //std::vector<SceneLight> mLights;

    void ParseFromData(uint8_t* data, uint32_t dataLength);
};

} // namespace GK3

#endif
