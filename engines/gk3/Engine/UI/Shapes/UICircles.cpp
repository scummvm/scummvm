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

#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Rendering/Mesh.h"
#include "gk3/Engine/UI/Shapes/UILines.h"

namespace GK3 {

TYPEINFO_INIT(UICircles, UIShapes<Circle>, 17) {
}

UICircles::UICircles(Actor *owner) : UIShapes(owner) {
}

void UICircles::Add(const Math::Vector2d &center, float radius) {
	Circle circle(center, radius);
	UIShapes<Circle>::Add(circle);
}

void UICircles::GenerateMesh(const Common::Array<Circle> &shapes, Mesh *mesh) {
	// The circle's vertices are procedurally generated.
	// Smaller angle interval makes the circle smoother (at the cost of more vertices).
	const float kAngleInterval = 0.1f;
	const size_t kPointsPerCircle = MathUtil::k2Pi / kAngleInterval;

	Common::Array<Math::Line3d> lineSegments;
	for (int i = 0; i < static_cast<int>(shapes.size()); ++i) {
		Math::Vector3d startPoint(shapes[i].center.getX(), shapes[i].center.getY() + shapes[i].radius, 0.0f);
		Math::Vector3d prevPoint = startPoint;
		for (int j = 1; j < static_cast<int>(kPointsPerCircle); ++j) {
			float angle = j * kAngleInterval;

			Math::Vector3d point(shapes[i].center.getX() + shapes[i].radius * sinf(angle),
								 shapes[i].center.getY() + shapes[i].radius * cosf(angle), 0.0f);

			lineSegments.emplace_back(prevPoint, point);
			prevPoint = point;
		}
		lineSegments.emplace_back(prevPoint, startPoint);
	}
	UILines::GenerateMesh(lineSegments, mesh, MAX(GetUIScale() * 0.5f, 2.0f));
}

} // namespace GK3
