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

#include "gk3/GK3/Scene/SceneGeometryData.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Rendering/BSP.h"
#include "gk3/Engine/Rendering/BSPLightmap.h"

namespace GK3 {

void SceneGeometryData::Load(const std::string& sceneAssetName)
{
    // Load the desired scene asset - chosen based on settings block.
    mSceneAsset = gAssetManager.LoadAsset<SceneAsset>(sceneAssetName, AssetScope::Scene);

    // Load the BSP data, which is specified by the scene model.
    // If this is null, the game will still work...but there's no BSP geometry!
    if(mSceneAsset != nullptr)
    {
        mBSP = gAssetManager.LoadAsset<BSP>(mSceneAsset->GetBSPName(), AssetScope::Scene);
    }
    else
    {
        mBSP = gAssetManager.LoadAsset<BSP>("DEFAULT.BSP");
    }

    // Load BSP lightmap data.
    mBSPLightmap = gAssetManager.LoadAsset<BSPLightmap>(sceneAssetName, AssetScope::Scene);

    // Apply lightmap to BSP.
    if(mBSP != nullptr && mBSPLightmap != nullptr)
    {
        mBSP->ApplyLightmap(*mBSPLightmap);
    }
}

} // namespace GK3
