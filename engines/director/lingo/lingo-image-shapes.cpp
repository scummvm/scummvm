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
#include "director/lingo/lingo-values.h"

namespace Director {

static bool isMac() {
	return g_director->getPlatform() == Common::kPlatformMacintosh;
}

void ImageObject::drawShape(ImageShapeType type, const int *rect, int lineSize, uint32 linePixel, const uint32 *fillPixel) {
	const int kRadius = 12;
	const int width = rect[2] - rect[0], height = rect[3] - rect[1];
	lineSize = CLIP<int>(lineSize, 0, INT16_MAX);

	if (type == kImageShapeRect && !isMac()) {
		// Wide lines go over the opposite side
		if (_depth >= 8 && lineSize && width > 0 && height > 0) {
			fill(rect[0], rect[1], rect[2], rect[1] + lineSize, linePixel);
			fill(rect[0], rect[3] - lineSize, rect[2], rect[3], linePixel);
			fill(rect[0], rect[1], rect[0] + lineSize, rect[3], linePixel);
			fill(rect[2] - lineSize, rect[1], rect[2], rect[3], linePixel);
		}

		return;
	}

	const int innerWidth = width - lineSize * 2, innerHeight = height - lineSize * 2;
	const ShapeMask outer(type, width, height, kRadius);
	const ShapeMask inner(type, innerWidth, innerHeight, kRadius - lineSize);
	// QuickDraw fills below the lines, with smaller corners
	const ShapeMask filled(type, innerWidth, innerHeight, isMac() ? 8 : kRadius - lineSize);

	for (int y = MAX(rect[1], 0); y < MIN<int>(rect[3], _surface->h); y++) {
		for (int x = MAX(rect[0], 0); x < MIN<int>(rect[2], _surface->w); x++) {
			const int innerX = x - rect[0] - lineSize, innerY = y - rect[1] - lineSize;
			const bool isOuter = outer.contains(x - rect[0], y - rect[1]), isInner = inner.contains(innerX, innerY);

			// In D11 for Windows the corners of the inner shape can be outside
			if (lineSize && isOuter != isInner)
				storePixel(x, y, linePixel);
			else if (fillPixel && filled.contains(innerX, innerY))
				storePixel(x, y, *fillPixel);
		}
	}

	setModified();
}

// With a square pen, which is right of and below the points. Each row goes on to
// where the next one starts.
void ImageObject::drawMacLine(int x1, int y1, int x2, int y2, int lineSize, uint32 pixel) {
	if (y1 > y2) {
		SWAP(x1, x2);
		SWAP(y1, y2);
	}

	const int dx = x2 - x1, dy = y2 - y1;
	const int64 slope = dy ? (int64)dx * 65536 / dy : 0;
	const bool isSteep = dy && slope >= -65536 && slope < 65536;
	int64 start = ((int64)x1 << 16) + 32768 - slope + (slope >> 1);
	for (int i = 0; i <= dy; i++) {
		const int64 end = start + slope;
		int left, right;
		if (isSteep) {
			left = right = (int)(end >> 16);
		} else if (dx >= 0) {
			left = (int)(start >> 16);
			right = (int)(end >> 16) - 1;
		} else {
			left = (int)(end >> 16) + 1;
			right = (int)(start >> 16);
		}

		if (i == 0)
			(dx >= 0 ? left : right) = x1;
		if (i == dy)
			(dx >= 0 ? right : left) = x2;
		if (isSteep && (i == 0 || i == dy))
			left = right = i ? x2 : x1;

		fill(left, y1 + i, right + lineSize, y1 + i + lineSize, pixel);
		start = end;
	}
}

// The line is between two corners of the rectangle, and inside of it
void ImageObject::drawLine(const int *rect, int lineSize, uint32 pixel) {
	if (lineSize <= 0)
		return;

	const int before = lineSize / 2, after = lineSize - before;
	const bool isLeft = rect[0] > rect[2], isUp = rect[1] > rect[3];
	const int x1 = rect[0] + (isLeft ? -after : before), x2 = rect[2] + (isLeft ? before : -after);
	const int y1 = rect[1] + (isUp ? -after : before), y2 = rect[3] + (isUp ? before : -after);
	const int dx = x2 - x1, dy = y2 - y1;

	if (isMac()) {
		drawMacLine(x1 - before, y1 - before, x2 - before, y2 - before, lineSize, pixel);
	} else if (lineSize == 1) {
		const int count = MAX(ABS(dx), ABS(dy));
		for (int i = 0; i <= count; i++) {
			const int x = x1 + (count ? divideRounded((int64)i * dx, count) : 0);
			const int y = y1 + (count ? divideRounded((int64)i * dy, count) : 0);
			if (x >= 0 && x < _surface->w && y >= 0 && y < _surface->h)
				storePixel(x, y, pixel);
		}
	} else {
		// A round pen. The sizes are fitted to the lines of Windows.
		const double radius = lineSize / 2.0 + (lineSize <= 4 ? 0.1 : 0);
		const double endRadius = lineSize / 2.0 - 0.35;
		const double length = (double)dx * dx + (double)dy * dy;
		for (int y = MAX(MIN(rect[1], rect[3]), 0); y < MIN<int>(MAX(rect[1], rect[3]), _surface->h); y++) {
			for (int x = MAX(MIN(rect[0], rect[2]), 0); x < MIN<int>(MAX(rect[0], rect[2]), _surface->w); x++) {
				const double t = length ? CLIP<double>(((double)(x - x1) * dx + (double)(y - y1) * dy) / length, 0, 1) : 0;
				if (hypot(x - x1 - t * dx, y - y1 - t * dy) <= (t > 0 && t < 1 ? radius : endRadius))
					storePixel(x, y, pixel);
			}
		}
	}

	setModified();
}

// Starts with the row below. The one of the point itself is only filled if it is
// reached from there, as in Director.
void ImageObject::floodFill(int x, int y, uint32 pixel) {
	struct Span {
		int y, left, right, dy;	// The filled one, and the direction to go on
	};

	// All the pixels which are set get an alpha of 0
	const uint32 kColorMask = isIndexed() ? 0xffffffff : 0xffffff;
	pixel &= kColorMask;
	const auto getColor = [&](int px, int py) {
		uint32 color = 0;
		getPixel(px, py, color);
		return color & kColorMask;
	};

	uint32 oldPixel;
	if (!getPixel(x, y, oldPixel))
		return;

	oldPixel &= kColorMask;
	storePixel(x, y, pixel);
	const bool isSame = getColor(x, y) == oldPixel;
	storePixel(x, y, oldPixel);
	if (isSame)
		return;

	const auto isOld = [&](int px, int py) {
		return px >= 0 && px < _surface->w && py >= 0 && py < _surface->h && getColor(px, py) == oldPixel;
	};

	Common::Array<Span> spans;
	spans.push_back({ y, x, x, 1 });

	while (!spans.empty()) {
		const Span span = spans.back();
		spans.pop_back();
		const int row = span.y + span.dy;
		for (int i = span.left; i <= span.right; i++) {
			if (!isOld(i, row))
				continue;

			int left = i, right = i;
			while (i == span.left && isOld(left - 1, row))
				left--;
			while (isOld(right + 1, row))
				right++;
			for (int j = left; j <= right; j++)
				storePixel(j, row, pixel);

			spans.push_back({ row, left, right, span.dy });
			if (left < span.left)
				spans.push_back({ row, left, span.left - 1, -span.dy });
			if (right > span.right)
				spans.push_back({ row, span.right + 1, right, -span.dy });
			i = right;
		}
	}

	setModified();
}

} // End of namespace Director
