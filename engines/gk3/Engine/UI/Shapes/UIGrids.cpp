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

#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Rendering/Mesh.h"
#include "gk3/Engine/UI/Shapes/UILines.h"

namespace GK3 {

TYPEINFO_INIT(UIGrids, UIShapes<UIGrid>, 19) {
}

UIGrids::UIGrids(Actor *owner) : UIShapes<UIGrid>(owner) {
}

void UIGrids::Add(const Math::Vector2d &center, const Math::Vector2d &size, float angle, int divisions, bool drawBorder) {
	UIGrid grid;
	grid.center = center;
	grid.size = size;
	grid.angle = angle;
	grid.divisions = divisions;
	grid.drawBorder = drawBorder;
	UIShapes<UIGrid>::Add(grid);
}

void UIGrids::GenerateMesh(const Common::Array<UIGrid> &shapes, Mesh *mesh) {
	Common::Array<Math::Line3d> lineSegments;
	for (auto &grid : shapes) {
		float halfWidth = grid.size.getX() * 0.5f;
		float halfHeight = grid.size.getY() * 0.5f;

		const Math::Angle rotAngle = Math::Angle::fromRadians(grid.angle);
		Math::Vector2d topLeftDir(-halfWidth, halfHeight);
		topLeftDir.rotateAround(Math::Vector2d(), rotAngle);
		Math::Vector2d topRightDir(halfWidth, halfHeight);
		topRightDir.rotateAround(Math::Vector2d(), rotAngle);
		Math::Vector2d botLeftDir(-halfWidth, -halfHeight);
		botLeftDir.rotateAround(Math::Vector2d(), rotAngle);
		Math::Vector2d botRightDir(halfWidth, -halfHeight);
		botRightDir.rotateAround(Math::Vector2d(), rotAngle);

		Math::Vector2d topLeft = grid.center + topLeftDir;
		Math::Vector2d topRight = grid.center + topRightDir;
		Math::Vector2d bottomLeft = grid.center + botLeftDir;
		Math::Vector2d bottomRight = grid.center + botRightDir;

		if (grid.drawBorder) {
			lineSegments.emplace_back(topLeft.toVector3d(), bottomLeft.toVector3d());
			lineSegments.emplace_back(bottomLeft.toVector3d(), bottomRight.toVector3d());
			lineSegments.emplace_back(bottomRight.toVector3d(), topRight.toVector3d());
			lineSegments.emplace_back(topRight.toVector3d(), topLeft.toVector3d());
		}

		if (grid.divisions > 1) {
			Math::Vector2d tlToTr = MathUtil::Normalized(topRight - topLeft);
			Math::Vector2d tlToBl = MathUtil::Normalized(bottomLeft - topLeft);
			float intervalX = grid.size.getX() / grid.divisions;
			float intervalY = grid.size.getY() / grid.divisions;

			Math::Vector2d currentTop = topLeft;
			Math::Vector2d currentBot = bottomLeft;
			Math::Vector2d currentLeft = topLeft;
			Math::Vector2d currentRight = topRight;
			for (int i = 1; i < grid.divisions; ++i) {
				// Increment current values to next grid line spots.
				currentTop += (tlToTr * intervalX);
				currentBot += (tlToTr * intervalX);
				currentLeft += (tlToBl * intervalY);
				currentRight += (tlToBl * intervalY);

				// Vertical line.
				lineSegments.emplace_back(currentTop.toVector3d(), currentBot.toVector3d());

				// Horizontal line.
				lineSegments.emplace_back(currentLeft.toVector3d(), currentRight.toVector3d());
			}
		}
	}
	UILines::GenerateMesh(lineSegments, mesh, MAX(GetUIScale() * 0.5f, 2.0f));
}

} // namespace GK3
