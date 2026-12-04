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

#include "gk3/Engine/UI/Shapes/UIRectangles.h"

#include "Matrix3.h"
#include "gk3/Engine/Rendering/Mesh.h"
#include "gk3/Engine/UI/Shapes/UILines.h"

namespace GK3 {

TYPEINFO_INIT(UIRectangles, UIShapes<UIRectangle>, 25)
{

}

UIRectangles::UIRectangles(Actor* owner) : UIShapes<UIRectangle>(owner)
{

}

void UIRectangles::Add(const Vector2& center, const Vector2& size, float angle)
{
    UIRectangle rect;
    rect.center = center;
    rect.size = size;
    rect.angle = angle;
    UIShapes<UIRectangle>::Add(rect);
}

void UIRectangles::GenerateMesh(const std::vector<UIRectangle>& shapes, Mesh* mesh)
{
    #if defined(NEW_SHAPE_RENDERING)
    // A rectangle is really just 4 line segments, so we can lean on existing line mesh generation code.
    std::vector<LineSegment> lineSegments;
    for(int i = 0; i < shapes.size(); ++i)
    {
        float halfWidth = shapes[i].size.x * 0.5f;
        float halfHeight = shapes[i].size.y * 0.5f;

        Matrix3 rotMat = Matrix3::MakeRotateZ(shapes[i].angle);
        Vector2 topLeftDir = rotMat.TransformVector(Vector2(-halfWidth, halfHeight));
        Vector2 topRightDir = rotMat.TransformVector(Vector2(halfWidth, halfHeight));
        Vector2 botLeftDir = rotMat.TransformVector(Vector2(-halfWidth, -halfHeight));
        Vector2 botRightDir = rotMat.TransformVector(Vector2(halfWidth, -halfHeight));

        Vector2 topLeft = shapes[i].center + topLeftDir;
        Vector2 topRight = shapes[i].center + topRightDir;
        Vector2 bottomLeft = shapes[i].center + botLeftDir;
        Vector2 bottomRight = shapes[i].center + botRightDir;

        lineSegments.emplace_back(topLeft, topRight);
        lineSegments.emplace_back(topRight, bottomRight);
        lineSegments.emplace_back(bottomRight, bottomLeft);
        lineSegments.emplace_back(bottomLeft, topLeft);
    }
    UILines::GenerateMesh(lineSegments, mesh, Math::Max(GetUIScale() * 0.5f, 2.0f));
    #else
    // Each rectangle consists of eight vertices.
    // This is because we need to double up each vertex since we're rendering with Lines approach.
    size_t vertexCount = shapes.size() * 8;
    float* positions = new float[vertexCount * 3];
    for(int i = 0; i < shapes.size(); ++i)
    {
        float halfWidth = shapes[i].size.x * 0.5f;
        float halfHeight = shapes[i].size.y * 0.5f;

        Matrix3 rotMat = Matrix3::MakeRotateZ(shapes[i].angle);
        Vector2 topLeftDir = rotMat.TransformVector(Vector2(-halfWidth, halfHeight));
        Vector2 topRightDir = rotMat.TransformVector(Vector2(halfWidth, halfHeight));
        Vector2 botLeftDir = rotMat.TransformVector(Vector2(-halfWidth, -halfHeight));
        Vector2 botRightDir = rotMat.TransformVector(Vector2(halfWidth, -halfHeight));

        Vector2 topLeft = shapes[i].center + topLeftDir;
        Vector2 topRight = shapes[i].center + topRightDir;
        Vector2 bottomLeft = shapes[i].center + botLeftDir;
        Vector2 bottomRight = shapes[i].center + botRightDir;

        // Left Side
        positions[i * 24 + 0] = topLeft.x;
        positions[i * 24 + 1] = topLeft.y;
        positions[i * 24 + 2] = 0.0f;
        positions[i * 24 + 3] = bottomLeft.x;
        positions[i * 24 + 4] = bottomLeft.y;
        positions[i * 24 + 5] = 0.0f;

        // Bottom Side
        positions[i * 24 + 6] = bottomLeft.x;
        positions[i * 24 + 7] = bottomLeft.y;
        positions[i * 24 + 8] = 0.0f;
        positions[i * 24 + 9] = bottomRight.x;
        positions[i * 24 + 10] = bottomRight.y;
        positions[i * 24 + 11] = 0.0f;

        // Right Side
        positions[i * 24 + 12] = bottomRight.x;
        positions[i * 24 + 13] = bottomRight.y;
        positions[i * 24 + 14] = 0.0f;
        positions[i * 24 + 15] = topRight.x;
        positions[i * 24 + 16] = topRight.y;
        positions[i * 24 + 17] = 0.0f;

        // Top Side
        positions[i * 24 + 18] = topRight.x;
        positions[i * 24 + 19] = topRight.y;
        positions[i * 24 + 20] = 0.0f;
        positions[i * 24 + 21] = topLeft.x;
        positions[i * 24 + 22] = topLeft.y;
        positions[i * 24 + 23] = 0.0f;
    }

    // Create mesh definition.
    MeshDefinition meshDefinition(MeshUsage::Static, vertexCount);
    meshDefinition.SetVertexLayout(VertexLayout::Packed);
    meshDefinition.AddVertexData(VertexAttribute::Position, positions);

    // Create submesh from definition.
    Submesh* submesh = mesh->AddSubmesh(meshDefinition);

    // Render it in "lines" mode, since this is a set of lines!
    submesh->SetRenderMode(RenderMode::Lines);
    #endif
}

} // namespace GK3
