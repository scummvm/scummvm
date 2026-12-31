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

#include "graphics/macgui/macwindowmanager.h"
#include "graphics/surface.h"

#include "director/director.h"
#include "director/channel.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/window.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-values.h"
#include "director/lingo/xtras-cast/vectorshapextra.h"

/**************************************************
 *
 * USED IN:
 * Standard Director Xtra
 *
 **************************************************/

/*
Cast member #vectorShape (since D8) and its sprites. Values stand as default (allowed values).

Member properties. Those with * the sprite has as well, for itself alone.
- vertexList []: entries [#vertex: point, #handle1: point, #handle2: point], the handles belong to the points and can be
  left out. An entry [#newCurve] begins another curve. curve[n] (since D8.5) and vertex[n] are parts of it, also with .count
- closed 0, strokeWidth 1.0, strokeColor rgb(0, 0, 0), backgroundColor rgb(255, 255, 255)
- fillMode #none (#none #solid #gradient, #member is accepted too but never worked), fillColor rgb(221, 221, 221)
- gradientType #linear (#linear #radial), endColor rgb(255, 0, 0), fillScale 100.0, fillDirection 0.0, fillOffset
  point(0, 0), fillCycles 1 (1 to 7)
- antialias* 1, imageEnabled* 1, directToStage* 0, static* 1 (without effect)
- scaleMode* #autoSize (#showAll #noBorder #exactFit #autoSize #noScale), scale* 100.0, viewScale* 100.0, originMode* #center
  (#center #topLeft #point), originH*, originV*, viewH*, viewV* 0.0. Of the sprite only: originPoint, viewPoint, as points
- defaultRect, defaultRectMode #flash (#fixed #flash), centerRegPoint 1, regPoint, regPointVertex 0 (number of the vertex),
  broadcastProps 1: a changed member also changes its sprites (without effect here)
- Read only: flashRect, image, flashVersion (since D9, 0, in D12 9). commonPlayer #none (since D9, in 10.1 #vectorShape)
Shapes of 2800 pixels and more are not drawn, setting them is an error, "Invalid parameter".

Member methods
- addVertex(before, point [, handle1, handle2]), deleteVertex(n), moveVertex(n, x, y), moveVertexHandle(n, 1 or 2, x, y),
  newCurve(before) (since D8.5), origin(): where point(0, 0) of the vertexes is in the picture
- showProps(), dumpProps(): list of the properties in the message window
- getMedia(), setMedia(handle [, size]), freeMedia(handle): the shape as a block of memory (stubs)

Sprite methods, also as method(sprite n, ...). They are the ones of Flash sprites, a shape is a movie with one frame
- hitTest(point): #normal on the shape, else #background. stageToFlash(point), flashToStage(point)
- showProps(), dumpProps(), and without effect play(), stop(), hold(), rewind(), goToFrame(n), frameReady(n) (1),
  findLabel(label) (0), getFrameLabel(n) ("")
- Nor do the other methods of Flash do anything, see flashxtra.cpp. Of the member these are getError() (0), clearError() and
  stream() (0)

There are no events of its own.
*/

namespace Director {

namespace AssetXtra {

const int kMaxShapeSize = 2800;	// In pixels, larger ones are empty

AssetXtraCastMember *createVectorShape(Cast *cast, uint16 castId, XtraCastMember &source, const AssetInfo *asset) {
	return new VectorShapeCastMember(cast, castId, source, asset);
}

void m_vectorShapeOrigin(int nargs) {
	g_lingo->dropStack(nargs);
	VectorShapeCastMember *member = static_cast<VectorShapeCastMember *>(g_lingo->_state->me.u.obj);
	g_lingo->push(Datum(member->getOrigin()));
}

// About the distance, some rules of the rasterizer depend on this formula
static int fastDistance(const Common::Point32 &a, const Common::Point32 &b) {
	const int dx = ABS(a.x - b.x), dy = ABS(a.y - b.y);
	return dx + dy - (MIN(dx, dy) >> 1);
}

static void divide(const ShapeSegment &segment, ShapeSegment &first, ShapeSegment &second) {
	const Common::Point32 a = average(segment.from, segment.control), b = average(segment.control, segment.to);
	first = makeSegment(segment.from, a, average(a, b), segment.isLine);
	second = makeSegment(first.to, b, segment.to, segment.isLine);
}

static double distanceToLine(const Common::Point32 &from, const Common::Point32 &to, const Common::Point32 &point) {
	const double dx = to.x - from.x, dy = to.y - from.y, length = dx * dx + dy * dy;
	const double u = length ? CLIP(((point.x - from.x) * dx + (point.y - from.y) * dy) / length, 0.0, 1.0) : 0;
	return hypot(from.x + u * dx - point.x, from.y + u * dy - point.y);
}

static bool isNear(const ShapeSegment &curve, const Common::Point32 &point, double distance) {
	for (int i = 0; i <= 64; i++) {
		const double u = i / 64.0, v = 1 - u;
		const double x = v * v * curve.from.x + 2 * u * v * curve.control.x + u * u * curve.to.x;
		const double y = v * v * curve.from.y + 2 * u * v * curve.control.y + u * u * curve.to.y;
		if (hypot(x - point.x, y - point.y) < distance)
			return true;
	}
	return false;
}

// Shapes are drawn with quadratic curves, which may be up to a pixel away from the cubic ones
static void addCubic(ShapeCurve &curve, const Common::Point32 *points, int maxCount) {
	const int kMaxError = kTwips;
	const Common::Point32 &from = points[0], &to = points[3];
	if (ABS(points[1].x - from.x) <= kMaxError && ABS(points[1].y - from.y) <= kMaxError) {
		curve.push_back(makeSegment(from, points[2], to));
		return;
	}
	if (ABS(points[2].x - to.x) <= kMaxError && ABS(points[2].y - to.y) <= kMaxError) {
		curve.push_back(makeSegment(from, points[1], to));
		return;
	}
	if (distanceToLine(from, to, points[1]) < kMaxError && distanceToLine(from, to, points[2]) < kMaxError) {
		curve.push_back(makeSegment(from, from, to, true));
		return;
	}

	Common::Point32 a[4], b[4];
	const Common::Point32 middle = average(points[1], points[2]);
	a[0] = from;
	a[1] = average(from, points[1]);
	a[2] = average(a[1], middle);
	b[3] = to;
	b[2] = average(points[2], to);
	b[1] = average(middle, b[2]);
	a[3] = b[0] = average(a[2], b[1]);

	// The control point is where the tangents meet
	const Common::Point32 d1(points[1].x - from.x, points[1].y - from.y), d2(points[2].x - to.x, points[2].y - to.y);
	const double denominator = (double)d1.y * d2.x - (double)d1.x * d2.y;
	if (denominator) {
		const double u = ((double)d2.y * (from.x - to.x) - (double)d2.x * (from.y - to.y)) / denominator;
		const double v = ((double)d1.y * (from.x - to.x) - (double)d1.x * (from.y - to.y)) / denominator;
		if (u >= 0 && u <= 10 && v >= 0 && v <= 10) {
			const ShapeSegment segment = makeSegment(from, Common::Point32((int)round(from.x + u * d1.x), (int)round(from.y + u * d1.y)), to);
			if (isNear(segment, a[3], kMaxError)) {
				curve.push_back(segment);
				return;
			}
		}
	}

	if (maxCount > 1) {
		const uint count = curve.size();
		addCubic(curve, a, maxCount - 1);
		addCubic(curve, b, maxCount - (int)(curve.size() - count));
	} else {
		curve.push_back(makeSegment(from, from, to, true));
	}
}

// Finds which parts of the pixels are inside of a shape and its outline. Smooth pictures have
// 4 x 4 points for each pixel, and all coordinates are in these.
class ShapeRaster {
public:
	enum {
		kFill = 1,
		kLine = 2
	};

	ShapeRaster(int width, int height, int scale) : _width(width * scale), _scale(scale) {
		_edges[0].resize(height * scale);
		_edges[1].resize(height * scale);
	}

	void addFill(const ShapeSegment &segment) { addEdge(0, segment); }
	void addStroke(const ShapeCurve &curve, int width);
	void getRow(int y, Common::Array<byte> &row);

private:
	struct Edge {
		int x;
		int direction;
	};

	static bool isLeft(const Edge &a, const Edge &b) { return a.x < b.x; }

	void addEdge(int layer, const ShapeSegment &segment, int depth = 0);
	void addLine(const Common::Point32 &from, const Common::Point32 &to) { addEdge(1, makeSegment(from, from, to, true)); }
	void addJoin(const Common::Point32 &from, const Common::Point32 &to, const Common::Point32 &center);
	void addSides(const Common::Point32 &center, const Common::Point32 &nextCenter, const ShapeSegment &left, const ShapeSegment &right);
	void strokeThick(const ShapeSegment &segment, int depth = 0);
	void strokeThin(const ShapeSegment &segment, int depth = 0);

	int _width, _scale;
	Common::Array<Common::Array<Edge> > _edges[2];	// Of the fill and the line, for each row

	int _thickness = 0;
	bool _isStarted = false;
	Common::Point32 _start, _startLeft, _startRight, _last, _lastLeft, _lastRight;
};

void ShapeRaster::addEdge(int layer, const ShapeSegment &source, int depth) {
	ShapeSegment segment = source;
	int direction = 1;
	if (segment.from.y > segment.to.y) {
		SWAP(segment.from, segment.to);
		direction = -1;
	}
	const Common::Point32 &from = segment.from, &to = segment.to;
	Common::Point32 &control = segment.control;

	if (!segment.isLine) {
		double split = 0;
		if (control.y < from.y && from.y - control.y < 3)
			control.y = from.y;
		else if (control.y > to.y && control.y - to.y < 3)
			control.y = to.y;
		else if (control.y < from.y || control.y > to.y)
			split = (double)(from.y - control.y) / (from.y - 2 * control.y + to.y);
		else if (to.y - from.y > 256)
			split = 0.5;
		if (split && depth < 16) {
			const double x1 = from.x + (control.x - from.x) * split, x2 = control.x + (to.x - control.x) * split;
			const double y1 = from.y + (control.y - from.y) * split, y2 = control.y + (to.y - control.y) * split;
			const Common::Point32 middle((int)round(x1 + (x2 - x1) * split), (int)round(y1 + (y2 - y1) * split));
			ShapeSegment first = makeSegment(from, Common::Point32((int)round(x1), (int)round(y1)), middle);
			ShapeSegment second = makeSegment(middle, Common::Point32((int)round(x2), (int)round(y2)), to);
			if (direction < 0) {
				SWAP(first.from, first.to);
				SWAP(second.from, second.to);
			}
			addEdge(layer, first, depth + 1);
			addEdge(layer, second, depth + 1);
			return;
		}
	}

	const int rows = _edges[layer].size();
	const int top = MAX<int>(from.y, 0), bottom = MIN<int>(to.y, rows);
	if (from.y >= to.y || top >= bottom)
		return;

	Edge edge;
	edge.direction = direction;
	if (segment.isLine) {
		const double slope = (double)(to.x - from.x) / (to.y - from.y);
		for (int y = top; y < bottom; y++) {
			edge.x = (int)floor(from.x + slope * (y - from.y) + 0.5);
			_edges[layer][y].push_back(edge);
		}
		return;
	}

	// The curve is walked in steps of half a row. The original changes the direction after each step,
	// so all curves are a bit too round. Positions have 16 bits of fraction, steps 24.
	int steps = (to.y - from.y) * 2;
	const int step = (1 << 24) / steps;
	const int64 square = (int64)step * step >> 24;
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
		_edges[layer][row].push_back(edge);
	}
}

void ShapeRaster::addJoin(const Common::Point32 &from, const Common::Point32 &to, const Common::Point32 &center) {
	if (_thickness > 3 && fastDistance(from, to) > 4) {
		const double angle = atan2((double)from.y - center.y, (double)from.x - center.x) * 180 / M_PI;
		double delta = angle - atan2((double)to.y - center.y, (double)to.x - center.x) * 180 / M_PI;
		if (delta < 0)
			delta += 360;
		if (delta > 1 && delta <= 180) {
			const int count = MAX((int)((delta + 44) / 45), 1);
			const double step = -delta / count, length = _thickness / 2 / cos(step / 2 * M_PI / 180);
			Common::Point32 anchor = from;
			for (int i = 0; i < count; i++) {
				Common::Point32 controls[2];
				for (int j = 0; j < 2; j++) {
					const double turn = (angle + step * (i + j + 0.5)) * M_PI / 180;
					controls[j] = Common::Point32(center.x + (int)round(length * cos(turn)), center.y + (int)round(length * sin(turn)));
				}
				const Common::Point32 next = i == count - 1 ? to : average(controls[0], controls[1]);
				addEdge(1, makeSegment(anchor, controls[0], next));
				anchor = next;
			}
			return;
		}
	}
	addLine(from, to);
}

void ShapeRaster::addSides(const Common::Point32 &center, const Common::Point32 &nextCenter, const ShapeSegment &left, const ShapeSegment &right) {
	addEdge(1, makeSegment(left.to, left.control, left.from, left.isLine));
	addEdge(1, right);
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

// To the left of a line, with the given length
static Common::Point32 getNormal(const Common::Point32 &from, const Common::Point32 &to, int length) {
	const double x = to.y - from.y, y = from.x - to.x, size = hypot(x, y);
	return size ? Common::Point32((int)round(x * length / size), (int)round(y * length / size)) : Common::Point32();
}

// The curve beside another one, between new ends
static ShapeSegment moveCurve(const ShapeSegment &source, const Common::Point32 &from, const Common::Point32 &to) {
	if (source.isLine)
		return makeSegment(from, from, to, true);
	const Common::Point32 length = source.to - source.from, v1 = source.control - source.from, v2 = source.control - source.to;
	const double size = hypot(length.x, length.y), ratio = size ? hypot(to.x - from.x, to.y - from.y) / size : 1;
	const bool isFirst = fastDistance(v1, Common::Point32()) > fastDistance(v2, Common::Point32());
	const Common::Point32 &offset = isFirst ? v1 : v2;
	return makeSegment(from, (isFirst ? from : to) + Common::Point32((int)round(offset.x * ratio), (int)round(offset.y * ratio)), to);
}

void ShapeRaster::strokeThick(const ShapeSegment &segment, int depth) {
	const int bend = fastDistance(segment.control, average(segment.from, segment.to));
	if (!segment.isLine && depth < 5 && bend > 6 && 2 * bend > fastDistance(segment.from, segment.to)) {
		ShapeSegment first, second;
		divide(segment, first, second);
		strokeThick(first, depth + 1);
		strokeThick(second, depth + 1);
		return;
	}

	const Common::Point32 &from = segment.from, &to = segment.to;
	const Common::Point32 control1 = segment.isLine || segment.control == from ? to : segment.control;
	const Common::Point32 control2 = segment.isLine || segment.control == to ? from : segment.control;
	const Common::Point32 normal1 = getNormal(from, control1, _thickness / 2), normal2 = getNormal(control2, to, _thickness / 2);
	addSides(from, to, moveCurve(segment, from + normal1, to + normal2), moveCurve(segment, from - normal1, to - normal2));
}

static int getSign(int value) {
	return value > 0 ? 1 : (value < 0 ? -1 : 0);
}

// Up to 3 points wide. They are moved along the rows or columns only
void ShapeRaster::strokeThin(const ShapeSegment &segment, int depth) {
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

void ShapeRaster::addStroke(const ShapeCurve &curve, int width) {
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

// The fill has holes where curves overlap, the line does not
void ShapeRaster::getRow(int y, Common::Array<byte> &row) {
	row.clear();
	row.resize(_width);
	for (int layer = 0; layer < 2; layer++) {
		Common::Array<Edge> &edges = _edges[layer][y];
		Common::sort(edges.begin(), edges.end(), isLeft);
		int winding = 0;
		for (uint i = 0; i + 1 < edges.size(); i++) {
			winding = layer ? winding + edges[i].direction : !winding;
			if (!winding)
				continue;
			const int right = MIN(edges[i + 1].x, _width);
			for (int x = MAX(edges[i].x, 0); x < right; x++)
				row[x] |= layer ? kLine : kFill;
		}
	}
}

// The original counts in twips, and in parts of 65536 for the matrix. The last pixel depends on its rounding
static double roundPart(double value) {
	return floor(value * 65536 + 0.5) / 65536;
}

static Common::Point32 transformPoint(const double *matrix, double x, double y) {
	return Common::Point32(limitPlace(floor(matrix[0] * x + 0.5) + floor(matrix[1] * y + 0.5) + matrix[4], kMaxPlace),
		limitPlace(floor(matrix[2] * x + 0.5) + floor(matrix[3] * y + 0.5) + matrix[5], kMaxPlace));
}

Datum convertShapePoint(const ShapeView &view, const Common::Rect32 &bounds, const Common::Rect &bbox, const Datum &point, bool isToStage) {
	const int scale = view.isSmooth ? 4 : 1;
	const ShapeTransform transform(view, bounds, scale);
	double matrix[] = { transform.xx, transform.xy, transform.yx, transform.yy, transform.dx, transform.dy };
	for (int i = 0; i < 4; i++)
		matrix[i] = roundPart(roundPart(matrix[i]) / scale);
	for (int i = 4; i < 6; i++)
		matrix[i] = floor(floor(matrix[i] + 0.5) / scale + 0.5);

	const double x = point.u.farr->arr[0].asFloat(), y = point.u.farr->arr[1].asFloat();
	if (isToStage) {
		const Common::Point32 result = transformPoint(matrix, limitPlace(x * kTwips, kMaxPlace), limitPlace(y * kTwips, kMaxPlace));
		return Datum(Common::Point(CLIP<int>(result.x + bbox.left, -0x8000, 0x7fff), CLIP<int>(result.y + bbox.top, -0x8000, 0x7fff)));
	}
	const double size = matrix[0] * matrix[3] - matrix[1] * matrix[2];
	if (!size)
		return Datum(Common::Point());
	double inverse[] = { roundPart(matrix[3] / size), roundPart(-matrix[1] / size), roundPart(-matrix[2] / size), roundPart(matrix[0] / size), 0, 0 };
	const Common::Point32 offset = transformPoint(inverse, matrix[4], matrix[5]);
	inverse[4] = -offset.x;
	inverse[5] = -offset.y;
	const Common::Point32 result = transformPoint(inverse, x - bbox.left, y - bbox.top);
	return Datum(Common::Point(CLIP<int>(result.x / kTwips, -0x8000, 0x7fff), CLIP<int>(result.y / kTwips, -0x8000, 0x7fff)));
}

// The sprites have the methods of Flash movies
static VectorShapeCastMember *getSpriteShape(const Datum &sprite, Channel *&channel) {
	channel = sprite.type == SPRITEREF ? g_director->getCurrentMovie()->getScore()->getChannelById(sprite.u.i) : nullptr;
	return channel ? dynamic_cast<VectorShapeCastMember *>(channel->_sprite->_cast) : nullptr;
}

static void convertPoint(bool isToStage) {
	const Datum point = g_lingo->pop();
	Channel *channel;
	VectorShapeCastMember *member = getSpriteShape(g_lingo->pop(), channel);
	Datum result;
	if (point.type != POINT)
		g_lingo->lingoError("Point expected");
	else if (member)
		result = member->convertPoint(channel, point, isToStage);
	g_lingo->push(result);
}

void m_vectorShapeStageToFlash(int nargs) {
	convertPoint(false);
}

void m_vectorShapeFlashToStage(int nargs) {
	convertPoint(true);
}

void m_vectorShapeHitTest(int nargs) {
	const Datum point = g_lingo->pop();
	Channel *channel;
	VectorShapeCastMember *member = getSpriteShape(g_lingo->pop(), channel);
	if (point.type != POINT)
		g_lingo->lingoError("Point expected");
	Datum result(Common::String(member && point.type == POINT && member->isOnShape(channel, point.asPoint()) ? "normal" : "background"));
	result.type = SYMBOL;
	g_lingo->push(result);
}

void m_vectorShapeFrameReady(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(1));
}

void m_vectorShapeFindLabel(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(0));
}

void m_vectorShapeGetFrameLabel(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(Common::String()));
}

// The original writes to the message window
void m_vectorShapeShowProps(int nargs) {
	Channel *channel;
	if (VectorShapeCastMember *member = getSpriteShape(g_lingo->pop(), channel))
		debug("%s", member->formatInfo().c_str());
	g_lingo->pushVoid();
}

// A shape has only one frame and no variables
void m_vectorShapeIgnore(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->pushVoid();
}

} // End of namespace AssetXtra

using namespace AssetXtra;

VectorShapeCastMember::VectorShapeCastMember(Cast *cast, uint16 castId, XtraCastMember &source, const AssetInfo *asset)
		: AssetXtraCastMember(cast, castId, source, asset) {
	const Common::Rect32 bounds = getRoundBounds();
	_offset = Common::Point32(bounds.left, bounds.top);
	_originMode = _props["originMode"].asString();
	_scaleMode = _props["scaleMode"].asString();
}

VectorShapeCastMember::VectorShapeCastMember(Cast *cast, uint16 castId, VectorShapeCastMember &source)
		: AssetXtraCastMember(cast, castId, source), _offset(source._offset), _originMode(source._originMode), _scaleMode(source._scaleMode) {
}

static Common::Point32 getTwips(double x, double y) {
	const int kMax = 10000000;
	return Common::Point32(limitPlace(x * kTwips, kMax), limitPlace(y * kTwips, kMax));
}

// The value of a part of a vertex in pixels. The handles are optional
static bool getPart(Datum &vertex, const char *part, double &x, double &y) {
	const Datum *value = findVertexPart(vertex, part);
	x = y = 0;
	if (!value || !isPair(*value))
		return false;
	x = value->u.farr->arr[0].asFloat();
	y = value->u.farr->arr[1].asFloat();
	return true;
}

void VectorShapeCastMember::readCurves(Common::Array<ShapeCurve> &curves) {
	DatumArray &vertexes = _props["vertexList"].u.farr->arr;
	const bool isClosed = _props["closed"].asInt() != 0;
	for (uint start = 0; start < vertexes.size(); start++) {
		if (isNewCurve(vertexes[start]))
			start++;
		uint end = start;
		while (end < vertexes.size() && !isNewCurve(vertexes[end]))
			end++;

		ShapeCurve curve;
		double x = 0, y = 0;
		if (start == end || !getPart(vertexes[start], "vertex", x, y))
			return;	// Broken lists end here
		// The first point counts for the bounds
		curve.push_back(makeSegment(getTwips(x, y), getTwips(x, y), getTwips(x, y), true));
		for (uint i = start + 1; i < end + (isClosed && end - start > 1 ? 1 : 0); i++) {
			Datum &from = vertexes[i - 1], &to = vertexes[i == end ? start : i];
			double nextX, nextY, x1, y1, x2, y2;
			if (!getPart(to, "vertex", nextX, nextY)) {
				curves.push_back(curve);
				return;
			}
			getPart(from, "handle1", x1, y1);
			getPart(to, "handle2", x2, y2);
			const Common::Point32 points[4] = { getTwips(x, y), getTwips(x + x1, y + y1), getTwips(nextX + x2, nextY + y2), getTwips(nextX, nextY) };
			if (!x1 && !y1 && !x2 && !y2)
				curve.push_back(makeSegment(points[0], points[0], points[3], true));
			else
				addCubic(curve, points, 10);
			x = nextX;
			y = nextY;
		}
		curves.push_back(curve);
		start = end;
	}
}

static int getExtreme(int from, int control, int to) {
	const int a = from - 2 * control + to, b = from - control;
	if (!a || (a > 0 ? b < 0 : b > 0) || ABS(b) > ABS(a))
		return from;
	const double u = (double)b / a;
	return (int)round(u * u * a - 2 * u * b) + from;
}

// In twips. The whole width of the line is added on each side, but not where the shape begins
Common::Rect32 VectorShapeCastMember::getBounds(const Common::Array<ShapeCurve> &curves) {
	const int line = limitPlace(MAX(_props["strokeWidth"].asFloat(), 0.0) * kTwips, 0x7fffffff) & 0xffff;
	Common::Rect32 bounds;
	bool isFirst = true;
	for (auto &curve : curves) {
		for (uint j = 0; j < curve.size(); j++) {
			const ShapeSegment &it = curve[j];
			const int width = j || &curve != &curves[0] ? line : 0;
			const Common::Point32 points[2] = { it.to, it.isLine ? it.to :
				Common::Point32(getExtreme(it.from.x, it.control.x, it.to.x), getExtreme(it.from.y, it.control.y, it.to.y)) };
			for (int i = 0; i < 2; i++) {
				const Common::Rect32 rect(points[i].x - width, points[i].y - width, points[i].x + width, points[i].y + width);
				if (isFirst)
					bounds = rect;
				bounds.left = MIN(bounds.left, rect.left);
				bounds.top = MIN(bounds.top, rect.top);
				bounds.right = MAX(bounds.right, rect.right);
				bounds.bottom = MAX(bounds.bottom, rect.bottom);
				isFirst = false;
			}
		}
	}
	return bounds;
}

static bool isTooLarge(const Common::Rect32 &bounds) {
	return bounds.right - bounds.left >= kMaxShapeSize * kTwips || bounds.bottom - bounds.top >= kMaxShapeSize * kTwips;
}

// With 0, 0 and whole pixels
static Common::Rect32 roundBounds(Common::Rect32 bounds) {
	bounds.left = MIN<int>(bounds.left, 0);
	bounds.top = MIN<int>(bounds.top, 0);
	if (bounds.left % kTwips)
		bounds.left -= kTwips + bounds.left % kTwips;
	if (bounds.top % kTwips)
		bounds.top -= kTwips + bounds.top % kTwips;
	if (bounds.right % kTwips)
		bounds.right += kTwips - bounds.right % kTwips;
	if (bounds.bottom % kTwips)
		bounds.bottom += kTwips - bounds.bottom % kTwips;
	if (bounds.right <= bounds.left || bounds.bottom <= bounds.top || isTooLarge(bounds))
		return Common::Rect32();
	return bounds;
}

Common::Rect32 VectorShapeCastMember::getRoundBounds() {
	Common::Array<ShapeCurve> curves;
	readCurves(curves);
	return roundBounds(getBounds(curves));
}

Common::Point VectorShapeCastMember::getOrigin() {
	const Common::Rect32 bounds = getRoundBounds();
	return Common::Point(-bounds.left / kTwips, -bounds.top / kTwips);
}

Datum VectorShapeCastMember::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("flashRect")) {
		const Common::Rect32 bounds = getRoundBounds();
		return Datum(Common::Rect(bounds.width() / kTwips, bounds.height() / kTwips));
	}
	return AssetXtraCastMember::getProp(propName);
}

bool VectorShapeCastMember::isOnShape(Channel *channel, const Common::Point &point) {
	const Common::Rect bbox = channel->getBbox();
	if (!bbox.contains(point) || (uint)bbox.width() * bbox.height() > kMaxPixels)
		return false;
	ShapeView view = getView(channel, bbox.width(), bbox.height());
	view.isTransparent = true;	// The background does not count, whatever the ink is
	Graphics::Surface *picture = render(view);
	byte a, r, g, b;
	picture->format.colorToARGB(picture->getPixel(point.x - bbox.left, point.y - bbox.top), a, r, g, b);
	picture->free();
	delete picture;
	return a != 0;
}

Datum VectorShapeCastMember::convertPoint(Channel *channel, const Datum &point, bool isToStage) {
	const Common::Rect bbox = channel->getBbox();
	// Points are counted from the corner of the picture
	const Common::Rect32 bounds = getRoundBounds();
	ShapeView view = getView(channel, bbox.width(), bbox.height());
	view.lostTwips = 1;
	return convertShapePoint(view, Common::Rect32(bounds.width(), bounds.height()), bbox, point, isToStage);
}

void VectorShapeCastMember::fitToContent() {
	Common::Array<ShapeCurve> curves;
	readCurves(curves);
	const Common::Rect32 exactBounds = getBounds(curves), bounds = roundBounds(exactBounds);
	if (isTooLarge(exactBounds))
		return;	// It keeps its size
	_initialRect = Common::Rect(bounds.width() / kTwips, bounds.height() / kTwips);
	_props["defaultRect"] = Datum(_initialRect);
}

// The origin of the vertexes follows the mode
void VectorShapeCastMember::moveToOrigin() {
	const Common::Rect32 bounds = getRoundBounds();
	const Common::String mode = _props["originMode"].asString();
	double x = bounds.left / kTwips, y = bounds.top / kTwips;
	if (mode.equalsIgnoreCase("center")) {
		x = (bounds.right / kTwips - x) / 2;
		y = (bounds.bottom / kTwips - y) / 2;
	} else if (mode.equalsIgnoreCase("point")) {
		x += _props["originH"].asFloat();
		y += _props["originV"].asFloat();
	}
	for (auto &it : _props["vertexList"].u.farr->arr) {
		Datum *vertex = findVertexPart(it, "vertex");
		if (!vertex || !isPair(*vertex))
			continue;
		vertex->u.farr->arr[0] = Datum(vertex->u.farr->arr[0].asFloat() - x);
		vertex->u.farr->arr[1] = Datum(vertex->u.farr->arr[1].asFloat() - y);
	}
	_offset -= Common::Point32((int)(x * kTwips), (int)(y * kTwips));
}

void VectorShapeCastMember::updateRegPoint() {
	const int index = _props["regPointVertex"].asInt();
	const Common::Rect32 bounds = getRoundBounds();
	if (_props["centerRegPoint"].asInt()) {
		_props["regPoint"] = Datum(getRegistrationOffset());
	} else if (index) {
		DatumArray &vertexes = _props["vertexList"].u.farr->arr;
		double x, y;
		if (index <= (int)vertexes.size() && getPart(vertexes[index - 1], "vertex", x, y))
			_props["regPoint"] = Datum(Common::Point((int)(x - bounds.left / (double)kTwips), (int)(y - bounds.top / (double)kTwips)));
		else if (!vertexes.empty())
			g_lingo->lingoError("Value out of range: regPointVertex");
	} else {
		// It stays at the same place of the shape
		const Common::Point point = _props["regPoint"].asPoint();
		_props["regPoint"] = Datum(Common::Point((int)(point.x - (bounds.left - _offset.x) / (double)kTwips), (int)(point.y - (bounds.top - _offset.y) / (double)kTwips)));
	}
	_offset = Common::Point32(bounds.left, bounds.top);
}

void VectorShapeCastMember::changed(const Common::String &propName) {
	const Common::Rect oldRect = _initialRect;
	AssetXtraCastMember::changed(propName);

	static const char *const drawnProps[] = { "vertexList", "strokeWidth", "closed", "fillMode" };
	for (uint i = 0; i < ARRAYSIZE(drawnProps); i++) {
		Common::Array<ShapeCurve> curves;
		if (!propName.equalsIgnoreCase(drawnProps[i]))
			continue;
		readCurves(curves);
		if (isTooLarge(getBounds(curves)))
			g_lingo->lingoError("Invalid parameter: The shape is too large");
	}

	if (propName.equalsIgnoreCase("scaleMode")) {
		const Common::String mode = _props["scaleMode"].asString();
		if (mode.equalsIgnoreCase("autoSize") && !mode.equalsIgnoreCase(_scaleMode)) {
			Datum center(Common::String("center"));
			center.type = SYMBOL;
			_props["originMode"] = center;
			_props["scale"] = _props["viewScale"] = Datum(100.0);
			_props["viewH"] = _props["viewV"] = Datum(0.0);
		}
		_scaleMode = mode;
	}

	static const char *const shapeProps[] = { "vertexList", "strokeWidth", "closed" };
	bool isNewShape = false;
	for (uint i = 0; i < ARRAYSIZE(shapeProps); i++)
		isNewShape |= propName.equalsIgnoreCase(shapeProps[i]);
	if (!_props["originMode"].asString().equalsIgnoreCase(_originMode)) {
		_originMode = _props["originMode"].asString();
		moveToOrigin();
		isNewShape = true;
	}
	if (isNewShape) {
		if (_props["defaultRectMode"].asString().equalsIgnoreCase("flash"))
			fitToContent();
		updateRegPoint();
	} else if (propName.equalsIgnoreCase("centerRegPoint") && _props["centerRegPoint"].asInt()) {
		_props["regPointVertex"] = Datum(0);
	} else if (propName.equalsIgnoreCase("regPointVertex")) {
		_props["centerRegPoint"] = Datum(_props["regPointVertex"].asInt() ? 0 : 1);
		updateRegPoint();
	}
	resizeSprites(oldRect);
}

static void getRGB(const Datum &value, byte *color) {
	if (const ColorObject *object = LingoValues::toColor(value))
		object->getRGB(color[0], color[1], color[2]);
}

Graphics::Surface *VectorShapeCastMember::render(const ShapeView &view) {
	Common::Array<ShapeCurve> curves;
	readCurves(curves);
	const Common::Rect32 exactBounds = getBounds(curves), bounds = roundBounds(exactBounds);
	if (bounds.isEmpty())
		curves.clear();

	byte background[3] = { 255, 255, 255 }, colors[3][3] = { {}, {}, {} };	// Fill, end of the gradient, line
	getRGB(_props["backgroundColor"], background);
	getRGB(_props["fillColor"], colors[0]);
	getRGB(_props["endColor"], colors[1]);
	getRGB(_props["strokeColor"], colors[2]);
	const int tint = view.color[0] + view.color[1] + view.color[2];
	for (int i = 0; tint && tint != 765 && i < 3; i++)
		for (int j = 0; j < 3; j++)
			colors[i][j] = colors[i][j] * (view.color[j] == 255 ? 256 : view.color[j]) >> 8;
	const double alpha = (255 * view.alpha >> 8) / 255.0;

	const int scale = view.isSmooth ? 4 : 1;
	ShapeView shapeView = view;
	shapeView.lostTwips = 1;
	const ShapeTransform transform(shapeView, bounds, scale);
	ShapeRaster raster(view.width, view.height, scale);
	const Common::String fillMode = _props["fillMode"].asString();
	const bool isGradient = fillMode.equalsIgnoreCase("gradient") && transform.canInvert();
	const bool isFilled = _props["closed"].asInt() && (isGradient || fillMode.equalsIgnoreCase("solid"));
	const int line = limitPlace(MAX(_props["strokeWidth"].asFloat(), 0.0) * kTwips, 0x7fffffff) & 0xffff;
	static bool isReported = false;
	if (!isReported && fillMode.equalsIgnoreCase("member")) {
		warning("STUB: VectorShapeCastMember::render(): Shapes filled with a cast member are drawn without fill");
		isReported = true;
	}
	for (auto &curve : curves) {
		ShapeCurve placed;
		for (auto &it : curve)
			placed.push_back(transform.apply(it));
		if (isFilled)
			for (auto &it : placed)
				raster.addFill(it);
		if (line)
			raster.addStroke(placed, transform.getThickness(line));
	}

	// The gradient goes from one color to the other and back
	const int cycles = CLIP(_props["fillCycles"].asInt(), 1, 7), stop = 255 / cycles, lastStop = MIN(255 / stop, cycles * 2 - 1);
	const bool isRadial = _props["gradientType"].asString().equalsIgnoreCase("radial");
	const double turn = _props["fillDirection"].asFloat() * M_PI / 180, size = _props["fillScale"].asFloat() / 100 / (isRadial ? 16384 : 32768);
	const double sizeX = size * exactBounds.width(), sizeY = size * exactBounds.height();
	const Common::Point offset = _props["fillOffset"].asPoint();
	const double centerX = exactBounds.left + exactBounds.width() / 2.0 + offset.x * kTwips;
	const double centerY = exactBounds.top + exactBounds.height() / 2.0 + offset.y * kTwips;

	Graphics::Surface *picture = new Graphics::Surface();
	picture->create(view.width, view.height, Graphics::PixelFormat::createFormatRGBA32());
	Common::Array<byte> row;
	Common::Array<int> counts(view.width * 4);
	for (int y = 0; y < view.height; y++) {
		Common::fill(counts.begin(), counts.end(), 0);
		for (int part = 0; part < scale; part++) {
			raster.getRow(y * scale + part, row);
			for (uint x = 0; x < row.size(); x++)
				counts[x / scale * 4 + row[x]]++;
		}

		for (int x = 0; x < view.width; x++) {
			const int onlyFill = counts[x * 4 + ShapeRaster::kFill], onlyLine = counts[x * 4 + ShapeRaster::kLine];
			const int both = counts[x * 4 + ShapeRaster::kFill + ShapeRaster::kLine];
			double fill[3] = { (double)colors[0][0], (double)colors[0][1], (double)colors[0][2] };
			if (isGradient && onlyFill + both) {
				double shapeX, shapeY;
				transform.invert(x * scale, y * scale, shapeX, shapeY);
				const double u = sizeX ? (shapeX - centerX) / sizeX : 0, v = sizeY ? (shapeY - centerY) / sizeY : 0;
				const double gradientX = u * cos(turn) + v * sin(turn), gradientY = v * cos(turn) - u * sin(turn);
				const int place = (int)CLIP(isRadial ? hypot(gradientX, gradientY) / 64 : floor(gradientX / 128) + 128, 0.0, 256.0);
				const int index = MIN(place / stop, lastStop);
				const double nextPart = index == lastStop ? 0 : (double)(place - index * stop) / stop;
				for (int i = 0; i < 3; i++)
					fill[i] = colors[index & 1][i] * (1 - nextPart) + colors[1 - (index & 1)][i] * nextPart;
			}

			// The line covers the fill
			const double lineSum = (onlyLine + both) * alpha, fillSum = (onlyFill + both * (1 - alpha)) * alpha;
			const double sum = lineSum + fillSum, total = scale * scale;
			byte result[3];
			for (int i = 0; i < 3; i++) {
				const double color = lineSum * colors[2][i] + fillSum * fill[i];
				if (view.isTransparent)
					result[i] = sum ? (byte)CLIP(color / sum + 0.5, 0.0, 255.0) : 0;
				else
					result[i] = (byte)CLIP((color + (total - sum) * background[i]) / total + 0.5, 0.0, 255.0);
			}
			const byte opacity = view.isTransparent ? (byte)(sum * 255 / total + 0.5) : 255;
			picture->setPixel(x, y, picture->format.ARGBToColor(opacity, result[0], result[1], result[2]));
		}
	}
	return picture;
}

Graphics::Surface *VectorShapeCastMember::getImage() {
	return render(getView(nullptr, _initialRect.width(), _initialRect.height()));
}

Graphics::MacWidget *VectorShapeCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	if (bbox.isEmpty() || !getChannelProp(channel, "imageEnabled").asInt() || (uint)bbox.width() * bbox.height() > kMaxPixels)
		return nullptr;

	const ShapeView view = getView(channel, bbox.width(), bbox.height());
	Graphics::Surface *picture = render(view);
	XtraWidget *widget = new XtraWidget(bbox);
	widget->_isShape = true;
	if (view.isTransparent)
		widget->createMask();
	for (int y = 0; y < picture->h; y++) {
		for (int x = 0; x < picture->w; x++) {
			byte a, r, g, b;
			picture->format.colorToARGB(picture->getPixel(x, y), a, r, g, b);
			widget->getSurface()->setPixel(x, y, g_director->_wm->findBestColor(r, g, b));
			if (view.isTransparent)
				widget->_mask->setPixel(x, y, a);
		}
	}
	picture->free();
	delete picture;
	return widget;
}

} // End of namespace Director
