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

#ifndef DIRECTOR_QUAD_H
#define DIRECTOR_QUAD_H

namespace Director {

struct QuadCorners;
struct QuadEdge;

// Finds the pixels of a picture whose corners are moved. The corners are the ones for
// left top, right top, right bottom and left bottom.
class QuadPainter {
public:
	virtual ~QuadPainter() {}

	// w and h are the size of the target, srcRect is left, top, right, bottom
	void drawQuad(const double *quad, const int *srcRect, int w, int h, bool useFastQuads);

protected:
	virtual void drawQuadPixel(int x, int y, int srcX, int srcY) = 0;

private:
	void drawAffineRow(const QuadEdge &left, const QuadEdge &right, int x1, int x2, int y, const int *srcRect, int w);
	void drawPerspectiveRow(const QuadCorners &corners, const QuadEdge &left, const QuadEdge &right, double leftX, double rightX, int y, const int *srcRect, int w);
};

// Draws all of a picture, without one it fills the quad with 255. The origin is the place of the target.
void drawSurfaceQuad(const Graphics::Surface *src, Graphics::Surface &dst, const double *quad, const Common::Point &origin, bool useFastQuads);

// The place of a point inside of a quad, from 0 to 1 in both directions. Its right and bottom edges are outside.
bool getPlaceInQuad(const double *quad, double x, double y, double &u, double &v);

} // End of namespace Director

#endif
