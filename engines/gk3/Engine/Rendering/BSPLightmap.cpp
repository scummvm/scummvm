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

#include "gk3/Engine/Rendering/BSPLightmap.h"

#include "BinaryReader.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Rendering/Texture.h"

namespace GK3 {

TYPEINFO_INIT(BSPLightmap, Asset, GENERATE_TYPE_ID)
{

}

BSPLightmap::~BSPLightmap()
{
    // This class owns the textures created in the constructor, so we must delete them.
    for(auto& texture : mLightmapTextures)
    {
        delete texture;
    }
}

void BSPLightmap::Load(AssetData& data)
{
    BinaryReader reader(data.bytes.get(), data.length);

    // 4 bytes: file identifier "TULM" (MULT backwards).
    std::string identifier = reader.ReadString(4);
    if(identifier != "TLUM")
    {
        LOG_ERROR("BSP lightmap %s does not have MULT file identifier!", mName.c_str());
        return;
    }

    // 4 bytes: number of bitmaps in this asset.
    // This value correlates to the number of BSP surfaces in the corresponding BSP asset.
    unsigned int bitmapCount = reader.ReadUInt();

    // Iterate and read in each bitmap in turn.
    for(unsigned int i = 0; i < bitmapCount; i++)
    {
        // The texture will be read in using the same reader object.
        // This should leave the reader ready to read in the NEXT texture (assuming no texture parsing bugs).
        Texture* texture = new Texture(reader);
        texture->SetFilterMode(Texture::FilterMode::Bilinear);
        texture->SetWrapMode(Texture::WrapMode::Clamp);
        mLightmapTextures.push_back(texture);
    }

    /*
    // Write out for debugging...
    for(int i = 0; i < mLightmapTextures.size(); i++)
    {
        mLightmapTextures[i]->WriteToFile(GetNameNoExtension() + "_lm_" + std::to_string(i) + ".bmp");
    }
    */
}

} // namespace GK3
