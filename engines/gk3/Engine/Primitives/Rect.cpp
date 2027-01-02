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

#include "gk3/Engine/Primitives/Rect.h"

#include "gk3/Engine/Math/MathUtil.h"

#include "common/util.h"

namespace GK3 {

Rect::Rect(float x_, float y_) : x(x_), y(y_) {
}

Rect::Rect(float x_, float y_, float width_, float height_) : x(x_),
															  y(y_),
															  width(width_),
															  height(height_) {
	// Protect against negative width/heights being passed in.
	// A negative width means that the x point passed in is actually the max corner.
	// Do some math so that it is actually the minimum corner.
	if (this->width < 0.0f) {
		this->x += this->width;
		this->width = -this->width;
	}

	// Same here - negative height means y point is actually the max.
	// Do some math to adjust it to the minimum corner.
	if (this->height < 0.0f) {
		this->y += this->height;
		this->height = -this->height;
	}
}

Rect::Rect(const Math::Vector2d &p0, const Math::Vector2d &p1) {
	// Make sure p0 has min and p1 has max.
	float minX = p0.getX();
	float minY = p0.getY();
	float maxX = p1.getX();
	float maxY = p1.getY();
	if (minX > maxX) {
		SWAP(minX, maxX);
	}
	if (minY > maxY) {
		SWAP(minY, maxY);
	}

	// Assign values.
	x = minX;
	y = minY;
	width = maxX - minX;
	height = maxY - minY;
}

bool Rect::operator==(const Rect &other) const {
	return MathUtil::AreEqual(x, other.x) && MathUtil::AreEqual(y, other.y) && MathUtil::AreEqual(width, other.width) && MathUtil::AreEqual(height, other.height);
}

bool Rect::operator!=(const Rect &other) const {
	return !(*this == other);
}

void Rect::Contain(const Rect &other) {
	// Figure out new max based on two max points.
	Math::Vector2d max = GetMax();
	Math::Vector2d otherMax = other.GetMax();
	float biggestMaxX = MAX(max.getX(), otherMax.getX());
	float biggestMaxY = MAX(max.getY(), otherMax.getY());

	// Expand mins.
	x = MIN(other.x, x);
	y = MIN(other.y, y);

	// Calculate new width/height.
	width = biggestMaxX - x;
	height = biggestMaxY - y;
}

bool Rect::Contains(const Math::Vector2d &point) const {
	// If x/y of vector are less than rect's x/y, vector is not contained.
	if (point.getX() < x) {
		return false;
	}
	if (point.getY() < y) {
		return false;
	}

	// If x/y of vector are greater than rect's w/h, vector is not contained.
	if (point.getX() > x + width) {
		return false;
	}
	if (point.getY() > y + height) {
		return false;
	}

	// If x/y of vector are both greater than rect's x/y and less than w/h, it is contained!
	return true;
}

Math::Vector2d Rect::GetPoint(const Math::Vector2d &normalizedPoint) const {
	return Math::Vector2d(x + (width * normalizedPoint.getX()), y + (height * normalizedPoint.getY()));
}

} // namespace GK3
