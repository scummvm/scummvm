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

#include "common/scummsys.h"

#include "ngi/ngi.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/dobrynya/framework.h"

namespace NGI {

namespace Dobrynya {

// isPointOnScreen (405D30)
bool isPointOnScreen(int x, int y) {
	const Common::Rect &rc = g_ngi->_sceneRect;

	return x > rc.left && x < rc.right && y > rc.top && y < rc.bottom;
}

// logicVar_isState (408210)
bool logicVar_isState(const char *name, const char *state) {
	int value = Popovich::logicVar_getState(name, state);

	return value == Popovich::logicVar_get(name);
}

// logicVar_setState (408240)
void logicVar_setState(const char *name, const char *state) {
	int value = Popovich::logicVar_getState(name, state);

	Popovich::logicVar_set(name, value);
}

// ani_getCenterRect (408CB0)
Common::Rect ani_getCenterRect(AniObject *ani) {
	const Common::Point pos = ani->getPos();
	const Vector2 size = ani->getFullSize();
	int width = static_cast<int>(size.x);
	int height = static_cast<int>(size.y);
	int left = pos.x - width / 2;
	int top = pos.y - height / 2;

	return Common::Rect(left, top, left + width, height + top);
}

// segmentsIntersect (4097F0): the points are passed as (x, y, z) triples, the z is not read
bool segmentsIntersect(float x1, float y1, float z1, float x2, float y2, float z2, float x3, float y3, float z3, float x4, float y4) {
	double dx = x2 - x1;
	double dy = y2 - y1;
	double side3 = (y3 - y1) * dx - (x3 - x1) * dy;
	float side3f = side3;

	if (fabs(side3) < 0.001f)
		return false;

	double side4 = (y4 - y1) * dx - (x4 - x1) * dy;
	float side4f = side4;

	if (fabs(side4) < 0.001f)
		return false;

	double dx2 = x4 - x3;
	double dy2 = y4 - y3;
	double side1 = (y1 - y3) * dx2 - (x1 - x3) * dy2;
	float side1f = side1;

	if (fabs(side1) < 0.001f)
		return false;

	double side2 = dx2 * (y2 - y3) - (x2 - x3) * dy2;

	return fabs(side2) >= 0.001f && (side4f <= 0.0) != (side3f <= 0.0) && (side2 <= 0.0) != (side1f <= 0.0);
}

// geom_angleAt (418DF0)
double geom_angleAt(int x1, int y1, int x2, int y2, int x3, int y3) {
	float lenA = sqrt(static_cast<double>(y2 - y1) * (y2 - y1) + static_cast<double>(x1 - x2) * (x1 - x2));
	double lenBd = sqrt(static_cast<double>(y2 - y3) * (y2 - y3) + static_cast<double>(x2 - x3) * (x2 - x3));
	float lenB = lenBd;
	double opposite = sqrt(static_cast<double>(y3 - y1) * (y3 - y1) + static_cast<double>(x3 - x1) * (x3 - x1));

	return fabs(acos((lenBd * lenBd + static_cast<double>(lenA) * lenA - opposite * opposite) / (lenB * lenA + lenB * lenA)));
}

} // End of namespace Dobrynya

} // End of namespace NGI
