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

#include "director/director.h"
#include "director/quad.h"

namespace Director {

// Two of them go down from the top corner, one in each direction. The positions in the
// source are 16.16 fixed point numbers.
struct QuadEdge {
	int direction;
	int from, to;			// Corners
	int row, rows;
	double x, width;
	double srcX, srcY;
	double stepX, stepY;	// To the next row
};

struct QuadCorners {
	double x[4], y[4];
	double srcX[4], srcY[4];
	int top, bottom;
	bool isAffine;
};

// The next one which has a height, false after the bottom corner
static bool startEdge(const QuadCorners &corners, QuadEdge &edge, int from) {
	for (; from != corners.bottom; from = edge.to) {
		edge.from = from;
		edge.to = (from + edge.direction + 4) % 4;
		const double height = corners.y[edge.to] - corners.y[from];
		edge.rows = (int)(corners.isAffine ? ceil(height) : height + 0.99);
		if (edge.rows <= 0)
			continue;

		const double steps = corners.isAffine ? edge.rows : height;
		edge.row = 0;
		edge.x = floor(corners.x[from]);
		edge.width = corners.x[edge.to] - corners.x[from];
		edge.srcX = corners.srcX[from];
		edge.srcY = corners.srcY[from];
		edge.stepX = (corners.srcX[edge.to] - edge.srcX) / steps;
		edge.stepY = (corners.srcY[edge.to] - edge.srcY) / steps;

		if (corners.isAffine) {
			edge.width = floor(edge.width);
			edge.stepX = trunc(edge.stepX);
			edge.stepY = trunc(edge.stepY);
		}

		return true;
	}

	return false;
}

static bool stepEdge(const QuadCorners &corners, QuadEdge &edge) {
	if (++edge.row == edge.rows)
		return startEdge(corners, edge, edge.to);

	edge.srcX += edge.stepX;
	edge.srcY += edge.stepY;
	if (!corners.isAffine)	// The rounding errors decide where a row begins
		edge.x += edge.width / edge.rows;
	return true;
}

static double getEdgeX(const QuadCorners &corners, const QuadEdge &edge) {
	return corners.isAffine ? edge.x + ceil(edge.width * edge.row / edge.rows) : edge.x;
}

void QuadPainter::drawQuad(const double *quad, const int *srcRect, int w, int h, bool useFastQuads) {
	double lengths[4];
	QuadCorners corners;
	for (int i = 0; i < 4; i++) {
		corners.x[i] = CLIP(quad[i * 2], -32000.0, 32000.0);
		corners.y[i] = CLIP(quad[i * 2 + 1], -32000.0, 32000.0);
		corners.srcX[i] = srcRect[i == 1 || i == 2 ? 2 : 0] * 65536.0;
		corners.srcY[i] = srcRect[i >= 2 ? 3 : 1] * 65536.0;
	}

	for (int i = 0; i < 4; i++) {
		const double x = corners.x[(i + 1) % 4] - corners.x[i], y = corners.y[(i + 1) % 4] - corners.y[i];
		lengths[i] = x * x + y * y;
	}

	// If the opposite sides have about the same length
	corners.isAffine = useFastQuads || (lengths[0] * 0.95 <= lengths[2] && lengths[0] * 1.05 >= lengths[2] && lengths[1] * 0.95 <= lengths[3] && lengths[1] * 1.05 >= lengths[3]);
	corners.top = corners.bottom = 0;

	for (int i = 0; i < 4; i++) {
		if (corners.isAffine) {
			corners.x[i] = floor((corners.x[i] + 0.5) * 65536 + 0.5) / 65536;
			corners.y[i] = floor((corners.y[i] + 0.5) * 65536 + 0.5) / 65536;
		}

		if (corners.y[i] < corners.y[corners.top])
			corners.top = i;
		if (corners.y[i] > corners.y[corners.bottom])
			corners.bottom = i;
	}

	QuadEdge edges[2];
	edges[0].direction = 1;
	edges[1].direction = -1;
	if (!startEdge(corners, edges[0], corners.top) || !startEdge(corners, edges[1], corners.top))
		return;

	int y = (int)floor(corners.y[corners.top]);
	do {
		if (y >= 0) {
			const double x0 = getEdgeX(corners, edges[0]), x1 = getEdgeX(corners, edges[1]);
			const int left = x0 < x1 ? 0 : 1;
			if (corners.isAffine)
				drawAffineRow(edges[left], edges[1 - left], (int)MIN(x0, x1), (int)MAX(x0, x1), y, srcRect, w);
			else
				drawPerspectiveRow(corners, edges[left], edges[1 - left], MIN(x0, x1), MAX(x0, x1), y, srcRect, w);
		}

		y++;
	} while (y < h && stepEdge(corners, edges[0]) && stepEdge(corners, edges[1]));
}

// The positions in the source are for the top left corner of the pixel, so they are moved
// by half a step
static double centerStart(double src, double step, double edgeStep, bool isEnd) {
	if (step || !isEnd)
		return src + trunc(step / 2);
	return src + (edgeStep ? trunc(edgeStep / 2) : -0x8000);
}

void QuadPainter::drawAffineRow(const QuadEdge &left, const QuadEdge &right, int x1, int x2, int y, const int *srcRect, int w) {
	if (x1 == x2)
		return;

	const double stepX = trunc((right.srcX - left.srcX) / (x2 - x1)), stepY = trunc((right.srcY - left.srcY) / (x2 - x1));
	const double srcX = centerStart(left.srcX, stepX, left.stepX, left.from == 1 || left.from == 2);
	const double srcY = centerStart(left.srcY, stepY, left.stepY, left.from >= 2);
	if (srcX < 0 || srcY < 0 || srcX >= srcRect[2] * 65536.0 || srcY >= srcRect[3] * 65536.0)
		return;

	for (int x = MAX(x1, 0); x < MIN(x2, w); x++)
		drawQuadPixel(x, y,
			CLIP((int)floor((srcX + stepX * (x - x1)) / 65536), srcRect[0], srcRect[2] - 1),
			CLIP((int)floor((srcY + stepY * (x - x1)) / 65536), srcRect[1], srcRect[3] - 1));
}

// The position in the unit square for a point of the quad, which is a bilinear mapping
static void mapToSquare(const double *q, double x, double y, double &u, double &v) {
	const double ax = q[0] - q[2] - q[6] + q[4], ay = q[1] - q[3] - q[7] + q[5];
	const double bx = q[2] - q[0], by = q[3] - q[1], cx = q[6] - q[0], cy = q[7] - q[1];
	const double dx = q[0] - x, dy = q[1] - y;

	// (a * u + c) * v + b * u + d = 0
	const double a = ax * by - bx * ay, b = ax * dy - dx * ay + cx * by - bx * cy, c = cx * dy - dx * cy;
	if (fabs(a) > 0.000005) {
		const double root = sqrt(MAX(b * b - 4 * a * c, 0.0));
		const double u1 = (-b - root) / (2 * a), u2 = (-b + root) / (2 * a);
		u = fabs(u1 - 0.5) <= fabs(u2 - 0.5) ? u1 : u2;
	} else {
		u = b != 0 ? -c / b : 0;
	}

	const double divX = ax * u + cx, divY = ay * u + cy;
	if (fabs(divX) > fabs(divY))
		v = -(bx * u + dx) / divX;
	else
		v = divY != 0 ? -(by * u + dy) / divY : 0;
}

void QuadPainter::drawPerspectiveRow(const QuadCorners &corners, const QuadEdge &left, const QuadEdge &right, double leftX, double rightX, int y, const int *srcRect, int w) {
	static const int kStep = 16;	// The positions between are interpolated
	const int x1 = (int)leftX, x2 = (int)(rightX + 0.99);
	const double startX = srcRect[0] * 65536.0, startY = srcRect[1] * 65536.0, endX = (srcRect[2] - 0.1) * 65536, endY = (srcRect[3] - 0.1) * 65536;
	double quad[8];
	for (int i = 0; i < 4; i++) {
		quad[i * 2] = corners.x[i];
		quad[i * 2 + 1] = corners.y[i];
	}

	double srcX = floor(CLIP(left.srcX, startX, endX) + 0.5), srcY = floor(CLIP(left.srcY, startY, endY) + 0.5);
	for (int start = x1; start < MIN(x2, w); start += kStep) {
		const int count = MIN(kStep, x2 - start);
		double stepX = 0, stepY = 0;
		if (x2 - start > kStep) {
			double u, v;
			mapToSquare(quad, leftX + start - x1 + kStep, y, u, v);
			const double nextX = CLIP(startX + u * (srcRect[2] - srcRect[0]) * 65536, startX + 6553.6, endX), nextY = CLIP(startY + v * (srcRect[3] - srcRect[1]) * 65536, startY + 6553.6, endY);
			stepX = floor((floor(nextX + 0.5) - srcX + kStep / 2) / kStep);
			stepY = floor((floor(nextY + 0.5) - srcY + kStep / 2) / kStep);
		} else if (count > 1) {
			// The last pixel is the one at the edge
			stepX = trunc((floor(CLIP(right.srcX, startX + 6553.6, endX) + 0.5) - srcX) / (count - 1));
			stepY = trunc((floor(CLIP(right.srcY, startY + 6553.6, endY) + 0.5) - srcY) / (count - 1));
		}

		for (int x = start; x < start + count; x++) {
			if (x >= 0 && x < w)
				drawQuadPixel(x, y, CLIP((int)floor(srcX / 65536), srcRect[0], srcRect[2] - 1), CLIP((int)floor(srcY / 65536), srcRect[1], srcRect[3] - 1));
			srcX += stepX;
			srcY += stepY;
		}
	}
}

class SurfaceQuadPainter : public QuadPainter {
public:
	SurfaceQuadPainter(const Graphics::Surface *src, Graphics::Surface &dst) : _src(src), _dst(dst) {}

private:
	void drawQuadPixel(int x, int y, int srcX, int srcY) override {
		_dst.setPixel(x, y, _src ? _src->getPixel(srcX, srcY) : 255);
	}

	const Graphics::Surface *_src;
	Graphics::Surface &_dst;
};

void drawSurfaceQuad(const Graphics::Surface *src, Graphics::Surface &dst, const double *quad, const Common::Point &origin, bool useFastQuads) {
	const int srcRect[4] = { 0, 0, src ? src->w : 1, src ? src->h : 1 };
	double corners[8];
	for (int i = 0; i < 8; i += 2) {
		corners[i] = quad[i] - origin.x;
		corners[i + 1] = quad[i + 1] - origin.y;
	}
	SurfaceQuadPainter(src, dst).drawQuad(corners, srcRect, dst.w, dst.h, useFastQuads);
}

bool getPlaceInQuad(const double *quad, double x, double y, double &u, double &v) {
	// point = first corner + u * across + v * down + u * v * rest
	const double e = 1e-6;
	const double acrossX = quad[2] - quad[0], acrossY = quad[3] - quad[1];
	const double downX = quad[6] - quad[0], downY = quad[7] - quad[1];
	const double restX = quad[4] - quad[2] - downX, restY = quad[5] - quad[3] - downY;
	x += e - quad[0];
	y += e - quad[1];

	const double a = downX * restY - downY * restX;
	const double b = downX * acrossY - downY * acrossX - (x * restY - y * restX);
	const double c = acrossX * y - acrossY * x;
	const double discriminant = b * b - 4 * a * c;
	if (discriminant < 0)
		return false;

	for (int i = 0; i < 2; i++) {
		if (fabs(a) < e) {
			if (fabs(b) < e)
				return false;

			v = -c / b;
		} else {
			v = (-b + (i ? -1 : 1) * sqrt(discriminant)) / (2 * a);
		}

		const double divX = acrossX + v * restX, divY = acrossY + v * restY;
		if (fabs(divX) < e && fabs(divY) < e)
			continue;

		u = fabs(divX) > fabs(divY) ? (x - v * downX) / divX : (y - v * downY) / divY;
		if (u > 0 && u < 1 && v > 0 && v < 1)
			return true;
	}

	return false;
}

} // End of namespace Director
