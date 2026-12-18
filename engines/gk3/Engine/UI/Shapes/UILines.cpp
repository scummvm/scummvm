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

#include "gk3/Engine/UI/Shapes/UILines.h"

#include "gk3/Engine/ObjectModel/Actor.h"
#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Rendering/Mesh.h"

namespace GK3 {

TYPEINFO_INIT(UILines, UIShapes<Math::Line3d>, 22) {
}

/*static*/ void UILines::GenerateMesh(const Common::Array<Math::Line3d> &shapes, Mesh *mesh, float scale) {
	// Each line segment requires 4 vertices and six indices representing 2 triangles.
	// Line segments aren't necessarily connected to one another, so we can't use triangle strips.
	Math::Vector3d *positions = new Math::Vector3d[shapes.size() * 4];
	uint16_t *indexes = new uint16_t[shapes.size() * 6];

	// When a line scales, the scale is applied to both the left and right sides equally.
	// So when calculating vertex positions, we use half the scale on each side of the line.
	float halfScale = scale * 0.5f;

	// Generate vertex positions and indices for each line segment.
	for (int i = 0; i < static_cast<int>(shapes.size()); ++i) {
		// The segment's start and end points represent the line, but it has no width!
		// To calculate width, we need to know the perpendicular direction to the line.
		// Fortunately, in 2D, this is easily done by swapping x/y and negating one of the components.
		Math::Vector3d lineSegmentDir = MathUtil::Normalized(shapes[i].end() - shapes[i].begin());
		Math::Vector2d lineSegmentPerpDir(lineSegmentDir.y(), -lineSegmentDir.x());
		MathUtil::Normalize(lineSegmentPerpDir);
		const Math::Vector2d lineSegmentDir2d = MathUtil::ToVector2(lineSegmentDir);

		// Calculate the 4 points of the line segment's quad mesh.
		Math::Vector2d p1 = MathUtil::ToVector2(shapes[i].begin()) + lineSegmentPerpDir * halfScale;
		Math::Vector2d p2 = MathUtil::ToVector2(shapes[i].begin()) - lineSegmentPerpDir * halfScale;
		Math::Vector2d p3 = MathUtil::ToVector2(shapes[i].end()) + lineSegmentPerpDir * halfScale;
		Math::Vector2d p4 = MathUtil::ToVector2(shapes[i].end()) - lineSegmentPerpDir * halfScale;

		// We can also apply half scale in the direction of the line segment on both ends.
		// This has the effect of "capping" the line segment, applying the scale to the end points too.
		// This looks particularly good if the line segments form a square/rectangle or other shape.
		p1 -= lineSegmentDir2d * halfScale;
		p2 -= lineSegmentDir2d * halfScale;
		p3 += lineSegmentDir2d * halfScale;
		p4 += lineSegmentDir2d * halfScale;

		// Pack the positions.
		positions[i * 4 + 0] = p1.toVector3d();
		positions[i * 4 + 1] = p2.toVector3d();
		positions[i * 4 + 2] = p3.toVector3d();
		positions[i * 4 + 3] = p4.toVector3d();

		// Pack the indices.
		indexes[i * 6 + 0] = i * 4 + 0;
		indexes[i * 6 + 1] = i * 4 + 1;
		indexes[i * 6 + 2] = i * 4 + 2;
		indexes[i * 6 + 3] = i * 4 + 1;
		indexes[i * 6 + 4] = i * 4 + 2;
		indexes[i * 6 + 5] = i * 4 + 3;
	}

	// Create mesh definition.
	MeshDefinition meshDefinition(MeshUsage::Static, shapes.size() * 4);
	meshDefinition.SetVertexLayout(VertexLayout::Packed);
	meshDefinition.AddVertexData(VertexAttribute::Position, positions);
	meshDefinition.SetIndexData(shapes.size() * 6, indexes);

	// Create submesh from definition.
	Submesh *submesh = mesh->AddSubmesh(meshDefinition);

	// Render it in "lines" mode, since this is a set of lines!
	submesh->SetRenderMode(RenderMode::Triangles);
}

UILines::UILines(Actor *owner) : UIShapes<Math::Line3d>(owner) {
}

void UILines::Add(const Math::Vector2d &startPoint, const Math::Vector2d &endPoint) {
	UIShapes<Math::Line3d>::Add(Math::Line3d(startPoint.toVector3d(), endPoint.toVector3d()));
}

void UILines::Set(size_t index, const Math::Vector2d &startPoint, const Math::Vector2d &endPoint) {
	UIShapes<Math::Line3d>::Set(index, Math::Line3d(startPoint.toVector3d(), endPoint.toVector3d()));
}

void UILines::GenerateMesh(const Common::Array<Math::Line3d> &shapes, Mesh *mesh) {
	GenerateMesh(shapes, mesh, MAX(GetUIScale() * 0.5f, 2.0f));
}

} // namespace GK3
