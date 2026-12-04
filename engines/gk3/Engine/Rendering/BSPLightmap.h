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

// A lightmap for BSP geometry. Contains an array of textures meant to
// be applied to BSP surfaces to give the appearance of light and shadows.
//
// Each lightmap is meant for a specific BSP geometry. A BSP may have multiple
// lightmaps (e.g. a lightmap for morning, one for evening, one for night).
//
// In-memory representation of .MUL files. The MUL file format is basically
// a blob containing one or more BMP files.
//
#ifndef GK3_ENGINE_RENDERING_BSPLIGHTMAP_H
#define GK3_ENGINE_RENDERING_BSPLIGHTMAP_H

#include "gk3/Engine/Assets/Asset.h"

#include <string>
#include <vector>

namespace GK3 {

class Texture;

class BSPLightmap : public Asset
{
    TYPEINFO_SUB(BSPLightmap, Asset);
public:
    BSPLightmap(const std::string& name, AssetScope scope) : Asset(name, scope) { }
    ~BSPLightmap();

    void Load(AssetData& data);

    const std::vector<Texture*>& GetLightmapTextures() const { return mLightmapTextures; }

private:
    // Textures loaded from the MUL file.
    // Order is important, and aligns with order of surfaces in BSP file.
    // Unlike most Textures, this asset owns these Textures, and is responsible for cleanup!
    std::vector<Texture*> mLightmapTextures;
};

} // namespace GK3

#endif
