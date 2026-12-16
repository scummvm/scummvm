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

#ifndef NGI_VLADIMIR_POLYGON_H
#define NGI_VLADIMIR_POLYGON_H

#include "ngi/aw/lostpilots/classes.h"

namespace NGI {

namespace Vladimir {

extern const Lostpilots::ClassInfo kPolygonClass;

// CFloatPolygon (50FD30, 64 bytes): the vertices (owned) and their bounding box
class CFloatPolygon : public Lostpilots::CSerializable {
public:
	Common::Array<Lostpilots::CSerializable *> _points;	// +4: CObArray of CFloatPoint
	Lostpilots::CFloatRect _bounds;			// +24

	CFloatPolygon();					// CFloatPolygon_ctor (45AD80)
	CFloatPolygon(const CFloatPolygon &src);		// CFloatPolygon_copyCtor (45AE00)
	~CFloatPolygon();					// CFloatPolygon_dtor (45B020)

	bool anyEdgeCrossesSegment(const Lostpilots::CFloatPoint &a, const Lostpilots::CFloatPoint &b) const; // 45B350
	bool intersectsRect(const Lostpilots::CFloatRect &rect) const;	// CFloatPolygon_intersectsRect (45B410)
	void offset(const Lostpilots::WinPoint &delta);			// CFloatPolygon_offset (45B6E0)
	void updateBounds();						// CFloatPolygon_updateBounds (45B720)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CFloatPolygon_vf5 (45B0C0)
};

// polygon_segmentsIntersect (45B890): true when the segments (a, b) and (c, d) cross properly
bool polygonSegmentsIntersect(const Lostpilots::CFloatPoint &a, const Lostpilots::CFloatPoint &b,
		const Lostpilots::CFloatPoint &c, const Lostpilots::CFloatPoint &d);

// math_rotatePoint (480600)
void rotatePoint(double cx, double cy, double x, double y, double angle, double *outX, double *outY);

} // End of namespace Vladimir

} // End of namespace NGI

#endif
