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

// GK3 3D model asset type. The in-memory representation of .MOD assets.
//
// A Model is not actually a renderable object - it just contains one or more
// Meshes, which themselves contain one or more Submeshes. Think of Model as
// the container for the renderable data, like an .FBX or Maya file.
//
// However, Models are fairly important concepts in GK3 because the vertex animation
// technique requires animations to be exactly matched to particular models.
//
#ifndef GK3_ENGINE_RENDERING_MODEL_H
#define GK3_ENGINE_RENDERING_MODEL_H

#include "gk3/Engine/Assets/Asset.h"

#include <string>
#include <vector>

namespace GK3 {

class Mesh;

class Model : public Asset
{
    TYPEINFO_SUB(Model, Asset);
public:
    Model(const std::string& name, AssetScope scope) : Asset(name, scope) { }
    ~Model();

    void Load(AssetData& data);

    const std::vector<Mesh*>& GetMeshes() const { return mMeshes; }

    bool IsBillboard() const { return mBillboard; }

    void WriteToObjFile(const std::string& filePath);

private:
    // A model consists of one or more meshes.
    std::vector<Mesh*> mMeshes;

    // If true, the model should be rendered as a billboard.
    bool mBillboard = false;

    void ParseFromData(uint8_t* data, uint32_t dataLength);
};

} // namespace GK3

#endif
