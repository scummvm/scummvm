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

// A 2D rectangular area.
//
#ifndef GK3_ENGINE_PRIMITIVES_RECT_H
#define GK3_ENGINE_PRIMITIVES_RECT_H

#include "Vector2.h"

namespace GK3 {

class Rect
{
public:
    Rect() = default;
    Rect(float x, float y);
    Rect(float x, float y, float width, float height);
    Rect(const Vector2& p0, const Vector2& p1);

    bool operator==(const Rect& other) const;
    bool operator!=(const Rect& other) const;

    Vector2 GetMin() const { return Vector2(x, y); }
    Vector2 GetMax() const { return Vector2(x + width, y + height); }
    Vector2 GetCenter() const { return Vector2(x + (width * 0.5f), y + (height * 0.5f)); }

    Vector2 GetSize() const { return Vector2(width, height); }

    void Contain(const Rect& other);
    bool Contains(const Vector2& point) const;
    bool Overlaps(const Rect& other) const;

    Vector2 GetPoint(const Vector2& normalizedPoint) const;
    Vector2 GetNormalizedPoint(const Vector2& point) const;

    // Coordinate of the minimum corner of the rect.
    float x = 0.0f;
    float y = 0.0f;

    // Width and height; add to x/y to get max point.
    float width = 0.0f;
    float height = 0.0f;
};

std::ostream& operator<<(std::ostream& os, const Rect& r);

} // namespace GK3

#endif
