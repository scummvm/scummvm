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

#include "gk3/Engine/Rendering/Mesh.h"

#include <cassert>

#include "gk3/Engine/Primitives/Collisions.h"

namespace GK3 {

Mesh::~Mesh()
{
    for(auto& submesh : mSubmeshes)
    {
        delete submesh;
    }
}

void Mesh::Render()
{
    for(auto& submesh : mSubmeshes)
    {
        submesh->Render();
    }
}

void Mesh::Render(unsigned int submeshIndex)
{
    assert(submeshIndex < mSubmeshes.size());
    mSubmeshes[submeshIndex]->Render();
}

void Mesh::Render(unsigned int submeshIndex, unsigned int offset, unsigned int count)
{
    assert(submeshIndex < mSubmeshes.size());
    mSubmeshes[submeshIndex]->Render(offset, count);
}

Submesh* Mesh::AddSubmesh(const MeshDefinition& meshDefinition)
{
    Submesh* submesh = new Submesh(meshDefinition);
    mSubmeshes.push_back(submesh);
    return submesh;
}

bool Mesh::Raycast(const Ray& ray, float& outRayT, int& outSubmeshIndex, Vector2& outUV)
{
    // Ensure t value is at default.
    outRayT = FLT_MAX;

    // Before we check per-triangle collision, do a broader AABB check.
    // If we don't hit the AABB, then we shouldn't hit any triangle.
    float aabbT = FLT_MAX;
    if(Intersect::TestRayAABB(ray, mAABB, aabbT))
    {
        // If hit the AABB, do a per-triangle check as well for more precise detection.
        // For example, Gabe's AABBs are pretty rough, so you can select him when clicking nowhere near him (a foot left of his arm).
        // This isn't how the original game works, so I think they must do a per-triangle check as well.
        for(int i = 0; i < mSubmeshes.size(); ++i)
        {
            float submeshRayT = FLT_MAX;
            if(mSubmeshes[i]->Raycast(ray, submeshRayT, outUV))
            {
                if(submeshRayT < outRayT)
                {
                    outRayT = submeshRayT;
                    outSubmeshIndex = i;
                }
            }
        }
    }

    // Either didn't hit AABB or did hit AABB, but failed triangle test.
    return outRayT < FLT_MAX;
}

} // namespace GK3
