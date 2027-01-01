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
#include "graphics/surface.h"

#include "director/flash/raster.h"

namespace Director {

namespace Flash {

void Transform::concat(Transform next) {
	next.xx = roundTo(next.xx);
	next.xy = roundTo(next.xy);
	next.yx = roundTo(next.yx);
	next.yy = roundTo(next.yy);

	const Transform old = *this;
	xx = roundTo(old.xx * next.xx) + roundTo(old.yx * next.xy);
	xy = roundTo(old.xy * next.xx) + roundTo(old.yy * next.xy);
	yx = roundTo(old.xx * next.yx) + roundTo(old.yx * next.yy);
	yy = roundTo(old.xy * next.yx) + roundTo(old.yy * next.yy);
	dx = roundTo(old.dx * next.xx, 1) + roundTo(old.dy * next.xy, 1) + next.dx;
	dy = roundTo(old.dx * next.yx, 1) + roundTo(old.dy * next.yy, 1) + next.dy;
}

Common::Point32 Transform::apply(const Common::Point32 &point, int limit) const {
	return Common::Point32(limitPlace(roundTo(xx * point.x, 1) + roundTo(xy * point.y, 1) + dx, limit),
		limitPlace(roundTo(yx * point.x, 1) + roundTo(yy * point.y, 1) + dy, limit));
}

int Transform::getThickness(int width) const {
	const double x = (xx + xy) * width, y = (yx + yy) * width, thickness = hypot(x, y) * M_SQRT1_2;
	// More than the largest picture has, NaN also becomes this
	return !width ? 0 : thickness < kMaxPlace ? MAX((int)round(thickness), 1) : kMaxPlace;
}

Transform Transform::getInverse() const {
	const double size = xx * yy - xy * yx;
	if (!size)
		return Transform();
	Transform result(roundTo(yy / size), roundTo(-yx / size), roundTo(-xy / size), roundTo(xx / size));
	result.dx = -roundTo(result.xx * dx, 1) - roundTo(result.xy * dy, 1);
	result.dy = -roundTo(result.yx * dx, 1) - roundTo(result.yy * dy, 1);
	return result;
}

bool ColorTransform::isIdentity() const {
	for (int i = 0; i < 4; i++)
		if (factors[i] != 256 || sums[i])
			return false;
	return true;
}

void ColorTransform::concat(const ColorTransform &inner) {
	for (int i = 0; i < 4; i++) {
		sums[i] += factors[i] * inner.sums[i] >> 8;
		factors[i] = factors[i] * inner.factors[i] >> 8;
	}
}

uint32 ColorTransform::apply(uint32 color) const {
	uint32 result = 0;
	for (int i = 0; i < 4; i++)
		result = result << 8 | CLIP(((int)(color >> (24 - i * 8) & 0xff) * factors[i] >> 8) + sums[i], 0, 255);
	return result;
}

static uint32 premultiply(uint32 color) {
	const uint32 alpha = color >> 24;
	if (alpha == 255)
		return color;
	return alpha << 24 | (((color & 0xff00ff) * (alpha + 1) >> 8) & 0xff00ff) | (((color & 0xff00) * (alpha + 1) >> 8) & 0xff00);
}

static uint32 blend(uint32 color, uint32 background) {
	const uint32 part = 256 - (color >> 24);
	return color + (((background & 0xff00ff) * part >> 8) & 0xff00ff) + (((background >> 8 & 0xff00ff) * part) & 0xff00ff00);
}

int fastDistance(const Common::Point32 &a, const Common::Point32 &b) {
	const int dx = ABS(a.x - b.x), dy = ABS(a.y - b.y);
	return dx + dy - (MIN(dx, dy) >> 1);
}

void divide(const ShapeSegment &segment, ShapeSegment &first, ShapeSegment &second) {
	const Common::Point32 a = average(segment.from, segment.control), b = average(segment.control, segment.to);
	first = makeSegment(segment.from, a, average(a, b), segment.isLine);
	second = makeSegment(first.to, b, segment.to, segment.isLine);
}

static Common::Point32 getBetween(const Common::Point32 &from, const Common::Point32 &to, int part) {
	return Common::Point32(from.x + multiplyFixed(to.x - from.x, part), from.y + multiplyFixed(to.y - from.y, part));
}

// Where part is one of 65536
static void divide(const ShapeSegment &segment, int part, ShapeSegment &first, ShapeSegment &second) {
	const Common::Point32 a = getBetween(segment.from, segment.control, part), b = getBetween(segment.control, segment.to, part);
	first = makeSegment(segment.from, a, getBetween(a, b, part), segment.isLine);
	second = makeSegment(first.to, b, segment.to, segment.isLine);
}

void Raster::addEdge(const ShapeSegment &source, Edge edge, int depth) {
	ShapeSegment segment = source;
	const bool isUp = segment.from.y > segment.to.y;
	if (isUp)
		SWAP(segment.from, segment.to);
	const Common::Point32 &from = segment.from, &to = segment.to;
	Common::Point32 &control = segment.control;

	if (!segment.isLine && depth < 16) {
		ShapeSegment first, second;
		bool isSplit = false;
		if (control.y < from.y && from.y - control.y < 3) {
			control.y = from.y;
		} else if (control.y > to.y && control.y - to.y < 3) {
			control.y = to.y;
		} else if (control.y < from.y || control.y > to.y) {
			divide(source, divideFixed(source.from.y - source.control.y, source.from.y - 2 * source.control.y + source.to.y), first, second);
			isSplit = true;
		} else if (to.y - from.y > 256) {
			divide(source, first, second);
			isSplit = true;
		}

		if (isSplit) {
			addEdge(first, edge, depth + 1);
			addEdge(second, edge, depth + 1);
			return;
		}
	}

	// Curves which are nearly straight become lines
	if (!segment.isLine && fastDistance(average(from, to), control) <= 1)
		segment.isLine = true;

	const int rows = _edges.size();
	const int top = MAX<int>(from.y, 0), bottom = MIN<int>(to.y, rows);
	if (from.y >= to.y || top >= bottom)
		return;

	if (isUp)
		edge.direction = -edge.direction;

	if (segment.isLine) {
		const int slope = (int)((int64)(to.x - from.x) * 65536 / (to.y - from.y));
		for (int y = top; y < bottom; y++) {
			edge.x = from.x + (int)(((int64)slope * (y - from.y) + 0x8000) >> 16);
			_edges[y].push_back(edge);
		}

		return;
	}

	// The curve is walked in steps of half a row. The original changes the direction after each step,
	// so all curves are a bit too round. Positions have 16 bits of fraction, steps 24.
	int steps = (to.y - from.y) * 2;
	const int step = (1 << 24) / steps;
	const int64 square = ((int64)step * step + (1 << 23)) >> 24;
	int64 stepX = 2LL * (control.x - from.x) * step, stepY = 2LL * (control.y - from.y) * step;
	const int64 changeX = 2LL * (from.x - 2 * control.x + to.x) * square, changeY = 2LL * (from.y - 2 * control.y + to.y) * square;
	int64 x = (int64)from.x << 16, y = (int64)from.y << 16;
	for (int row = from.y; row < bottom; row++) {
		const int64 previousX = x, previousY = y, rowY = (int64)row << 16;

		while (y < rowY && steps-- >= 0) {
			y += stepY >> 8;
			stepY += changeY;
			x += stepX >> 8;
			stepX += changeX;
		}

		if (row < top)
			continue;

		int64 exactX = x;
		if (_scale == 1 && y != previousY)
			exactX += (rowY - y) * (x - previousX) / (y - previousY);
		edge.x = (int)((exactX + 0x8000) >> 16);
		_edges[row].push_back(edge);
	}
}

// Degrees with 16 bits of fraction
static int getAngle(const Common::Point32 &point, const Common::Point32 &center) {
	return (int)round(atan2((double)point.y - center.y, (double)point.x - center.x) * 180 / M_PI * 65536);
}

static Common::Point32 getPolar(const Common::Point32 &center, int length, int angle) {
	const double turn = angle / 65536.0 * M_PI / 180;
	return Common::Point32(center.x + multiplyFixed(length, (int)round(cos(turn) * 65536)), center.y + multiplyFixed(length, (int)round(sin(turn) * 65536)));
}

void Raster::addJoin(const Common::Point32 &from, const Common::Point32 &to, const Common::Point32 &center) {
	const int kDegree = 1 << 16;
	if (_thickness > 3 && fastDistance(from, to) > 4) {
		int angle = getAngle(from, center), delta = angle - getAngle(to, center);
		if (delta < 0)
			delta += 360 * kDegree;

		if (delta > kDegree && delta <= 180 * kDegree) {
			const int count = MAX((delta + 44 * kDegree) / (45 * kDegree), 1), step = -delta / count;
			const int length = divideFixed(_thickness / 2, (int)round(cos(step / 131072.0 * M_PI / 180) * 65536));
			angle += step >> 1;

			Common::Point32 anchor = from, control = getPolar(center, length, angle);
			for (int i = 0; i < count; i++) {
				angle += step;
				const Common::Point32 following = getPolar(center, length, angle), next = i == count - 1 ? to : average(control, following);
				addEdge(makeSegment(anchor, control, next), _lineEdge);
				anchor = next;
				control = following;
			}

			return;
		}
	}

	addLine(from, to);
}

void Raster::addSides(const Common::Point32 &center, const Common::Point32 &nextCenter, const ShapeSegment &left, const ShapeSegment &right) {
	addEdge(makeSegment(left.to, left.control, left.from, left.isLine), _lineEdge);
	addEdge(right, _lineEdge);

	if (!_isStarted) {
		_isStarted = true;
		_start = center;
		_startLeft = left.from;
		_startRight = right.from;
	} else {
		addJoin(left.from, _lastLeft, _last);
		addJoin(_lastRight, right.from, _last);
	}

	_last = nextCenter;
	_lastLeft = left.to;
	_lastRight = right.to;
}

static int getLength(const Common::Point32 &vector) {
	return (int)round(hypot(vector.x, vector.y));
}

// To the left of a line, with the given length
static Common::Point32 getNormal(const Common::Point32 &from, const Common::Point32 &to, int length) {
	const Common::Point32 normal(to.y - from.y, from.x - to.x);
	const int factor = divideFixed(length, getLength(normal));
	return Common::Point32(multiplyFixed(normal.x, factor), multiplyFixed(normal.y, factor));
}

// The curve beside another one, between new ends
static ShapeSegment moveCurve(const ShapeSegment &source, const Common::Point32 &from, const Common::Point32 &to) {
	if (source.isLine)
		return makeSegment(from, from, to, true);
	const Common::Point32 v1 = source.control - source.from, v2 = source.control - source.to;
	const int size = getLength(source.to - source.from), ratio = size ? divideFixed(getLength(to - from), size) : 1 << 16;
	const bool isFirst = fastDistance(v1, Common::Point32()) > fastDistance(v2, Common::Point32());
	const Common::Point32 &offset = isFirst ? v1 : v2;
	return makeSegment(from, (isFirst ? from : to) + Common::Point32(multiplyFixed(offset.x, ratio), multiplyFixed(offset.y, ratio)), to);
}

void Raster::strokeThick(const ShapeSegment &segment, int depth) {
	const int bend = fastDistance(segment.control, average(segment.from, segment.to));
	if (!segment.isLine && depth < 5 && bend > 6 && 2 * bend > fastDistance(segment.from, segment.to)) {
		ShapeSegment first, second;
		divide(segment, first, second);
		strokeThick(first, depth + 1);
		strokeThick(second, depth + 1);
		return;
	}

	const Common::Point32 &from = segment.from, &to = segment.to;
	const Common::Point32 control1 = segment.control == from ? to : segment.control;
	const Common::Point32 control2 = segment.control == to ? from : segment.control;
	const Common::Point32 normal1 = getNormal(from, control1, _thickness / 2);
	const Common::Point32 normal2 = segment.isLine ? normal1 : getNormal(control2, to, _thickness / 2);
	addSides(from, to, moveCurve(segment, from + normal1, to + normal2), moveCurve(segment, from - normal1, to - normal2));
}

static int getSign(int value) {
	return value > 0 ? 1 : (value < 0 ? -1 : 0);
}

// Up to 3 points wide. They are moved along the rows or columns only
void Raster::strokeThin(const ShapeSegment &segment, int depth) {
	const Common::Point32 &from = segment.from, &control = segment.control, &to = segment.to;
	if (!segment.isLine && depth < 16 && fastDistance(control, average(from, to)) > 2) {
		const Common::Point32 a = control - from, b = to - control;
		if ((ABS(a.y) > ABS(a.x)) != (ABS(b.y) > ABS(b.x)) || getSign(a.x) * getSign(b.x) < 0 || getSign(a.y) * getSign(b.y) < 0) {
			ShapeSegment first, second;
			divide(segment, first, second);
			strokeThin(first, depth + 1);
			strokeThin(second, depth + 1);
			return;
		}
	}

	const bool isSteep = ABS(to.y - from.y) > ABS(to.x - from.x);
	const int sign = isSteep ? getSign(to.y - from.y) : getSign(from.x - to.x);
	int left = sign, right = -sign * (_thickness == 3 ? 2 : 1);
	if (_thickness == 1) {
		left = MAX(sign, 0);
		right = MAX(-sign, 0);
	}

	ShapeSegment sides[2] = { segment, segment };
	for (int i = 0; i < 2; i++) {
		const int distance = i ? right : left;
		const Common::Point32 offset(isSteep ? distance : 0, isSteep ? 0 : distance);
		sides[i].from += offset;
		sides[i].control += offset;
		sides[i].to += offset;
	}

	addSides(from, to, sides[0], sides[1]);
}

void Raster::addStroke(const ShapeCurve &curve, int width, uint paint) {
	_lineEdge.paints[0] = paint;
	_thickness = MAX(width, _scale);
	_isStarted = false;

	for (auto &it : curve) {
		if (it.from == it.to && (it.isLine || it.control == it.from))
			continue;

		if (_thickness <= 3) {
			strokeThin(it);
			continue;
		}

		ShapeSegment segment = it;
		if (_scale == 4 && it.isLine && (_thickness == 4 || _thickness == 8 || _thickness == 12)) {
			// Horizontal and vertical lines lie on whole pixels
			const int offset = _thickness == 8 ? 2 : 0, middle = _thickness == 8 ? 0 : 2;
			if (it.from.x == it.to.x && ABS(it.from.y - it.to.y) > 12)
				segment.from.x = segment.to.x = ((it.from.x + offset) & ~3) + middle;
			else if (it.from.y == it.to.y && ABS(it.from.x - it.to.x) > 12)
				segment.from.y = segment.to.y = ((it.from.y + offset) & ~3) + middle;
		}

		strokeThick(segment);
	}

	if (_isStarted) {
		// The open ends are round
		const bool isClosed = _start == _last;
		addJoin(_startLeft, isClosed ? _lastLeft : _startRight, _start);
		addJoin(_lastRight, isClosed ? _startRight : _lastLeft, _last);
	}
}

uint Raster::addPaint(const Paint &paint) {
	_paints.push_back(paint);
	_paints.back().mask = _mask;
	return _paints.size() - 1;
}

uint Raster::addColor(uint32 color) {
	Paint paint;
	paint.color = premultiply(color);
	paint.isOpaque = color >> 24 == 255;
	return addPaint(paint);
}

uint Raster::addBitmap(const Bitmap &bitmap, const Common::SWFFillStyle &style, const Transform &toPicture, const ColorTransform &colors, bool isSmooth) {
	Paint paint;
	paint.type = Paint::kBitmap;
	paint.bitmap = &bitmap;
	paint.colors = colors;
	paint.isOpaque = !bitmap.hasAlpha && colors.factors[0] >= 256 && colors.sums[0] >= 0;
	paint.toPaint = getInverse(toPicture, style.matrix, 65536);
	paint.isClipped = style.type & 1;

	// Only the width counts for that
	const int scaleX = (int)(paint.toPaint.xx * 65536), skew = (int)(paint.toPaint.yx * 65536);
	const bool isPlain = ((ABS(scaleX) + 0xf) & ~0x1f) == 65536 && !skew && !paint.toPaint.xy;
	paint.isSmooth = isSmooth && _scale > 1 && !(style.type & 2) && !isPlain;

	return addPaint(paint);
}

uint Raster::addMask() {
	Paint paint;
	paint.type = Paint::kMask;
	return addPaint(paint);
}

// From pixels to a gradient or bitmap, with this number of steps for each
Transform Raster::getInverse(const Transform &toPicture, const Common::SWFMatrix &matrix, int steps) const {
	Transform toPixels = toPicture, fill = matrix;
	toPixels.concat(Transform(1.0 / _scale, 0, 0, 1.0 / _scale));
	toPixels.dx *= steps;
	toPixels.dy *= steps;
	fill.dx *= steps;
	fill.dy *= steps;
	fill.concat(toPixels);
	return fill.getInverse();
}

uint Raster::addGradient(const Common::SWFFillStyle &style, const Transform &toPicture, const ColorTransform &colors) {
	Paint paint;
	if (style.stops.empty())
		return addPaint(paint);

	paint.type = style.type == Common::SWFFillStyle::kLinearGradient ? Paint::kLinearGradient : Paint::kRadialGradient;
	paint.toPaint = getInverse(toPicture, style.matrix, 256);

	paint.isOpaque = true;
	uint next = 1;
	int from = 0, to = style.stops[0].ratio;
	uint32 fromColor = colors.apply(style.stops[0].color), toColor = fromColor;
	for (int i = 0; i <= 256; i++) {
		if (i > to) {
			from = to;
			fromColor = toColor;
			to = 256;

			if (next < style.stops.size()) {
				to = style.stops[next].ratio;
				toColor = colors.apply(style.stops[next].color);
				next++;
			}
		}

		uint32 color = fromColor;
		if (to > from) {
			color = 0;
			for (int shift = 24; shift >= 0; shift -= 8)
				color |= (((to - i) * (int)(fromColor >> shift & 0xff) + (i - from) * (int)(toColor >> shift & 0xff)) / (to - from) & 0xff) << shift;
		}

		paint.isOpaque &= color >> 24 == 255;
		paint.ramp.push_back(premultiply(color));
	}

	return addPaint(paint);
}

uint32 Raster::getBitmapColor(const Paint &paint, const Common::Point32 &place) {
	uint32 color = paint.isSmooth ? paint.bitmap->getSmoothPixel(place, paint.isClipped) : paint.bitmap->getPixel(place.x >> 16, place.y >> 16, paint.isClipped);
	const uint32 alpha = color >> 24;
	if (paint.colors.isIdentity() || !alpha)
		return color;
	if (paint.isOpaque)
		return paint.colors.apply(color);

	const uint32 factor = 256 * 255 / alpha;
	uint32 plain = alpha;
	for (int shift = 16; shift >= 0; shift -= 8)
		plain = plain << 8 | MIN<uint32>((color >> shift & 0xff) * factor >> 8, 255);

	return premultiply(paint.colors.apply(plain));
}

// 1 behind the bitmap in this direction, -1 elsewhere outside, or 0
static int getSide(int place, double step, int size) {
	const bool isAfter = place >> 16 >= size;
	return !isAfter && place >= 0 ? 0 : isAfter ? (step > 0 ? 1 : -1) : (step < 0 ? 1 : -1);
}

void Raster::getSides(const Paint &paint, const Common::Point32 &place, int &sideX, int &sideY) {
	sideX = getSide(place.x, paint.toPaint.xx, paint.bitmap->width - paint.isSmooth);
	sideY = getSide(place.y, paint.toPaint.yx, paint.bitmap->height - paint.isSmooth);
}

uint32 Raster::getColor(Paint &paint, int x, int y, int first) const {
	if (paint.type == Paint::kColor)
		return paint.color;

	if (paint.row.empty()) {
		paint.row.resize(_width / _scale);
		paint.rowNumbers.resize(_width / _scale, -1);
	}

	if (paint.rowNumbers[x] == y)
		return paint.row[x];

	const int shift = paint.type == Paint::kBitmap ? 16 : 8;
	Common::Point32 place = paint.toPaint.apply(Common::Point32(x << shift, y << shift), 0x7fffffff);
	if (paint.type == Paint::kBitmap) {
		// Where a row leaves a clipped bitmap the original is one step ahead, but not if it has never been in it
		if (paint.isClipped) {
			const Common::Point32 next = place + Common::Point32((int)(paint.toPaint.xx * 65536), (int)(paint.toPaint.yx * 65536));
			int sideX, sideY, firstX, firstY;
			getSides(paint, next, sideX, sideY);
			getSides(paint, paint.toPaint.apply(Common::Point32(first << 16, y << 16), 0x7fffffff), firstX, firstY);
			if (sideX + sideY > 0 && firstX <= 0 && firstY <= 0)
				place = next;
		}

		paint.rowNumbers[x] = y;
		return paint.row[x] = getBitmapColor(paint, place);
	}

	const int index = paint.type == Paint::kLinearGradient ? (place.x >> 15) + 128 : (int)hypot(place.x >> 14, place.y >> 14);
	paint.rowNumbers[x] = y;

	return paint.row[x] = paint.ramp[CLIP(index, 0, 256)];
}

void Raster::togglePaint(uint index, int direction) {
	int &visible = _paints[index].visible;
	const bool wasVisible = visible != 0;
	visible = direction ? visible + direction : !visible;
	if (wasVisible == (visible != 0))
		return;

	uint place = 0;
	while (place < _active.size() && _active[place] > index)
		place++;
	if (visible)
		_active.insert_at(place, index);
	else
		_active.remove_at(place);
}

bool Raster::isMasked(const Paint &paint) const {
	for (uint mask = paint.mask; mask; mask = _paints[mask].mask)
		if (!_paints[mask].visible)
			return true;
	return paint.type == Paint::kMask;
}

// Adds the same paints for a part of a row to the sums of its pixels
void Raster::addSpan(int left, int right, int y, Common::Array<uint32> &sums) {
	bool isPlain = true;
	Common::Array<Paint *> stack;	// Down to the first opaque one
	for (uint i = 0; i < _active.size(); i++) {
		Paint &paint = _paints[_active[i]];
		if (isMasked(paint))
			continue;

		stack.push_back(&paint);
		isPlain &= paint.type == Paint::kColor;
		if (paint.isOpaque)
			break;
	}

	if (stack.empty())
		return;

	uint32 color = 0;
	bool isKnown = false;
	for (int x = left; x < right;) {
		const int pixel = x / _scale, end = MIN((pixel + 1) * _scale, right);
		if (!isKnown || !isPlain) {
			color = getColor(*stack.back(), pixel, y, left / _scale);
			for (int i = (int)stack.size() - 2; i >= 0; i--)
				color = blend(getColor(*stack[i], pixel, y, left / _scale), color);
			isKnown = true;
		}

		for (int i = 0; i < 4; i++)
			sums[pixel * 4 + i] += (color >> (24 - i * 8) & 0xff) * (end - x);
		x = end;
	}
}

bool Raster::takeHit(int x, int y) {
	if (y >= 0 && y < (int)_edges.size()) {
		for (const Edge &edge : _edges[y])
			for (int i = 0; i < 2; i++)
				if (edge.x <= x && edge.paints[i])
					togglePaint(edge.paints[i], edge.direction);
	}

	const bool isHit = !_active.empty();
	for (auto &row : _edges)
		row.clear();
	_active.clear();
	_paints.clear();
	_paints.resize(1);

	return isHit;
}

void Raster::draw(Graphics::Surface &picture, uint32 background) {
	const bool isTransparent = background >> 24 != 255;
	const int width = MIN<int>(picture.w, _width / _scale), height = MIN<int>(picture.h, _edges.size() / _scale), points = _scale * _scale;
	Common::Array<uint32> sums;
	for (int y = 0; y < height; y++) {
		sums.clear();
		sums.resize(width * 4);

		for (int part = 0; part < _scale; part++) {
			Common::Array<Edge> &edges = _edges[y * _scale + part];
			Common::sort(edges.begin(), edges.end(), isLeft);

			int left = 0;
			for (const Edge &edge : edges) {
				const int right = MIN(edge.x, width * _scale);
				if (right > left) {
					addSpan(left, right, y, sums);
					left = right;
				}

				for (int i = 0; i < 2; i++)
					if (edge.paints[i])
						togglePaint(edge.paints[i], edge.direction);
			}

			// Damaged shapes can be open
			for (uint i = 0; i < _active.size(); i++)
				_paints[_active[i]].visible = 0;
			_active.clear();
		}

		for (int x = 0; x < width; x++) {
			const uint32 *sum = &sums[x * 4];
			uint32 color = (sum[0] / points) << 24 | (sum[1] / points) << 16 | (sum[2] / points) << 8 | sum[3] / points;
			if (!isTransparent) {
				color = blend(color, background);
			} else if (sum[0]) {
				color &= 0xff000000;
				for (int i = 1; i < 4; i++)
					color |= MIN<uint32>((sum[i] * 255 + sum[0] / 2) / sum[0], 255) << (24 - i * 8);
			}

			picture.setPixel(x, y, picture.format.ARGBToColor(color >> 24, color >> 16 & 0xff, color >> 8 & 0xff, color & 0xff));
		}
	}
}

} // End of namespace Flash

} // End of namespace Director
