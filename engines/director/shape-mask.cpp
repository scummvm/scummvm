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

#include "common/algorithm.h"

#include "director/director.h"
#include "director/shape-mask.h"

namespace Director {

// Windows calculates the curves in 1/16 of a pixel
static const int kUnit = 16;
// Distance of the control points for a quarter of a circle
static const double kControl = 0.5522847498;

int divideRounded(int64 num, int64 den) {
	num = num * 2 + den - 1;
	den *= 2;
	return (int)(num >= 0 ? num / den : -((-num + den - 1) / den));
}

ShapeMask::ShapeMask(ImageShapeType type, int width, int height, int radius, bool hasPen) {
	const bool isMac = g_director->getPlatform() == Common::kPlatformMacintosh;
	const bool isGdiPlus = !isMac && g_director->getVersion() >= 1100;
	if (width <= 0 || height <= 0 || (width == 1 && height == 1 && !isMac && !isGdiPlus))
		return;

	if (type == kImageShapeRect || width == 1 || height == 1 || (type == kImageShapeRoundRect && radius <= 0)) {
		_rows.resize(height, { 0, width - 1 });
		return;
	}

	if (isMac) {
		drawMac(type, width, height, radius);
	} else if (isGdiPlus) {
		_crossings.resize(height);
		drawGdiPlus(type, width, height, radius);
	} else {
		if (hasPen)
			_rows.resize(height, { width, -1 });
		else
			_crossings.resize(height);

		drawGdi(type, width, height, radius);
	}
}

bool ShapeMask::contains(int x, int y) const {
	if (y >= 0 && y < (int)_crossings.size()) {
		bool isInside = false;
		for (int crossing : _crossings[y])
			isInside ^= x >= crossing;
		return isInside;
	}
	return y >= 0 && y < (int)_rows.size() && x >= _rows[y].first && x <= _rows[y].last;
}

void ShapeMask::drawMac(ImageShapeType type, int width, int height, int radius) {
	const int ovalWidth = type == kImageShapeOval ? width : MIN(width, radius * 2);
	const int ovalHeight = type == kImageShapeOval ? height : MIN(height, radius * 2);
	_rows.resize(height, { 0, width - 1 });
	for (int y = 0; y < ovalHeight; y++) {
		const int x = getMacOvalStart(ovalWidth, ovalHeight, y);
		_rows[y < ovalHeight / 2 ? y : height - ovalHeight + y] = { x, width - 1 - x };
	}
}

void ShapeMask::drawGdi(ImageShapeType type, int width, int height, int radius) {
	// Without a pen Windows makes the shape smaller, therefore Director adds a pixel
	const bool hasPen = _crossings.empty();
	const int border = hasPen ? 0 : kUnit / 4;
	const int right = (width - 1) * kUnit + border * 2, bottom = (height - 1) * kUnit + border * 2;
	double cornerWidth = right / 2.0, cornerHeight = bottom / 2.0;
	if (type == kImageShapeRoundRect) {
		const int fullWidth = hasPen ? width : width + 1, fullHeight = hasPen ? height : height + 1;
		cornerWidth = cornerWidth * MIN(radius * 2, fullWidth) / fullWidth;
		cornerHeight = cornerHeight * MIN(radius * 2, fullHeight) / fullHeight;
	}

	const int nearX = (int)floor(cornerWidth * (1 - kControl)), nearY = (int)ceil(cornerHeight * (1 - kControl));
	const int cornerX = (int)floor(cornerWidth + 0.5), cornerY = (int)floor(cornerHeight + 0.5);
	const int curves[4][2][4] = {
		{ { right, right, right - nearX, right - cornerX },		{ cornerY, nearY, 0, 0 } },
		{ { cornerX, nearX, 0, 0 },								{ 0, 0, nearY, cornerY } },
		{ { 0, 0, nearX, cornerX },								{ bottom - cornerY, bottom - nearY, bottom, bottom } },
		{ { right - cornerX, right - nearX, right, right },		{ bottom, bottom, bottom - nearY, bottom - cornerY } }
	};

	_maxBend = 4 * kUnit;
	_x = right - border;
	_y = bottom - cornerY - border;

	for (auto &curve : curves) {
		int x[4], y[4];
		for (int i = 0; i < 4; i++) {
			x[i] = curve[0][i] - border;
			y[i] = curve[1][i] - border;
		}

		curveTo(x, y);
	}
}

void ShapeMask::drawGdiPlus(ImageShapeType type, int width, int height, int radius) {
	_maxBend = 1.5 * kUnit;

	if (type == kImageShapeOval) {
		// Director makes ovals one pixel smaller
		_x = (width - 1) * kUnit;
		_y = (height - 1) * kUnit / 2;
		for (int i = 0; i < 4; i++)
			arcTo(i, 0, 0, width - 1, height - 1);
	} else {
		// and gives each corner of a round rectangle another size
		const int w = MIN(radius * 2, width), h = MIN(radius * 2, height);
		_x = (w - 2) * kUnit / 2;

		arcTo(3, width - w + 2, 0, w - 2, h + 8);
		arcTo(0, width - w - 6, height - h - 6, w + 6, h + 6);
		arcTo(1, 0, height - h, w + 8, h);
		arcTo(2, 0, 0, w - 2, h - 2);
	}
}

void ShapeMask::lineTo(int x, int y) {
	if (_crossings.empty())
		addLinePixels(_x, _y, x, y);
	else
		addCrossings(_x, _y, x, y);
	_x = x;
	_y = y;
}

// Draws the Bezier curve as straight pieces, shorter ones where it bends more
void ShapeMask::curveTo(const int *px, const int *py) {
	const auto position = [](const int *p, double t) {
		const double s = 1 - t;
		return (int)floor(s * s * s * p[0] + 3 * t * s * s * p[1] + 3 * t * t * s * p[2] + t * t * t * p[3] + 0.5);
	};

	const auto bend = [](const int *p, double t) {
		return fabs(6 * ((1 - t) * (p[0] - 2 * p[1] + p[2]) + t * (p[1] - 2 * p[2] + p[3])));
	};

	const auto isTooLong = [&](int step, int count, int size) {
		const double t = (double)step / count, length = (double)size / count;
		return MAX(MAX(bend(px, t), bend(py, t)), MAX(bend(px, t + length), bend(py, t + length))) * length * length > _maxBend;
	};

	lineTo(px[0], py[0]);

	for (int step = 0, count = 1; step < count;) {
		while (isTooLong(step, count, 1)) {
			step *= 2;
			count *= 2;
		}

		while (step % 2 == 0 && count % 2 == 0 && !isTooLong(step, count, 2)) {
			step /= 2;
			count /= 2;
		}

		step++;
		lineTo(position(px, (double)step / count), position(py, (double)step / count));
	}
}

// Goes on clockwise with a quarter of an oval: 0 is the one from the right to the bottom
void ShapeMask::arcTo(int quarter, int left, int top, int width, int height) {
	// The parts of the width and height for the points of all quarters
	const double near = (1 - kControl) / 2, far = (1 + kControl) / 2;
	const double parts[13] = { 1, 1, far, 0.5, near, 0, 0, 0, near, 0.5, far, 1, 1 };
	int x[4], y[4];
	for (int i = 0; i < 4; i++) {
		x[i] = (int)ceil((left + width * parts[quarter * 3 + i]) * kUnit - 0.0001);
		// The same a quarter earlier
		y[i] = (int)ceil((top + height * parts[(quarter * 3 + i + 9) % 12]) * kUnit - 0.0001);
	}

	curveTo(x, y);
}

void ShapeMask::addPixel(int x, int y) {
	if (y < 0 || y >= (int)_rows.size())
		return;
	_rows[y].first = MIN(_rows[y].first, x);
	_rows[y].last = MAX(_rows[y].last, x);
}

void ShapeMask::addLinePixels(int x1, int y1, int x2, int y2) {
	// The ends are set too if they are near the middle of a pixel
	const int pixelX = (x2 + kUnit / 2) / kUnit, pixelY = (y2 + kUnit / 2) / kUnit;
	if (ABS(x2 - pixelX * kUnit) + ABS(y2 - pixelY * kUnit) < kUnit / 2)
		addPixel(pixelX, pixelY);

	const bool isSteep = ABS(y2 - y1) >= ABS(x2 - x1);
	if (isSteep) {
		SWAP(x1, y1);
		SWAP(x2, y2);
	}

	if (x1 > x2) {
		SWAP(x1, x2);
		SWAP(y1, y2);
	}

	for (int i = (x1 + kUnit - 1) / kUnit; x1 < x2 && i <= x2 / kUnit; i++) {
		const int j = divideRounded((int64)y1 * (x2 - x1) + (int64)(y2 - y1) * (i * kUnit - x1), (int64)(x2 - x1) * kUnit);
		if (isSteep)
			addPixel(j, i);
		else
			addPixel(i, j);
	}
}

void ShapeMask::addCrossings(int x1, int y1, int x2, int y2) {
	if (y1 > y2) {
		SWAP(x1, x2);
		SWAP(y1, y2);
	}

	const int64 size = (int64)(y2 - y1) * kUnit;
	for (int row = MAX(y1 + kUnit - 1, 0) / kUnit; row < (int)_crossings.size() && row * kUnit < y2; row++) {
		// Rounded up
		const int64 x = (int64)x1 * (y2 - y1) + (int64)(x2 - x1) * (row * kUnit - y1);
		_crossings[row].push_back((int)(x > 0 ? (x + size - 1) / size : -(-x / size)));
	}
}

typedef Common::Array<Common::Point> Polygon;

// The table of the original has a quarter of a circle, so 180 degrees are really 0
static double getSine(int angle) {
	angle %= 360;
	if (angle > 180)
		return -getSine(angle - 180);
	return angle == 180 ? 0.0 : sin((angle > 90 ? 180 - angle : angle) * (M_PI / 180));
}

static double getCosine(int angle) {
	angle %= 360;
	if (angle > 180)
		angle = 360 - angle;
	if (angle == 90)
		return 0.0;
	return angle < 90 ? cos(angle * (M_PI / 180)) : -cos((180 - angle) * (M_PI / 180));
}

static int getCornerPosition(double center, double radius, double factor) {
	// Halves depend on the last bit. A combined multiplication and addition would be too exact.
	const volatile double distance = radius * factor;
	const volatile double pos = center + distance;
	return (int)(pos + 0.5);
}

static Polygon getOvalPolygon(int left, int top, int right, int bottom, int inset = 0) {
	const double radiusX = (right - left) * 0.5, radiusY = (bottom - top) * 0.5;
	const double x = left + radiusX, y = top + radiusY;
	Polygon polygon;
	for (int angle = 0; angle <= 360; angle += 4)
		polygon.push_back(Common::Point(getCornerPosition(x, radiusX - inset, getSine(angle)), getCornerPosition(y, radiusY - inset, -getCosine(angle))));
	return polygon;
}

static Polygon getRoundRectPolygon(int left, int top, int right, int bottom, int cornerWidth, int cornerHeight, int inset = 0) {
	const double radiusX = cornerWidth * 0.5, radiusY = cornerHeight * 0.5;
	Polygon polygon;
	for (int quarter = 0; quarter < 4; quarter++) {
		const double x = (quarter == 0 || quarter == 3) ? right - radiusX : left + radiusX;
		const double y = quarter < 2 ? bottom - radiusY : top + radiusY;
		for (int i = 0; i <= 92; i += 4) {
			const int angle = quarter * 90 + MIN(i, 90);
			polygon.push_back(Common::Point(getCornerPosition(x, radiusX - inset, getCosine(angle)), getCornerPosition(y, radiusY - inset, getSine(angle))));
		}
	}

	polygon.push_back(polygon[0]);

	return polygon;
}

// GDI goes down the edges. Halves are rounded to the right, or away from the start in flat edges
static void addPolygonCrossings(const Polygon &polygon, int top, Common::Array<Common::Array<int> > &rows) {
	for (uint i = 1; i < polygon.size(); i++) {
		Common::Point from = polygon[i - 1], to = polygon[i];
		if (from.y > to.y)
			SWAP(from, to);

		const int width = to.x - from.x, height = to.y - from.y;
		for (int y = 0; y < height; y++) {
			int x;
			if (width >= 0)
				x = (2 * y * width + height) / (2 * height);
			else if (-width > height)
				x = -((2 * y * -width + height) / (2 * height));
			else
				x = -((2 * y * -width + height - 1) / (2 * height));

			const int row = from.y + y - top;
			if (row >= 0 && row < (int)rows.size())
				rows[row].push_back(from.x + x);
		}
	}
}

// Without the right and the bottom edge. The second polygon is a hole
static Common::Array<Common::Rect> fillPolygons(const Polygon &polygon, const Polygon &hole, const Common::Rect &rect) {
	Common::Array<Common::Array<int> > rows;
	rows.resize(MAX<int>(rect.height(), 0));
	addPolygonCrossings(polygon, rect.top, rows);
	addPolygonCrossings(hole, rect.top, rows);

	Common::Array<Common::Rect> pieces;
	for (uint i = 0; i < rows.size(); i++) {
		Common::sort(rows[i].begin(), rows[i].end());
		for (uint j = 0; j + 1 < rows[i].size(); j += 2) {
			if (rows[i][j] < rows[i][j + 1])
				pieces.push_back(Common::Rect(rows[i][j], rect.top + i, rows[i][j + 1], rect.top + i + 1));
		}
	}

	return pieces;
}

// Lines are drawn downwards, halves belong to the pixel nearer to the start
static Common::Array<Common::Rect> drawPolygon(const Polygon &polygon) {
	Common::Array<Common::Rect> pieces;
	for (uint i = 1; i < polygon.size(); i++) {
		Common::Point from = polygon[i - 1], to = polygon[i];
		if (from.y > to.y)
			SWAP(from, to);

		const int width = ABS(to.x - from.x), height = to.y - from.y;
		const int length = MAX(MAX(width, height), 1);
		for (int j = 0; j <= length; j++) {
			const int x = (2 * j * width + length - 1) / (2 * length), y = (2 * j * height + length - 1) / (2 * length);
			const Common::Point pos(to.x < from.x ? from.x - x : from.x + x, from.y + y);
			pieces.push_back(Common::Rect(pos.x, pos.y, pos.x + 1, pos.y + 1));
		}
	}

	return pieces;
}

Common::Array<Common::Rect> getPolygonInterior(ImageShapeType type, const Common::Rect &rect, int lineSize) {
	if (rect.width() - lineSize * 2 <= 1 || rect.height() - lineSize * 2 <= 1)
		return Common::Array<Common::Rect>();

	const int left = rect.left + lineSize, top = rect.top + lineSize, right = rect.right - lineSize, bottom = rect.bottom - lineSize;
	if (type == kImageShapeOval)
		return fillPolygons(getOvalPolygon(left, top, right - 1, bottom - 1), Polygon(), rect);
	return fillPolygons(getRoundRectPolygon(left, top, right, bottom, MIN(16, right - left - 1), MIN(16, bottom - top - 1)), Polygon(), rect);
}

Common::Array<Common::Rect> getPolygonBorder(ImageShapeType type, const Common::Rect &rect, int lineSize, bool isOutline) {
	if (rect.width() <= 1 || rect.height() <= 1)
		return Common::Array<Common::Rect>();

	const int width = rect.width(), height = rect.height();

	// Without space for a hole
	const bool isSolid = MIN(width, height) - 1 < lineSize * 2;
	if (type == kImageShapeOval) {
		if (lineSize == 1 && isOutline)
			return drawPolygon(getOvalPolygon(rect.left, rect.top, rect.right - 2, rect.bottom - 2));

		return fillPolygons(getOvalPolygon(rect.left, rect.top, rect.right - 1, rect.bottom - 1),
				isSolid ? Polygon() : getOvalPolygon(rect.left, rect.top, rect.right - 1, rect.bottom - 1, lineSize), rect);
	}

	if (lineSize == 1)
		return drawPolygon(getRoundRectPolygon(rect.left, rect.top, rect.right - 1, rect.bottom - 1, MIN(24, width - 1), MIN(24, height - 1)));
	return fillPolygons(getRoundRectPolygon(rect.left, rect.top, rect.right, rect.bottom, MIN(24, width), MIN(24, height)),
			isSolid ? Polygon() : getRoundRectPolygon(rect.left, rect.top, rect.right, rect.bottom, MIN(24, width), MIN(24, height), lineSize), rect);
}

} // End of namespace Director
