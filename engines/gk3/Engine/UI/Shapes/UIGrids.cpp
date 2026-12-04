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

#include "gk3/Engine/UI/Shapes/UIGrids.h"

#include "Matrix3.h"
#include "gk3/Engine/Rendering/Mesh.h"
#include "gk3/Engine/UI/Shapes/UILines.h"

namespace GK3 {

TYPEINFO_INIT(UIGrids, UIShapes<UIGrid>, 19)
{

}

UIGrids::UIGrids(Actor* owner) : UIShapes<UIGrid>(owner)
{

}

void UIGrids::Add(const Vector2& center, const Vector2& size, float angle, int divisions, bool drawBorder)
{
    UIGrid grid;
    grid.center = center;
    grid.size = size;
    grid.angle = angle;
    grid.divisions = divisions;
    grid.drawBorder = drawBorder;
    UIShapes<UIGrid>::Add(grid);
}

void UIGrids::GenerateMesh(const std::vector<UIGrid>& shapes, Mesh* mesh)
{
    #if defined(NEW_SHAPE_RENDERING)
    std::vector<LineSegment> lineSegments;
    for(auto& grid : shapes)
    {
        float halfWidth = grid.size.x * 0.5f;
        float halfHeight = grid.size.y * 0.5f;

        Matrix3 rotMat = Matrix3::MakeRotateZ(grid.angle);
        Vector2 topLeftDir = rotMat.TransformVector(Vector2(-halfWidth, halfHeight));
        Vector2 topRightDir = rotMat.TransformVector(Vector2(halfWidth, halfHeight));
        Vector2 botLeftDir = rotMat.TransformVector(Vector2(-halfWidth, -halfHeight));
        Vector2 botRightDir = rotMat.TransformVector(Vector2(halfWidth, -halfHeight));

        Vector2 topLeft = grid.center + topLeftDir;
        Vector2 topRight = grid.center + topRightDir;
        Vector2 bottomLeft = grid.center + botLeftDir;
        Vector2 bottomRight = grid.center + botRightDir;

        if(grid.drawBorder)
        {
            lineSegments.emplace_back(topLeft, bottomLeft);
            lineSegments.emplace_back(bottomLeft, bottomRight);
            lineSegments.emplace_back(bottomRight, topRight);
            lineSegments.emplace_back(topRight, topLeft);
        }

        if(grid.divisions > 1)
        {
            Vector2 tlToTr = Vector2::Normalize(topRight - topLeft);
            Vector2 tlToBl = Vector2::Normalize(bottomLeft - topLeft);
            float intervalX = grid.size.x / grid.divisions;
            float intervalY = grid.size.y / grid.divisions;

            Vector2 currentTop = topLeft;
            Vector2 currentBot = bottomLeft;
            Vector2 currentLeft = topLeft;
            Vector2 currentRight = topRight;
            for(int i = 1; i < grid.divisions; ++i)
            {
                // Increment current values to next grid line spots.
                currentTop += (tlToTr * intervalX);
                currentBot += (tlToTr * intervalX);
                currentLeft += (tlToBl * intervalY);
                currentRight += (tlToBl * intervalY);

                // Vertical line.
                lineSegments.emplace_back(currentTop, currentBot);

                // Horizontal line.
                lineSegments.emplace_back(currentLeft, currentRight);
            }
        }
    }
    UILines::GenerateMesh(lineSegments, mesh, Math::Max(GetUIScale() * 0.5f, 2.0f));
    #else
    // Calculating then number of vertices is a bit more involved - it depends on grid divisions and other options.
    size_t vertexCount = 0;
    for(auto& grid : shapes)
    {
        // A 1x1 grid needs no lines...
        // Each size of grid after that requires 2 more lines to be added (vertical and horizontal).
        // 2x2 = 2 lines, 4 verts
        // 3x3 = 4 lines, 8 verts
        // And so on...

        // We need two lines per division, and 2 vertices per line.
        vertexCount += (grid.divisions - 1) * 2 * 2;

        // If we're drawing the border, we need 8 vertices (4 lines with 2 vertices each).
        if(grid.drawBorder)
        {
            vertexCount += 8;
        }
    }

    // Generate the grid vertex positions.
    size_t posOffset = 0;
    float* positions = new float[vertexCount * 3];
    for(auto& grid : shapes)
    {
        float halfWidth = grid.size.x * 0.5f;
        float halfHeight = grid.size.y * 0.5f;

        Matrix3 rotMat = Matrix3::MakeRotateZ(grid.angle);
        Vector2 topLeftDir = rotMat.TransformVector(Vector2(-halfWidth, halfHeight));
        Vector2 topRightDir = rotMat.TransformVector(Vector2(halfWidth, halfHeight));
        Vector2 botLeftDir = rotMat.TransformVector(Vector2(-halfWidth, -halfHeight));
        Vector2 botRightDir = rotMat.TransformVector(Vector2(halfWidth, -halfHeight));

        Vector2 topLeft = grid.center + topLeftDir;
        Vector2 topRight = grid.center + topRightDir;
        Vector2 bottomLeft = grid.center + botLeftDir;
        Vector2 bottomRight = grid.center + botRightDir;

        if(grid.drawBorder)
        {
            // Left Side
            positions[posOffset + 0] = topLeft.x;
            positions[posOffset + 1] = topLeft.y;
            positions[posOffset + 2] = 0.0f;
            positions[posOffset + 3] = bottomLeft.x;
            positions[posOffset + 4] = bottomLeft.y;
            positions[posOffset + 5] = 0.0f;

            // Bottom Side
            positions[posOffset + 6] = bottomLeft.x;
            positions[posOffset + 7] = bottomLeft.y;
            positions[posOffset + 8] = 0.0f;
            positions[posOffset + 9] = bottomRight.x;
            positions[posOffset + 10] = bottomRight.y;
            positions[posOffset + 11] = 0.0f;

            // Right Side
            positions[posOffset + 12] = bottomRight.x;
            positions[posOffset + 13] = bottomRight.y;
            positions[posOffset + 14] = 0.0f;
            positions[posOffset + 15] = topRight.x;
            positions[posOffset + 16] = topRight.y;
            positions[posOffset + 17] = 0.0f;

            // Top Side
            positions[posOffset + 18] = topRight.x;
            positions[posOffset + 19] = topRight.y;
            positions[posOffset + 20] = 0.0f;
            positions[posOffset + 21] = topLeft.x;
            positions[posOffset + 22] = topLeft.y;
            positions[posOffset + 23] = 0.0f;
            posOffset += 24;
        }

        if(grid.divisions > 1)
        {
            Vector2 tlToTr = Vector2::Normalize(topRight - topLeft);
            Vector2 tlToBl = Vector2::Normalize(bottomLeft - topLeft);
            float intervalX = grid.size.x / grid.divisions;
            float intervalY = grid.size.y / grid.divisions;

            Vector2 currentTop = topLeft;
            Vector2 currentBot = bottomLeft;
            Vector2 currentLeft = topLeft;
            Vector2 currentRight = topRight;
            for(int i = 1; i < grid.divisions; ++i)
            {
                // Increment current values to next grid line spots.
                currentTop += (tlToTr * intervalX);
                currentBot += (tlToTr * intervalX);
                currentLeft += (tlToBl * intervalY);
                currentRight += (tlToBl * intervalY);

                // Vertical line.
                positions[posOffset + 0] = currentTop.x;
                positions[posOffset + 1] = currentTop.y;
                positions[posOffset + 2] = 0.0f;

                positions[posOffset + 3] = currentBot.x;
                positions[posOffset + 4] = currentBot.y;
                positions[posOffset + 5] = 0.0f;

                // Horizontal line.
                positions[posOffset + 6] = currentLeft.x;
                positions[posOffset + 7] = currentLeft.y;
                positions[posOffset + 8] = 0.0f;

                positions[posOffset + 9] = currentRight.x;
                positions[posOffset + 10] = currentRight.y;
                positions[posOffset + 11] = 0.0f;

                // Increment offset.
                posOffset += 12;
            }
        }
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
