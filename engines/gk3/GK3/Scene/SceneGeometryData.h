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

// Describes all the data associated with a scene's geometry.
// This includes: BSP geometry, BSP lightmaps, and scene w/ optional skybox & light data.
//
#ifndef GK3_GK3_SCENE_SCENEGEOMETRYDATA_H
#define GK3_GK3_SCENE_SCENEGEOMETRYDATA_H

#include <string>

#include "gk3/GK3/Scene/SceneAsset.h"

namespace GK3 {

class BSP;
class BSPLightmap;
class SceneAsset;
class Skybox;

class SceneGeometryData
{
public:
    void Load(const std::string& sceneAssetName);

    BSP* GetBSP() const { return mBSP; }
    Skybox* GetSkybox() const { return mSceneAsset != nullptr ? mSceneAsset->GetSkybox() : nullptr; }

private:
    // The scene asset. One *must* be defined, but really just so we can get the BSP data.
    // A skybox *may* also be defined in here.
    SceneAsset* mSceneAsset = nullptr;

    // BSP model, retrieved from the Scene asset.
    BSP* mBSP = nullptr;

    // BSP lightmap, determined from the scene asset.
    // The rule seems to be that the lightmap to be used always has the same name as the scene asset.
    BSPLightmap* mBSPLightmap = nullptr;
};

} // namespace GK3

#endif
