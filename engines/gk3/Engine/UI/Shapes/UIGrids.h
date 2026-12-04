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

// A UI widget that allows you to render an arbitrary set of grids.
//
#ifndef GK3_ENGINE_UI_SHAPES_UIGRIDS_H
#define GK3_ENGINE_UI_SHAPES_UIGRIDS_H

#include "gk3/Engine/UI/Shapes/UIShapes.h"
#include "math/vector2d.h"

namespace GK3 {

struct UIGrid {
	Math::Vector2d center;
	Math::Vector2d size;
	float angle = 0.0f;

	int divisions = 8;

	bool drawBorder = true;
};

class UIGrids : public UIShapes<UIGrid> {
	TYPEINFO_SUB(UIGrids, UIShapes<UIGrid>);

public:
	UIGrids(Actor *owner);

	void Add(const Math::Vector2d &center, const Math::Vector2d &size, float angle, int divisions, bool drawBorder = true);

protected:
	void GenerateMesh(const Common::Array<UIGrid> &shapes, Mesh *mesh) override;

private:
};

} // namespace GK3

#endif
