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

// A chunk of geometry that can be rendered by the GPU.
// The lowest-level rendering object you can use.
//
// The VA creates/owns GPU resources.
//
// It also allocates and manages memory for vertex/index data.
// You can assume any data passed to VA is copied internally - so buffers do not need to be dynamically allocated.
//
#ifndef GK3_ENGINE_RENDERING_VERTEXARRAY_H
#define GK3_ENGINE_RENDERING_VERTEXARRAY_H

#include "gk3/Engine/Rendering/Graphics/GAPI.h"
#include "gk3/Engine/Rendering/MeshDefinition.h"

namespace GK3 {

class VertexArray
{
public:
    VertexArray() = default;
    VertexArray(const MeshDefinition& data);
    ~VertexArray();

    // VertexArrays contain handles to GPU resources, so don't allow copying!
    VertexArray(const VertexArray& other) = delete;
    VertexArray& operator=(const VertexArray& other) = delete;

    // VertexArrays can be moved to/from.
    VertexArray(VertexArray&& other) noexcept;
    VertexArray& operator=(VertexArray&& other) noexcept;

    void DrawTriangles();
    void DrawTriangles(uint32_t offset, uint32_t count);

    void DrawTriangleStrips();
    void DrawTriangleStrips(uint32_t offset, uint32_t count);

    void DrawTriangleFans();
    void DrawTriangleFans(uint32_t offset, uint32_t count);

    void DrawLines();
    void DrawLines(uint32_t offset, uint32_t count);

    void DrawLineLoop();
    void DrawLineLoop(uint32_t offset, uint32_t count);

    void DrawPoints();
    void DrawPoints(uint32_t offset, uint32_t count);

    void Draw(GAPI::Primitive mode);
    void Draw(GAPI::Primitive mode, uint32_t offset, uint32_t count);

    unsigned int GetVertexCount() const { return mData.vertexCount; }
    unsigned int GetIndexCount() const { return mData.indexCount; }

    void ChangeVertexData(void* data);
    void ChangeVertexData(VertexAttribute::Semantic semantic, void* data);

    void ChangeIndexData(uint16_t* indexes);
    void ChangeIndexData(uint16_t* indexes, uint32_t count);

private:
    // Mesh data (vertices, normals, indexes, etc).
    // This is maintained and holds CPU-side copies of all mesh data.
    MeshDefinition mData;

    // Handle to the vertex buffer in the graphics system.
    BufferHandle mVertexBuffer = nullptr;

    // Handle to the (optional) index buffer in the graphics system.
    BufferHandle mIndexBuffer = nullptr;

    void CreateVertexBuffer();
    void CreateIndexBuffer();
};

} // namespace GK3

#endif
