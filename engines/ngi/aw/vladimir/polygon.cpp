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
#include "ngi/objects.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/vladimir/polygon.h"

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

static CSerializable *makePolygon() {
	return new CFloatPolygon();
}

// the class record of CFloatPolygon (GetRuntimeClass 45AD50)
static const ClassInfo kPolygonClass = {
	"CFloatPolygon", 0x40, 0x45ad50, &makePolygon, "CSerializable"
};

// CFloatPolygon_ctor (45AD80)
CFloatPolygon::CFloatPolygon() {
}

// CFloatPolygon_copyCtor (45AE00)
CFloatPolygon::CFloatPolygon(const CFloatPolygon &src) : CSerializable() {
	for (uint i = 0; i < src._points.size(); i++)
		_points.push_back(new CFloatPoint(*static_cast<CFloatPoint *>(src._points[i])));

	updateBounds();
}

// CFloatPolygon_dtor (45B020)
CFloatPolygon::~CFloatPolygon() {
	for (uint i = 0; i < _points.size(); i++)
		delete _points[i];
}

const ClassInfo *CFloatPolygon::getRuntimeClass() const {
	return &kPolygonClass;
}

// CFloatPolygon_vf5 (45B0C0)
int CFloatPolygon::serialize(GameVar *node, int save, int flag) {
	CSerializable::serialize(node, save, flag);

	if (!flag) {
		updateBounds();
		return 0;
	}

	if (!save) {
		Serializable_loadArray(node, "m_aPoints", _points, flag);
	} else {
		GameVar *array;

		Serializable_saveArrayBegin(array, "m_aPoints");

		for (uint i = 0; i < _points.size(); i++)
			Serializable_saveArrayItem(array, _points[i], save, flag);

		Popovich::GameVar_addSubVar(node, array);
	}

	updateBounds();

	return 0;
}

// CFloatPolygon_anyEdgeCrossesSegment (45B350)
bool CFloatPolygon::anyEdgeCrossesSegment(const CFloatPoint &a, const CFloatPoint &b) const {
	for (int i = 0; i < (int)_points.size() - 1; i++) {
		const CFloatPoint &next = *static_cast<CFloatPoint *>(_points[i + 1]);
		const CFloatPoint &cur = *static_cast<CFloatPoint *>(_points[i]);

		if (polygonSegmentsIntersect(a, b, next, cur))
			return true;
	}

	return false;
}

// CFloatPolygon_intersectsRect (45B410)
bool CFloatPolygon::intersectsRect(const CFloatRect &rect) const {
	const WinRect rcSrc2 = rect.toRect();
	const WinRect rcSrc1 = _bounds.toRect();
	WinRect rcDst;

	if (!intersectRect(rcSrc1, rcSrc2, &rcDst))
		return false;

	if (rect.equalsRect(rcDst) || _bounds.equalsRect(rcDst))
		return true;

	const CFloatPoint topLeft(rect._left, rect._top);
	const CFloatPoint topRight(rect._right, rect._top);
	const CFloatPoint bottomLeft(rect._left, rect._bottom);
	const CFloatPoint bottomRight(rect._right, rect._bottom);

	if (anyEdgeCrossesSegment(topLeft, topRight))
		return true;

	if (anyEdgeCrossesSegment(topRight, bottomRight))
		return true;

	if (anyEdgeCrossesSegment(bottomRight, bottomLeft))
		return true;

	return anyEdgeCrossesSegment(bottomLeft, topLeft);
}

// CFloatPolygon_offset (45B6E0)
void CFloatPolygon::offset(const WinPoint &delta) {
	for (uint i = 0; i < _points.size(); i++) {
		CFloatPoint *point = static_cast<CFloatPoint *>(_points[i]);

		point->_x = (double)delta.x + point->_x;
		point->_y = (double)delta.y + point->_y;
	}

	updateBounds();
}

// CFloatPolygon_updateBounds (45B720)
void CFloatPolygon::updateBounds() {
	if (_points.size() < 3)
		return;

	const CFloatPoint *first = static_cast<CFloatPoint *>(_points[0]);

	_bounds._right = first->_x;
	_bounds._left = first->_x;
	_bounds._bottom = first->_y;
	_bounds._top = first->_y;

	for (uint i = 1; i < _points.size(); i++) {
		const CFloatPoint *point = static_cast<CFloatPoint *>(_points[i]);

		if (point->_x < _bounds._left)
			_bounds._left = point->_x;
		else if (point->_x > _bounds._right)
			_bounds._right = point->_x;

		if (point->_y < _bounds._top)
			_bounds._top = point->_y;
		else if (point->_y > _bounds._bottom)
			_bounds._bottom = point->_y;
	}
}

// polygon_segmentsIntersect (45B890): the cross products of the sign tests are stored as float
bool polygonSegmentsIntersect(const CFloatPoint &a, const CFloatPoint &b, const CFloatPoint &c, const CFloatPoint &d) {
	const double abX = b._x - a._x;
	const double abY = b._y - a._y;

	const double cross1 = (c._y - a._y) * abX - (c._x - a._x) * abY;
	const float side1 = (float)cross1;

	if (fabs(cross1) < 0.001)
		return false;

	const float side2 = (float)((d._y - a._y) * abX - (d._x - a._x) * abY);

	if (fabs(side2) >= 0.001) {
		const double cdX = d._x - c._x;
		const double cdY = d._y - c._y;
		const double cross3 = (a._y - c._y) * cdX - (a._x - c._x) * cdY;
		const double cross4 = cdX * (b._y - c._y) - (b._x - c._x) * cdY;

		if (fabs(cross3) >= 0.001 && fabs(cross4) >= 0.001 && ((side2 <= 0.0) != (side1 <= 0.0))) {
			const float side3 = (float)cross3;

			if ((cross4 <= 0.0) != (side3 <= 0.0))
				return true;
		}
	}

	return false;
}

// math_rotatePoint (480600): the point (x, y) turned by the angle around the centre (cx, cy)
void rotatePoint(double cx, double cy, double x, double y, double angle, double *outX, double *outY) {
	const double sine = sin(angle);
	const double cosine = cos(angle);

	*outX = cosine * (x - cx) + sine * (y - cy) + cx;
	*outY = cosine * (y - cy) - sine * (x - cx) + cy;
}

} // End of namespace Vladimir

} // End of namespace NGI
