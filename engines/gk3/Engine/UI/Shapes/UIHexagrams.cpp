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

#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Rendering/Mesh.h"
#include "gk3/Engine/UI/Shapes/UILines.h"

namespace GK3 {

TYPEINFO_INIT(UIHexagrams, UIShapes<UIHexagram>, 34) {
}

UIHexagrams::UIHexagrams(Actor *owner) : UIShapes<UIHexagram>(owner) {
}

void UIHexagrams::Add(const Math::Vector2d &center, float radius, float angle) {
	UIHexagram hexagram;
	hexagram.center = center;
	hexagram.radius = radius;
	hexagram.angle = angle;
	UIShapes<UIHexagram>::Add(hexagram);
}

void UIHexagrams::GenerateMesh(const Common::Array<UIHexagram> &shapes, Mesh *mesh) {
	Common::Array<Math::Line3d> lineSegments;
	for (int i = 0; i < static_cast<int>(shapes.size()); ++i) {
		const Math::Angle rotAngle = Math::Angle::fromRadians(shapes[i].angle);
		const float kAngleInterval = MathUtil::k2Pi / 6;
		Math::Vector2d points[6];
		for (int j = 0; j < 6; ++j) {
			float angle = j * kAngleInterval;

			points[j] = Math::Vector2d(shapes[i].radius * sinf(angle), shapes[i].radius * cosf(angle));
			points[j].rotateAround(Math::Vector2d(), rotAngle);
			points[j] += shapes[i].center;
		}

		// Triangle 1, side 1.
		lineSegments.emplace_back(points[0].toVector3d(), points[2].toVector3d());

		// Triangle 1, side 2.
		lineSegments.emplace_back(points[2].toVector3d(), points[4].toVector3d());

		// Triangle 1, side 3.
		lineSegments.emplace_back(points[4].toVector3d(), points[0].toVector3d());

		// Triangle 2, side 1.
		lineSegments.emplace_back(points[1].toVector3d(), points[3].toVector3d());

		// Triangle 2, side 2.
		lineSegments.emplace_back(points[3].toVector3d(), points[5].toVector3d());

		// Triangle 2, side 3.
		lineSegments.emplace_back(points[5].toVector3d(), points[1].toVector3d());
	}
	UILines::GenerateMesh(lineSegments, mesh, MAX(GetUIScale() * 0.5f, 2.0f));
}

} // namespace GK3
