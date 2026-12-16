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

#include "common/debug.h"

#include "ngi/ngi.h"
#include "ngi/region.h"

namespace NGI {

Region::Region() {
}

// CRegion::RecalcBox: the bounding box of the points
void Region::recalcBox() {
	_left = 10000;
	_top = 10000;
	_right = -10000;
	_bottom = -10000;
	for (uint i = 0; i < _points.size(); i++) {
		const Vector2 &point = _points[i];
		if (_left > point.x)
			_left = point.x;
		if (_right < point.x)
			_right = point.x;
		if (_top > point.y)
			_top = point.y;
		if (_bottom < point.y)
			_bottom = point.y;
	}
}

// CRegion::TestPoint: even-odd crossing test
bool Region::testPoint(float x, float y) const {
	const uint count = _points.size();
	if (count == 0)
		return false;
	if (count == 1)
		return x == _points[0].x && y == _points[0].y;

	uint previous = count - 1;
	bool previousBelow = _points[previous].y < y;
	int crossings = 0;
	for (uint i = 0; i < count; i++) {
		const bool below = _points[i].y < y;
		const float cross = (_points[previous].x - x) * ((_points[i].y - y) - (_points[previous].y - y)) -
			(_points[previous].y - y) * ((_points[i].x - x) - (_points[previous].x - x));
		if (below) {
			if (!previousBelow && cross > 0.0f)
				crossings++;
		} else {
			if (previousBelow && cross < 0.0f)
				crossings++;
		}
		previous = i;
		previousBelow = below;
	}
	return (crossings & 1) != 0;
}

// CRegion::PtInRegion
bool Region::ptInRegion(float x, float y) const {
	if (x < _left || x > _right || y < _top || y > _bottom)
		return false;
	return testPoint(x, y);
}

// CRegion::MoveRegionTo
void Region::moveRegionTo(float x, float y) {
	const float dx = x - (_left + _right) * 0.5f;
	const float dy = y - (_top + _bottom) * 0.5f;
	for (uint i = 0; i < _points.size(); i++) {
		_points[i].x += dx;
		_points[i].y += dy;
	}
	recalcBox();
}

// CRegion::OnRender (162160): the outline in white
void Region::onRender(float scrollX, float scrollY) const {
	if (_points.empty())
		return;
	Render &render = g_ngi->_render;
	for (uint i = 0; i + 1 < _points.size(); i++)
		render.drawLine(1.0f, 1.0f, 1.0f, 1.0f, _points[i].x - scrollX, _points[i].y - scrollY, _points[i + 1].x - scrollX, _points[i + 1].y - scrollY, 1.0f);
	const Vector2 &last = _points.back();
	render.drawLine(1.0f, 1.0f, 1.0f, 1.0f, _points[0].x - scrollX, _points[0].y - scrollY, last.x - scrollX, last.y - scrollY, 1.0f);
}

// CRegion::AddPoint
void Region::addPoint(float x, float y) {
	Vector2 point;
	point.x = x;
	point.y = y;
	_points.push_back(point);
	recalcBox();
}

// CRegion::CreateEllipticRgn
void Region::createEllipticRgn(float left, float top, float right, float bottom) {
	const float radiusX = (right - left) * 0.5f;
	const float centerX = left + radiusX;
	const float centerY = top + (bottom - top) * 0.5f;
	const float radiusY = (bottom - top) / (right - left) * radiusX;
	for (int angle = 0; angle != 380; angle += 20) {
		const float radians = (float)((double)angle * 3.14159265358979) / 180.0f;
		Vector2 point;
		point.x = radiusX * cosf(radians) + centerX;
		point.y = radiusY * sinf(radians) + centerY;
		_points.push_back(point);
	}
	recalcBox();
}

// CRegion::CreateRectRgn
void Region::createRectRgn(float left, float top, float right, float bottom) {
	Vector2 point;
	point.x = left;
	point.y = top;
	_points.push_back(point);
	point.x = right;
	point.y = top;
	_points.push_back(point);
	point.x = right;
	point.y = bottom;
	_points.push_back(point);
	point.x = left;
	point.y = bottom;
	_points.push_back(point);
	recalcBox();
}

// CRegion::CreatePolygonRgn
void Region::createPolygonRgn(const Vector2 *points, int count) {
	for (int i = 0; i < count; i++)
		_points.push_back(points[i]);
	recalcBox();
}

} // End of namespace NGI
