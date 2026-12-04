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

// A submesh represents a single piece of renderable geometry.
// For the most part, it is a wrapper around a VertexArray, with some extra functionality (raycasting, data querying, etc).
//
#ifndef GK3_ENGINE_RENDERING_SUBMESH_H
#define GK3_ENGINE_RENDERING_SUBMESH_H

#include <string>

#include "gk3/Engine/Rendering/Color32.h"
#include "Vector3.h"
#include "gk3/Engine/Rendering/VertexArray.h"

namespace GK3 {

class Ray;

enum class RenderMode
{
    Triangles,          // Every 3 vertices is one triangle.
    TriangleStrip,      // A triangle is the current vertex and previous two vertices.
    TriangleFan,        // A triangle is the first vertex and subsequent groups of two vertices.
    Lines,              // Every 2 vertices is one line.
    //LineStrip         // Each vertex is connected to previous one with a line.
    LineLoop,           // Each vertex is connected to previous one with a line; final vertex connects to first vertex.
    Points              // Each vertex is a point.
};

class Submesh
{
public:
    Submesh(const MeshDefinition& meshDefinition);

    void SetRenderMode(RenderMode mode) { mRenderMode = mode; }

    void Render();
    void Render(unsigned int offset, unsigned int count);

    unsigned int GetVertexCount() const { return mVertexArray.GetVertexCount(); }
    Vector3 GetVertexPosition(int index) const;
    void SetVertexPosition(int index, const Vector3& position);
    Vector3 GetVertexNormal(int index) const;
    Vector2 GetVertexUV(int index) const;

    int GetTriangleCount() const;
    bool GetTriangle(int index, Vector3& p0, Vector3& p1, Vector3& p2) const;

    bool Raycast(const Ray& ray, float& outRayT, Vector2& outUV);

    void SetPositions(float* positions);
    float* GetPositions() { return mPositions; }

    void SetNormals(float* normals);
    float* GetNormals() { return mNormals; }

    void SetColors(float* colors);
    float* GetColors() { return mColors; }

    void SetUV1s(float* uvs);
    float* GetUV1s() { return mUV1; }

    void SetIndexes(unsigned short* indexes);
    int GetIndexCount() const { return mVertexArray.GetIndexCount(); }
    unsigned short* GetIndexes() { return mIndexes; }

    // Kind of a weird thing where GK3 submeshes hold the texture name.
    // Might make sense to move this to like a subclass or something?
    void SetTextureName(const std::string& textureName) { mTextureName = textureName; }
    const std::string& GetTextureName() const { return mTextureName; }

    void SetColor(const Color32& color) { mColor = color; }
    const Color32& GetColor() const { return mColor; }

private:
    // Indicates how this mesh is rendered.
    // Dictates what rendering command we use in the underlying rendering system.
    RenderMode mRenderMode = RenderMode::Triangles;

    // Pointers to mesh data.
    // This data is owned by VertexArray, but efficient to cache pointers here for raycasting/querying.
    float* mPositions = nullptr;
    float* mColors = nullptr;
    float* mNormals = nullptr;
    float* mUV1 = nullptr;
    unsigned short* mIndexes = nullptr;

    // Vertex array that actually renders using the underlying rendering system.
    VertexArray mVertexArray;

    // Name of the default texture to use for this submesh.
    std::string mTextureName;

    // A color/tint applied to the entire submesh.
    Color32 mColor = Color32::White;
};

} // namespace GK3

#endif
