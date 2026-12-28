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

#ifndef DIRECTOR_FLASH_RASTER_H
#define DIRECTOR_FLASH_RASTER_H

#include "common/array.h"
#include "common/formats/swf.h"
#include "common/rect.h"
#include "common/util.h"

namespace Graphics {
struct Surface;
}

namespace Director {

namespace Flash {

// Points of shapes are in twips, 1/20 of a pixel
const int kTwips = 20;

// Points of the picture are limited to this
const int kMaxPlace = 1000000;

// What is no number becomes 0
inline int limitPlace(double value, int limit) {
	return value != value ? 0 : (int)CLIP<double>(value, -limit, limit);
}

// Numbers with 16 bits of fraction, rounded as in the original
inline int multiplyFixed(int64 a, int b) {
	return (int)((a * b + 0x8000) >> 16);
}

inline int divideFixed(int64 a, int64 b) {
	return b ? (int)round(a * 65536.0 / b) : 0;
}

inline Common::Point32 average(const Common::Point32 &a, const Common::Point32 &b) {
	return Common::Point32((a.x + b.x) >> 1, (a.y + b.y) >> 1);
}

struct ShapeSegment {
	Common::Point32 from, control, to;
	bool isLine;
};

typedef Common::Array<ShapeSegment> ShapeCurve;

inline ShapeSegment makeSegment(const Common::Point32 &from, const Common::Point32 &control, const Common::Point32 &to, bool isLine = false) {
	ShapeSegment segment;
	segment.from = from;
	segment.control = isLine ? average(from, to) : control;
	segment.to = to;
	segment.isLine = isLine;
	return segment;
}

// About the distance, some rules of the rasterizer depend on this formula
int fastDistance(const Common::Point32 &a, const Common::Point32 &b);
void divide(const ShapeSegment &segment, ShapeSegment &first, ShapeSegment &second);

// x' = xx * x + xy * y + dx, y' = yx * x + yy * y + dy. The original counts in parts of 65536 and rounds
// after each step, one pixel can depend on it
struct Transform {
	double xx = 1, xy = 0, yx = 0, yy = 1, dx = 0, dy = 0;

	Transform() {}
	Transform(double newXX, double newYX, double newXY, double newYY) : xx(newXX), xy(newXY), yx(newYX), yy(newYY) {}
	Transform(const Common::SWFMatrix &matrix) : xx(matrix.scaleX), xy(matrix.skewY), yx(matrix.skewX), yy(matrix.scaleY), dx(matrix.x), dy(matrix.y) {}

	static double roundTo(double value, int parts = 65536) { return floor(value * parts + 0.5) / parts; }

	void concat(Transform next);	// It follows after this one
	Common::Point32 apply(const Common::Point32 &point, int limit = kMaxPlace) const;
	ShapeSegment apply(const ShapeSegment &segment) const { return makeSegment(apply(segment.from), apply(segment.control), apply(segment.to), segment.isLine); }
	int getThickness(int width) const;
	bool canInvert() const { return xx * yy != xy * yx; }
	Transform getInverse() const;	// The identity if there is none
};

// Multiplies alpha, red, green and blue by parts of 256, and adds to them
struct ColorTransform {
	int factors[4] = { 256, 256, 256, 256 };
	int sums[4] = { 0, 0, 0, 0 };

	bool isIdentity() const;
	void concat(const ColorTransform &inner);	// It is used before this one
	uint32 apply(uint32 color) const;
};

// The colors are premultiplied
struct Bitmap {
	int width = 0, height = 0;
	bool hasAlpha = false;
	Common::Array<uint32> pixels;

	bool readJPEG(const Common::Array<byte> &tables, const byte *data, uint32 size);
	bool readAlpha(const byte *data, uint32 size);		// Of a JPEG picture
	bool readLossless(Common::SWFReader &reader, uint32 size, bool hasAlphaChannel);

	uint32 getPixel(int x, int y, bool isClipped) const;
	uint32 getSmoothPixel(const Common::Point32 &place, bool isClipped) const;	// Place has 16 bits of fraction
};

// Draws shapes with their outlines in one go, so that no background shines through where they touch.
// Smooth pictures have 4 x 4 points for each pixel, and all coordinates are in these
class Raster {
public:
	Raster(int width, int height, int scale) : _width(width * scale), _scale(scale), _paints(1) { _edges.resize(height * scale); }

	// Each paint covers the ones before. They are numbered from 1, 0 is none. Colors are 0xAARRGGBB
	uint addColor(uint32 color);
	uint addGradient(const Common::SWFFillStyle &style, const Transform &toPicture, const ColorTransform &colors);
	uint addBitmap(const Bitmap &bitmap, const Common::SWFFillStyle &style, const Transform &toPicture, const ColorTransform &colors, bool isSmooth);
	uint addMask();

	// The next paints show only where this mask is. Each mask lies within the one that was set before it
	void setMask(uint mask) { _mask = mask; }
	uint getMask() const { return _mask; }

	// With one paint the shape has holes where it overlaps itself, else the edge is the border between them
	void addEdge(const ShapeSegment &segment, uint paint, uint otherPaint = 0) { addEdge(segment, Edge(paint, otherPaint, 0)); }
	void addGlyphEdge(const ShapeSegment &segment, uint paint) { addEdge(segment, Edge(paint, 0, 1)); }	// These overlap without holes
	void addStroke(const ShapeCurve &curve, int width, uint paint);

	// Tells if something covers this point, and starts again without paints
	bool takeHit(int x, int y);

	// The picture is ARGB. A transparent background gives it an alpha channel, without premultiplied colors
	void draw(Graphics::Surface &picture, uint32 background);

private:
	struct Edge {
		Edge(uint first, uint second, int turns) : direction(turns) { paints[0] = first; paints[1] = second; }

		int x = 0;
		int direction;		// 0 if each edge switches its paints on or off
		uint paints[2];
	};

	struct Paint {
		enum Type {
			kColor,
			kLinearGradient,
			kRadialGradient,
			kBitmap,
			kMask
		};

		Type type = kColor;
		bool isOpaque = false;
		uint32 color = 0;		// Premultiplied, as all here
		uint mask = 0;
		int visible = 0;
		Transform toPaint;		// With 256 steps per pixel, 65536 for bitmaps
		const Bitmap *bitmap = nullptr;
		ColorTransform colors;	// Of the bitmap
		bool isSmooth = false, isClipped = false;
		Common::Array<uint32> ramp;
		Common::Array<uint32> row;	// The colors of the pixels which were needed
		Common::Array<int> rowNumbers;
	};

	static bool isLeft(const Edge &a, const Edge &b) { return a.x < b.x; }

	void addEdge(const ShapeSegment &segment, Edge edge, int depth = 0);
	void addLine(const Common::Point32 &from, const Common::Point32 &to) { addEdge(makeSegment(from, from, to, true), _lineEdge); }
	void addJoin(const Common::Point32 &from, const Common::Point32 &to, const Common::Point32 &center);
	void addSides(const Common::Point32 &center, const Common::Point32 &nextCenter, const ShapeSegment &left, const ShapeSegment &right);
	void strokeThick(const ShapeSegment &segment, int depth = 0);
	void strokeThin(const ShapeSegment &segment, int depth = 0);

	uint addPaint(const Paint &paint);
	Transform getInverse(const Transform &toPicture, const Common::SWFMatrix &matrix, int steps) const;
	static uint32 getBitmapColor(const Paint &paint, const Common::Point32 &place);
	void togglePaint(uint index, int direction);
	bool isMasked(const Paint &paint) const;
	uint32 getColor(Paint &paint, int x, int y, int first) const;	// First is where this part of the row begins
	static void getSides(const Paint &paint, const Common::Point32 &place, int &sideX, int &sideY);
	void addSpan(int left, int right, int y, Common::Array<uint32> &sums);

	int _width, _scale;
	Common::Array<Common::Array<Edge> > _edges;	// For each row
	Common::Array<Paint> _paints;
	Common::Array<uint> _active;	// The paints at the current place, the top one first
	uint _mask = 0;

	Edge _lineEdge = Edge(0, 0, 1);
	int _thickness = 0;
	bool _isStarted = false;
	Common::Point32 _start, _startLeft, _startRight, _last, _lastLeft, _lastRight;
};

} // End of namespace Flash

} // End of namespace Director

#endif
