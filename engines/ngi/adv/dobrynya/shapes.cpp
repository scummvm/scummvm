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

#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/adv/dobrynya/framework.h"

namespace NGI {

namespace Dobrynya {

namespace {

// the float bits of a point coordinate: segmentsIntersect takes them as ints
int floatBits(float value) {
	int bits;

	memcpy(&bits, &value, sizeof(bits));

	return bits;
}

}

// polygon_ctor (4099B0)
Polygon::Polygon(int count) {
	if (count)
		_points.resize(count);
}

// polygon_free (409A10)
void Polygon::free() {
	_points.clear();
}

// polygon_assign (409A40)
void Polygon::assign(const Polygon &other) {
	if (this == &other)
		return;

	resize(other._points.size());

	for (uint i = 0; i < _points.size(); i++)
		_points[i] = other._points[i];

	_left = other._left;
	_top = other._top;
	_right = other._right;
	_bottom = other._bottom;
}

// polygon_isClosed (409AB0)
bool Polygon::isClosed() const {
	// guard: the original reads the point before the array
	if (_points.empty())
		return false;

	const PolygonPoint &first = _points.front();
	const PolygonPoint &last = _points.back();

	if (fabs(static_cast<double>(last._x) - first._x) > 0.001)
		return false;

	if (fabs(static_cast<double>(last._y) - first._y) > 0.001)
		return false;

	return fabs(static_cast<double>(last._z) - first._z) <= 0.001;
}

// polygon_resize (409B30)
bool Polygon::resize(int count) {
	if (count)
		_points.resize(count);
	else
		_points.clear();

	return true;
}

// polygon_close (409BD0)
bool Polygon::close() {
	if (!isClosed()) {
		if (!resize(_points.size() + 1))
			return false;

		_points.back() = _points.front();
	}

	return true;
}

// polygon_addPoint (409C10)
bool Polygon::addPoint(float x, float y, float z) {
	if (!resize(_points.size() + 1))
		return false;

	PolygonPoint &point = _points.back();

	point._x = x;
	point._y = y;
	point._z = z;
	updateBBox();

	return true;
}

// polygon_move (409C60)
void Polygon::move(int dx, int dy) {
	for (uint i = 0; i < _points.size(); i++) {
		PolygonPoint &point = _points[i];

		point._x = static_cast<float>(static_cast<double>(dx) + point._x);
		point._y = static_cast<float>(static_cast<double>(dy) + point._y);
	}

	updateBBox();
}

// polygon_rotate (409CB0)
void Polygon::rotate(const Common::Point &centre, float angle) {
	const float kPi = 3.1415927f;

	for (uint i = 0; i < _points.size(); i++) {
		PolygonPoint &point = _points[i];

		if (static_cast<int>(point._x) == centre.x && static_cast<int>(point._y) == centre.y)
			continue;

		const float dy = static_cast<float>(static_cast<double>(point._y) - centre.y);
		const double dx = static_cast<double>(point._x) - centre.x;
		const float dxStored = static_cast<float>(dx);
		float base = static_cast<float>(atan2(dy / dx, 1.0));

		if (dx < 0.0)
			base = static_cast<float>(base + kPi);

		const float turned = static_cast<float>(base + angle);
		const double radius = sqrt(pow(dxStored, 2.0) + pow(dy, 2.0));

		point._x = static_cast<float>((cos(turned) - cos(base)) * radius + point._x);
		point._y = static_cast<float>((sin(turned) - sin(base)) * radius + point._y);
	}

	updateBBox();
}

// polygon_containsPoint (409DC0): even-odd rule, edges (last, 0), (1, 0), (1, 2), (3, 2) ...
bool Polygon::containsPoint(float x, float y, int z) const {
	// guard: the original reads the point before the array
	if (_points.empty())
		return false;

	const PolygonPoint &last = _points.back();
	double edgeX = last._x;
	double edgeY = last._y;
	double edgeDy = edgeY - y;
	bool edgeBelow = edgeDy >= 0.0;
	bool pointBelow = false;
	float nextX = 0.0f;
	float nextY = 0.0f;
	int crossings = 0;

	for (uint i = 0; i < _points.size(); i++) {
		const PolygonPoint &point = _points[i];

		if (i & 1) {
			edgeX = point._x;
			edgeY = point._y;
			edgeDy = edgeY - y;
			edgeBelow = edgeDy >= 0.0;
		} else {
			nextY = point._y;
			nextX = point._x;
			pointBelow = nextY >= y;
		}

		if (edgeBelow == pointBelow)
			continue;

		const bool edgeRight = edgeX >= x;
		const bool nextRight = nextX >= x;

		if (edgeRight == nextRight) {
			if (edgeRight)
				crossings++;
		} else if (edgeX - (nextX - edgeX) * edgeDy / (nextY - edgeY) >= x) {
			crossings++;
		}
	}

	return crossings & 1;
}

// polygon_intersects (409EF0)
bool Polygon::intersects(const Polygon &other) const {
	if (other._points.size() < 3)
		return false;

	for (uint i = 0; i + 1 < other._points.size(); i++) {
		const PolygonPoint &a = other._points[i];
		const PolygonPoint &b = other._points[i + 1];
		const double dy = static_cast<double>(a._y) - b._y;
		const double dx = static_cast<double>(a._x) - b._x;
		const float length = static_cast<float>(dx * dx + dy * dy);

		for (uint j = 0; j + 1 < _points.size(); j++) {
			const PolygonPoint &c = _points[j];
			const PolygonPoint &d = _points[j + 1];
			const double cy = static_cast<double>(a._y) - c._y;
			const double cx = static_cast<double>(a._x) - c._x;

			if (cx * cx + cy * cy > length)
				continue;

			if (segmentsIntersect(a._x, a._y, floatBits(a._z), b._x, b._y, floatBits(b._z),
					c._x, c._y, floatBits(c._z), d._x, d._y))
				return true;
		}
	}

	return false;
}

// polygon_updateBBox (40A060)
void Polygon::updateBBox() {
	if (_points.size() < 3)
		return;

	_left = _right = static_cast<int>(_points[0]._x);
	_top = _bottom = static_cast<int>(_points[0]._y);

	for (uint i = 1; i < _points.size(); i++) {
		const PolygonPoint &point = _points[i];

		if (static_cast<double>(_left) <= point._x) {
			if (static_cast<double>(_right) < point._x)
				_right = static_cast<int>(point._x);
		} else {
			_left = static_cast<int>(point._x);
		}

		if (static_cast<double>(_top) <= point._y) {
			if (static_cast<double>(_bottom) < point._y)
				_bottom = static_cast<int>(point._y);
		} else {
			_top = static_cast<int>(point._y);
		}
	}
}

// pointD_fromInt (40A170)
PointD::PointD(const Common::Point &point) {
	_x = point.x;
	_y = point.y;
}

// pointD_assign (40A1A0)
PointD PointD::assign(const PointD &source) {
	_x = source._x;
	_y = source._y;
	_z = source._z;

	return *this;
}

// pointD_toPoint (40A1F0)
Common::Point PointD::toPoint() const {
	const double roundX = _x < 0.0 ? -0.5 : 0.5;
	const double roundY = _y < 0.0 ? -0.5 : 0.5;

	return Common::Point(static_cast<int>(_x + roundX), static_cast<int>(_y + roundY));
}

// pointD_toPoint2 (40A260)
Common::Point PointD::toPoint2() const {
	return toPoint();
}

// vec2_normalize (47B6E4)
void vec2_normalize(float *out, const float *in) {
	const double lengthSquared = static_cast<double>(in[0]) * in[0] + static_cast<double>(in[1]) * in[1];
	const double diff = lengthSquared - 1.0;

	if (diff >= -static_cast<double>(1e-5f) && diff <= static_cast<double>(1e-5f)) {
		if (out == in)
			return;

		out[0] = in[0];
		out[1] = in[1];
		return;
	}

	if (lengthSquared > static_cast<double>(9.9999994e-11f)) {
		const double scale = 1.0 / sqrt(lengthSquared);
		const float x = static_cast<float>(scale * in[0]);
		const float y = static_cast<float>(scale * in[1]);

		out[0] = x;
		out[1] = y;
		return;
	}

	out[0] = 0.0f;
	out[1] = 0.0f;
}

} // End of namespace Dobrynya

} // End of namespace NGI
