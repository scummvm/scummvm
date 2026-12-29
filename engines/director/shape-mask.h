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


#ifndef DIRECTOR_SHAPE_MASK_H
#define DIRECTOR_SHAPE_MASK_H

#include "common/array.h"
#include "common/rect.h"

namespace Director {

enum ImageShapeType {
	kImageShapeRect,
	kImageShapeRoundRect,
	kImageShapeOval,
	kImageShapeLine
};

// The nearest integer, the lower one for halves
int divideRounded(int64 num, int64 den);

/**
 * The pixels of a rectangle, round rectangle or oval, relative to its left top.
 * QuickDraw, GDI and GDI+ (D11 and later for Windows) draw the same shapes with
 * different pixels.
 */
class ShapeMask {
public:
	/** @param hasPen	GDI draws other pixels without a pen. Not used by the others. */
	ShapeMask(ImageShapeType type, int width, int height, int radius, bool hasPen = true);

	bool contains(int x, int y) const;

private:
	struct Row {
		int first;
		int last;
	};

	void drawMac(ImageShapeType type, int width, int height, int radius);
	void drawGdi(ImageShapeType type, int width, int height, int radius);
	void drawGdiPlus(ImageShapeType type, int width, int height, int radius);

	void lineTo(int x, int y);
	void curveTo(const int *px, const int *py);
	void arcTo(int quarter, int left, int top, int width, int height);
	void addPixel(int x, int y);
	void addLinePixels(int x1, int y1, int x2, int y2);
	void addCrossings(int x1, int y1, int x2, int y2);

	// The first and last pixel for each row, for outlines drawn with a pen
	Common::Array<Row> _rows;
	// For outlines which are filled only: where they cross each row. The pixels behind
	// an odd number of crossings are set.
	Common::Array<Common::Array<int> > _crossings;

	double _maxBend = 0;
	int _x = 0, _y = 0;
};

/**
 * The pixels of the round shapes of Director 4 to 6 for Windows, as pieces of rows.
 * They are polygons with a corner every four degrees, so the position on the stage
 * has an influence on the rounding.
 * @param isOutline	A shape which only has a border
 */
Common::Array<Common::Rect> getPolygonInterior(ImageShapeType type, const Common::Rect &rect, int lineSize);
Common::Array<Common::Rect> getPolygonBorder(ImageShapeType type, const Common::Rect &rect, int lineSize, bool isOutline);

} // End of namespace Director

#endif
