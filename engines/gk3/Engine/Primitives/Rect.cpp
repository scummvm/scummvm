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

namespace GK3 {

Rect::Rect(float x, float y) : x(x), y(y)
{

}

Rect::Rect(float x, float y, float width, float height) :
    x(x),
    y(y),
    width(width),
    height(height)
{
    // Protect against negative width/heights being passed in.
    // A negative width means that the x point passed in is actually the max corner.
    // Do some math so that it is actually the minimum corner.
    if(this->width < 0.0f)
    {
        this->x += this->width;
        this->width = -this->width;
    }

    // Same here - negative height means y point is actually the max.
    // Do some math to adjust it to the minimum corner.
    if(this->height < 0.0f)
    {
        this->y += this->height;
        this->height = -this->height;
    }
}

Rect::Rect(const Vector2& p0, const Vector2& p1)
{
    // Make sure p0 has min and p1 has max.
    Vector2 min = p0;
    Vector2 max = p1;
    if(min.x > max.x)
    {
        std::swap(min.x, max.x);
    }
    if(min.y > max.y)
    {
        std::swap(min.y, max.y);
    }

    // Assign values.
    x = min.x;
    y = min.y;
    width = max.x - min.x;
    height = max.y - min.y;
}

bool Rect::operator==(const Rect& other) const
{
    return Math::AreEqual(x, other.x)
        && Math::AreEqual(y, other.y)
        && Math::AreEqual(width, other.width)
        && Math::AreEqual(height, other.height);
}

bool Rect::operator!=(const Rect& other) const
{
    return !(*this == other);
}

void Rect::Contain(const Rect& other)
{
    // Figure out new max based on two max points.
    Vector2 max = GetMax();
    Vector2 otherMax = other.GetMax();
    float biggestMaxX = Math::Max(max.x, otherMax.x);
    float biggestMaxY = Math::Max(max.y, otherMax.y);

    // Expand mins.
    x = Math::Min(other.x, x);
    y = Math::Min(other.y, y);

    // Calculate new width/height.
    width = biggestMaxX - x;
    height = biggestMaxY - y;
}

bool Rect::Contains(const Vector2& point) const
{
    // If x/y of vector are less than rect's x/y, vector is not contained.
    if(point.x < x) { return false; }
    if(point.y < y) { return false; }

    // If x/y of vector are greater than rect's w/h, vector is not contained.
    if(point.x > x + width) { return false; }
    if(point.y > y + height) { return false; }

    // If x/y of vector are both greater than rect's x/y and less than w/h, it is contained!
    return true;
}

bool Rect::Overlaps(const Rect& other) const
{
    // Calculate maxes - just use x/y values for mins.
    Vector2 max = GetMax();
    Vector2 otherMax = other.GetMax();

    // Check for overlaps on each side.
    // As with an AABB, if no overlap on any side, we're not colliding.
    bool noMinX = x > otherMax.x;
    bool noMaxX = max.x < other.x;
    bool noMinY = y > otherMax.y;
    bool noMaxY = max.y < other.y;
    return !noMinX && !noMaxX && !noMinY && !noMaxY;
}

Vector2 Rect::GetPoint(const Vector2& normalizedPoint) const
{
    return Vector2(x + (width * normalizedPoint.x), y + (height * normalizedPoint.y));
}

Vector2 Rect::GetNormalizedPoint(const Vector2& point) const
{
    float normalizedX = 0.0f;
    if(!Math::IsZero(width))
    {
        normalizedX = (point.x - x) / width;
    }

    float normalizedY = 0.0f;
    if(!Math::IsZero(height))
    {
        normalizedY = (point.y - y) / height;
    }
    return Vector2(normalizedX, normalizedY);
}

std::ostream& operator<<(std::ostream& os, const Rect& r)
{
    os << "(x:" << r.x << ", y:" << r.y << ", width:" << r.width << ", height:" << r.height << ")";
    return os;
}

} // namespace GK3
