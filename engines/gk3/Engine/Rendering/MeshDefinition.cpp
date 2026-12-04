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

#include "gk3/Engine/Rendering/MeshDefinition.h"

namespace GK3 {

MeshDefinition::MeshDefinition(MeshUsage usage, unsigned int vertexCount) :
    meshUsage(usage),
    vertexCount(vertexCount)
{

}

void MeshDefinition::ClearVertexData()
{
    if(ownsData)
    {
        for(int i = 0; i < vertexData.size(); ++i)
        {
            vertexDataTypeHandlers[i]->destroyArray(vertexData[i]);
        }
    }
    vertexData.clear();
    vertexDataTypeHandlers.clear();
}

void MeshDefinition::AddVertexAttribute(const VertexAttribute& attribute)
{
    vertexDefinition.attributes.push_back(attribute);
}

void MeshDefinition::SetIndexData(unsigned int count, unsigned short* data)
{
    indexCount = count;
    indexData = data;
}

} // namespace GK3
