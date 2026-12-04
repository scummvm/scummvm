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

#include "math/vector2d.h"

namespace GK3 {

class Rect {
public:
	Rect() = default;
	Rect(float x, float y);
	Rect(float x, float y, float width, float height);
	Rect(const Math::Vector2d &p0, const Math::Vector2d &p1);

	bool operator==(const Rect &other) const;
	bool operator!=(const Rect &other) const;

	Math::Vector2d GetMin() const { return Math::Vector2d(x, y); }
	Math::Vector2d GetMax() const { return Math::Vector2d(x + width, y + height); }
	Math::Vector2d GetCenter() const { return Math::Vector2d(x + (width * 0.5f), y + (height * 0.5f)); }

	Math::Vector2d GetSize() const { return Math::Vector2d(width, height); }

	void Contain(const Rect &other);
	bool Contains(const Math::Vector2d &point) const;

	Math::Vector2d GetPoint(const Math::Vector2d &normalizedPoint) const;

	// Coordinate of the minimum corner of the rect.
	float x = 0.0f;
	float y = 0.0f;

	// Width and height; add to x/y to get max point.
	float width = 0.0f;
	float height = 0.0f;
};

} // namespace GK3

#endif
