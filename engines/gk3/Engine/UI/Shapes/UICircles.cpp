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

#include "gk3/Engine/UI/Shapes/UICircles.h"

#include "gk3/Engine/Rendering/Mesh.h"
#include "gk3/Engine/UI/Shapes/UILines.h"

namespace GK3 {

TYPEINFO_INIT(UICircles, UIShapes<Circle>, 17)
{

}

UICircles::UICircles(Actor* owner) : UIShapes(owner)
{

}

void UICircles::Add(const Vector2& center, float radius)
{
    Circle circle(center, radius);
    UIShapes<Circle>::Add(circle);
}

void UICircles::GenerateMesh(const std::vector<Circle>& shapes, Mesh* mesh)
{
    // The circle's vertices are procedurally generated.
    // Smaller angle interval makes the circle smoother (at the cost of more vertices).
    const float kAngleInterval = 0.1f;
    const size_t kPointsPerCircle = Math::k2Pi / kAngleInterval;

    #if defined(NEW_SHAPE_RENDERING)
    std::vector<LineSegment> lineSegments;
    for(int i = 0; i < shapes.size(); ++i)
    {
        Vector3 startPoint(shapes[i].center.x, shapes[i].center.y + shapes[i].radius);
        Vector3 prevPoint = startPoint;
        for(int j = 1; j < kPointsPerCircle; ++j)
        {
            float angle = j * kAngleInterval;

            Vector3 point(shapes[i].center.x + shapes[i].radius * Math::Sin(angle),
                          shapes[i].center.y + shapes[i].radius * Math::Cos(angle));

            lineSegments.emplace_back(prevPoint, point);
            prevPoint = point;
        }
        lineSegments.emplace_back(prevPoint, startPoint);
    }
    UILines::GenerateMesh(lineSegments, mesh, Math::Max(GetUIScale() * 0.5f, 2.0f));
    #else
    // Generate positions for each vertex.
    size_t vertexCount = shapes.size() * kPointsPerCircle;
    float* positions = new float[vertexCount * 3];
    for(int i = 0; i < shapes.size(); ++i)
    {
        for(int j = 0; j < kPointsPerCircle; ++j)
        {
            float angle = j * kAngleInterval;
            positions[(i * kPointsPerCircle) + (j * 3) + 0] = shapes[i].center.x + shapes[i].radius * Math::Sin(angle);
            positions[(i * kPointsPerCircle) + (j * 3) + 1] = shapes[i].center.y + shapes[i].radius * Math::Cos(angle);
            positions[(i * kPointsPerCircle) + (j * 3) + 2] = 0.0f;
        }
    }

    // Create mesh definition.
    MeshDefinition meshDefinition(MeshUsage::Static, vertexCount);
    meshDefinition.SetVertexLayout(VertexLayout::Packed);
    meshDefinition.AddVertexData(VertexAttribute::Position, positions);

    // Create submesh from definition.
    Submesh* submesh = mesh->AddSubmesh(meshDefinition);

    // A circle is actually rendered as a bunch of small lines, with the last line connecting to the first one.
    submesh->SetRenderMode(RenderMode::LineLoop);
    #endif
}

} // namespace GK3
