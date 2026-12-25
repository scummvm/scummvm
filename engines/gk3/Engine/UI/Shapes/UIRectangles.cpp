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

#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Rendering/Mesh.h"
#include "gk3/Engine/UI/Shapes/UILines.h"

namespace GK3 {

TYPEINFO_INIT(UIRectangles, UIShapes<UIRectangle>, 25) {
}

UIRectangles::UIRectangles(Actor *owner) : UIShapes<UIRectangle>(owner) {
}

void UIRectangles::Add(const Math::Vector2d &center, const Math::Vector2d &size, float angle) {
	UIRectangle rect;
	rect.center = center;
	rect.size = size;
	rect.angle = angle;
	UIShapes<UIRectangle>::Add(rect);
}

void UIRectangles::GenerateMesh(const Common::Array<UIRectangle> &shapes, Mesh *mesh) {
	// A rectangle is really just 4 line segments, so we can lean on existing line mesh generation code.
	Common::Array<Math::Line3d> lineSegments;
	for (int i = 0; i < static_cast<int>(shapes.size()); ++i) {
		float halfWidth = shapes[i].size.getX() * 0.5f;
		float halfHeight = shapes[i].size.getY() * 0.5f;

		const Math::Angle rotAngle = Math::Angle::fromRadians(shapes[i].angle);
		Math::Vector2d topLeftDir(-halfWidth, halfHeight);
		topLeftDir.rotateAround(Math::Vector2d(), rotAngle);
		Math::Vector2d topRightDir(halfWidth, halfHeight);
		topRightDir.rotateAround(Math::Vector2d(), rotAngle);
		Math::Vector2d botLeftDir(-halfWidth, -halfHeight);
		botLeftDir.rotateAround(Math::Vector2d(), rotAngle);
		Math::Vector2d botRightDir(halfWidth, -halfHeight);
		botRightDir.rotateAround(Math::Vector2d(), rotAngle);

		Math::Vector2d topLeft = shapes[i].center + topLeftDir;
		Math::Vector2d topRight = shapes[i].center + topRightDir;
		Math::Vector2d bottomLeft = shapes[i].center + botLeftDir;
		Math::Vector2d bottomRight = shapes[i].center + botRightDir;

		lineSegments.emplace_back(topLeft.toVector3d(), topRight.toVector3d());
		lineSegments.emplace_back(topRight.toVector3d(), bottomRight.toVector3d());
		lineSegments.emplace_back(bottomRight.toVector3d(), bottomLeft.toVector3d());
		lineSegments.emplace_back(bottomLeft.toVector3d(), topLeft.toVector3d());
	}
	UILines::GenerateMesh(lineSegments, mesh, MAX(GetUIScale() * 0.5f, 2.0f));
}

} // namespace GK3
