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

// A UI widget that allows you to render an arbitrary set of lines.
//
#ifndef GK3_ENGINE_UI_SHAPES_UILINES_H
#define GK3_ENGINE_UI_SHAPES_UILINES_H

#include "gk3/Engine/UI/Shapes/UIShapes.h"

#include "LineSegment.h"

namespace GK3 {

class Vector2;

class UILines : public UIShapes<LineSegment>
{
    TYPEINFO_SUB(UILines, UIShapes<LineSegment>);
public:
    static void GenerateMesh(const std::vector<LineSegment>& shapes, Mesh* mesh, float scale);

    UILines(Actor* owner);

    void Add(const Vector2& startPoint, const Vector2& endPoint);
    void Set(size_t index, const Vector2& startPoint, const Vector2& endPoint);

protected:
    void GenerateMesh(const std::vector<LineSegment>& shapes, Mesh* mesh);

private:
};

} // namespace GK3

#endif
