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

#include "gk3/Engine/UI/Shapes/UIHexagrams.h"

#include "gk3/Engine/Rendering/Mesh.h"
#include "gk3/Engine/UI/Shapes/UILines.h"

namespace GK3 {

TYPEINFO_INIT(UIHexagrams, UIShapes<UIHexagram>, 34)
{

}

UIHexagrams::UIHexagrams(Actor* owner) : UIShapes<UIHexagram>(owner)
{

}

void UIHexagrams::Add(const Vector2& center, float radius, float angle)
{
    UIHexagram hexagram;
    hexagram.center = center;
    hexagram.radius = radius;
    hexagram.angle = angle;
    UIShapes<UIHexagram>::Add(hexagram);
}

void UIHexagrams::GenerateMesh(const std::vector<UIHexagram>& shapes, Mesh* mesh)
{
    #if defined(NEW_SHAPE_RENDERING)
    std::vector<LineSegment> lineSegments;
    for(int i = 0; i < shapes.size(); ++i)
    {
        Matrix3 rotMat = Matrix3::MakeRotateZ(shapes[i].angle);
        const float kAngleInterval = Math::k2Pi / 6;
        Vector2 points[6];
        for(int j = 0; j < 6; ++j)
        {
            float angle = j * kAngleInterval;

            points[j].x = shapes[i].radius * Math::Sin(angle);
            points[j].y = shapes[i].radius * Math::Cos(angle);
            points[j] = rotMat.TransformVector(points[j]);
            points[j] += shapes[i].center;
        }

        // Triangle 1, side 1.
        lineSegments.emplace_back(points[0], points[2]);

        // Triangle 1, side 2.
        lineSegments.emplace_back(points[2], points[4]);

        // Triangle 1, side 3.
        lineSegments.emplace_back(points[4], points[0]);

        // Triangle 2, side 1.
        lineSegments.emplace_back(points[1], points[3]);

        // Triangle 2, side 2.
        lineSegments.emplace_back(points[3], points[5]);

        // Triangle 2, side 3.
        lineSegments.emplace_back(points[5], points[1]);
    }
    UILines::GenerateMesh(lineSegments, mesh, Math::Max(GetUIScale() * 0.5f, 2.0f));
    #else
    // Each hexagram consists of 12 vertices.
    // This is because we need to double up each vertex since we're rendering with Lines approach.
    size_t vertexCount = shapes.size() * 12;
    float* positions = new float[vertexCount * 3];
    for(int i = 0; i < shapes.size(); ++i)
    {
        Matrix3 rotMat = Matrix3::MakeRotateZ(shapes[i].angle);
        const float kAngleInterval = Math::k2Pi / 6;
        Vector2 points[6];
        for(int j = 0; j < 6; ++j)
        {
            float angle = j * kAngleInterval;

            points[j].x = shapes[i].radius * Math::Sin(angle);
            points[j].y = shapes[i].radius * Math::Cos(angle);
            points[j] = rotMat.TransformVector(points[j]);
            points[j] += shapes[i].center;
        }

        // Triangle 1, side 1.
        positions[i * 36 + 0] = points[0].x;
        positions[i * 36 + 1] = points[0].y;
        positions[i * 36 + 2] = 0.0f;
        positions[i * 36 + 3] = points[2].x;
        positions[i * 36 + 4] = points[2].y;
        positions[i * 36 + 5] = 0.0f;

        // Triangle 1, side 2.
        positions[i * 36 + 6] = points[2].x;
        positions[i * 36 + 7] = points[2].y;
        positions[i * 36 + 8] = 0.0f;
        positions[i * 36 + 9] = points[4].x;
        positions[i * 36 + 10] = points[4].y;
        positions[i * 36 + 11] = 0.0f;

        // Triangle 1, side 3.
        positions[i * 36 + 12] = points[4].x;
        positions[i * 36 + 13] = points[4].y;
        positions[i * 36 + 14] = 0.0f;
        positions[i * 36 + 15] = points[0].x;
        positions[i * 36 + 16] = points[0].y;
        positions[i * 36 + 17] = 0.0f;

        // Triangle 2, side 1.
        positions[i * 36 + 18] = points[1].x;
        positions[i * 36 + 19] = points[1].y;
        positions[i * 36 + 20] = 0.0f;
        positions[i * 36 + 21] = points[3].x;
        positions[i * 36 + 22] = points[3].y;
        positions[i * 36 + 23] = 0.0f;

        // Triangle 2, side 2.
        positions[i * 36 + 24] = points[3].x;
        positions[i * 36 + 25] = points[3].y;
        positions[i * 36 + 26] = 0.0f;
        positions[i * 36 + 27] = points[5].x;
        positions[i * 36 + 28] = points[5].y;
        positions[i * 36 + 29] = 0.0f;

        // Triangle 2, side 3.
        positions[i * 36 + 30] = points[5].x;
        positions[i * 36 + 31] = points[5].y;
        positions[i * 36 + 32] = 0.0f;
        positions[i * 36 + 33] = points[1].x;
        positions[i * 36 + 34] = points[1].y;
        positions[i * 36 + 35] = 0.0f;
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
