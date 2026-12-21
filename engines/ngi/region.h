/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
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

#ifndef NGI_REGION_H
#define NGI_REGION_H

#include "common/array.h"

#include "ngi/vector2.h"

namespace NGI {

/** Android: CRegion (28 bytes), a polygon with its bounding box */
class Region {
public:
	Region(); // 161ED8

	/** CRegion::RecalcBox (161F0C) */
	void recalcBox();
	/** CRegion::TestPoint (161F88): the even-odd test of the polygon */
	bool testPoint(float x, float y) const;
	/** CRegion::PtInRegion (16209C): the box first, then the polygon */
	bool ptInRegion(float x, float y) const;
	/** CRegion::MoveRegionTo (1620E4): the center of the box goes to (x, y) */
	void moveRegionTo(float x, float y);
	/** CRegion::OnRender (162160): the outline (white lines) minus the scroll */
	void onRender(float scrollX, float scrollY) const;
	/** CRegion::AddPoint (162274) */
	void addPoint(float x, float y);
	/** CRegion::CreateEllipticRgn (162290): 19 points, every 20 degrees up to 360 */
	void createEllipticRgn(float left, float top, float right, float bottom);
	/** CRegion::CreateRectRgn (162360) */
	void createRectRgn(float left, float top, float right, float bottom);
	/** CRegion::CreatePolygonRgn (1623AE) */
	void createPolygonRgn(const Vector2 *points, int count);

	Common::Array<Vector2> _points; // +0
	float _left = 10000; // +12
	float _top = 10000; // +16
	float _right = -10000; // +20
	float _bottom = -10000; // +24
};

} // End of namespace NGI

#endif // NGI_REGION_H
