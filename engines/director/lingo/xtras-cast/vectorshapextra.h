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

#ifndef DIRECTOR_LINGO_XTRAS_CAST_VECTORSHAPEXTRA_H
#define DIRECTOR_LINGO_XTRAS_CAST_VECTORSHAPEXTRA_H

#include "director/lingo/xtras-cast/assetxtra.h"

namespace Director {

namespace AssetXtra {

AssetXtraCastMember *createVectorShape(Cast *cast, uint16 castId, XtraCastMember &source, const AssetInfo *asset);

void m_vectorShapeOrigin(int nargs);
void m_vectorShapeHitTest(int nargs);
void m_vectorShapeStageToFlash(int nargs);
void m_vectorShapeFlashToStage(int nargs);
void m_vectorShapeFrameReady(int nargs);
void m_vectorShapeFindLabel(int nargs);
void m_vectorShapeGetFrameLabel(int nargs);
void m_vectorShapeShowProps(int nargs);
void m_vectorShapeIgnore(int nargs);

// Points of shapes are in twips, 1/20 of a pixel
const int kTwips = 20;

struct ShapeSegment {
	Common::Point32 from, control, to;
	bool isLine;
};

// Points of the picture are limited to this
const int kMaxPlace = 1000000;

// What is no number becomes 0
inline int limitPlace(double value, int limit) {
	return value != value ? 0 : (int)CLIP<double>(value, -limit, limit);
}

inline Common::Point32 average(const Common::Point32 &a, const Common::Point32 &b) {
	return Common::Point32((a.x + b.x) >> 1, (a.y + b.y) >> 1);
}

inline ShapeSegment makeSegment(const Common::Point32 &from, const Common::Point32 &control, const Common::Point32 &to, bool isLine = false) {
	ShapeSegment segment;
	segment.from = from;
	segment.control = isLine ? average(from, to) : control;
	segment.to = to;
	segment.isLine = isLine;
	return segment;
}

typedef Common::Array<ShapeSegment> ShapeCurve;

// How the shape is placed in the picture
struct ShapeView {
	int width, height;		// Of the picture
	int lostTwips = 0;		// Of the frame of the shape, by the original
	double fitWidth, fitHeight;	// The part of it which the shape has to fit in
	bool isSmooth;
	bool isTransparent;
	Common::String scaleMode, originMode;
	double originH, originV, viewH, viewV, viewScale, scale;
	double rotation, skew;	// In degrees
	byte color[3];		// Tints the shape
	int alpha;			// Of 256
};

// Places points of the shape in the picture
struct ShapeTransform {
	double xx = 1, xy = 0, yx = 0, yy = 1, dx, dy;

	static double roundTo(double value, int parts = 65536) { return floor(value * parts + 0.5) / parts; }

	// Another transform follows
	void concat(double nextXX, double nextYX, double nextXY, double nextYY) {
		nextXX = roundTo(nextXX);
		nextXY = roundTo(nextXY);
		nextYX = roundTo(nextYX);
		nextYY = roundTo(nextYY);
		const ShapeTransform old = *this;
		xx = roundTo(old.xx * nextXX) + roundTo(old.yx * nextXY);
		xy = roundTo(old.xy * nextXX) + roundTo(old.yy * nextXY);
		yx = roundTo(old.xx * nextYX) + roundTo(old.yx * nextYY);
		yy = roundTo(old.xy * nextYX) + roundTo(old.yy * nextYY);
		dx = roundTo(old.dx * nextXX, 1) + roundTo(old.dy * nextXY, 1);
		dy = roundTo(old.dx * nextYX, 1) + roundTo(old.dy * nextYY, 1);
	}

	ShapeTransform(const ShapeView &view, const Common::Rect32 &bounds, int scale) {
		const double docWidth = floor((bounds.width() - view.lostTwips) * view.viewScale);
		const double docHeight = floor((bounds.height() - view.lostTwips) * view.viewScale);
		double scaleX = MAX(view.fitWidth * scale, 16.0) / MAX(docWidth, 16.0);
		double scaleY = MAX(view.fitHeight * scale, 16.0) / MAX(docHeight, 16.0);
		if (view.scaleMode.equalsIgnoreCase("showAll"))
			scaleX = scaleY = MIN(scaleX, scaleY);
		else if (view.scaleMode.equalsIgnoreCase("noBorder"))
			scaleX = scaleY = MAX(scaleX, scaleY);
		else if (view.scaleMode.equalsIgnoreCase("noScale"))
			scaleX = scaleY = (double)scale / kTwips;

		int originX = 0, originY = 0;
		if (view.originMode.equalsIgnoreCase("center")) {
			originX = bounds.width() / 2;
			originY = bounds.height() / 2;
		} else if (view.originMode.equalsIgnoreCase("point")) {
			originX = (int)(view.originH * kTwips);
			originY = (int)(view.originV * kTwips);
		}

		// The original rounds after each step, one pixel can depend on it
		dx = -originX - bounds.left;
		dy = -originY - bounds.top;
		concat(scaleX, 0, 0, scaleY);
		const double turn = view.rotation * M_PI / 180, skew = view.skew * M_PI / 180;
		if (skew)
			concat(1, 0, -sin(skew), cos(skew));
		if (turn)
			concat(cos(turn), sin(turn), -sin(turn), cos(turn));
		if (view.scale != 1)
			concat(view.scale, 0, 0, view.scale);
		dx += view.width * scale / 2 - roundTo((int)(view.viewH * kTwips) * scaleX, 1);
		dy += view.height * scale / 2 - roundTo((int)(view.viewV * kTwips) * scaleY, 1);
	}

	Common::Point32 apply(const Common::Point32 &point) const {
		return Common::Point32(limitPlace(roundTo(xx * point.x, 1) + roundTo(xy * point.y, 1) + dx, kMaxPlace),
			limitPlace(roundTo(yx * point.x, 1) + roundTo(yy * point.y, 1) + dy, kMaxPlace));
	}

	ShapeSegment apply(const ShapeSegment &segment) const {
		return makeSegment(apply(segment.from), apply(segment.control), apply(segment.to), segment.isLine);
	}

	int getThickness(int width) const {
		const double x = (xx + xy) * width, y = (yx + yy) * width, thickness = hypot(x, y) * M_SQRT1_2;
		// More than the largest picture has, NaN also becomes this
		return !width ? 0 : thickness < kMaxPlace ? MAX((int)round(thickness), 1) : kMaxPlace;
	}

	bool canInvert() const { return xx * yy != xy * yx; }

	void invert(double x, double y, double &shapeX, double &shapeY) const {
		const double size = xx * yy - xy * yx;
		x -= dx;
		y -= dy;
		shapeX = (x * yy - y * xy) / size;
		shapeY = (y * xx - x * yx) / size;
	}
};

// Between the stage and the shape, which has these bounds
Datum convertShapePoint(const ShapeView &view, const Common::Rect32 &bounds, const Common::Rect &bbox, const Datum &point, bool isToStage);

} // End of namespace AssetXtra

class VectorShapeCastMember : public AssetXtraCastMember {
public:
	VectorShapeCastMember(Cast *cast, uint16 castId, XtraCastMember &source, const AssetXtra::AssetInfo *asset);
	VectorShapeCastMember(Cast *cast, uint16 castId, VectorShapeCastMember &source);

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new VectorShapeCastMember(cast, castId, *this)); }

	bool isDirectToStage() override { return _props["directToStage"].asInt() != 0; }
	bool canBeTurned() override { return true; }
	Datum getProp(const Common::String &propName) override;
	Graphics::MacWidget *createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) override;
	Common::Point getOrigin();
	bool isOnShape(Channel *channel, const Common::Point &point);
	Datum convertPoint(Channel *channel, const Datum &point, bool isToStage);

protected:
	void changed(const Common::String &propName) override;
	void fitToContent() override;
	Graphics::Surface *getImage() override;

private:
	void readCurves(Common::Array<AssetXtra::ShapeCurve> &curves);
	Common::Rect32 getBounds(const Common::Array<AssetXtra::ShapeCurve> &curves);
	Common::Rect32 getRoundBounds();
	void moveToOrigin();
	void updateRegPoint();
	Graphics::Surface *render(const AssetXtra::ShapeView &view);

	Common::Point32 _offset;	// Of the bounds, when the registration point was set
	Common::String _originMode, _scaleMode;	// To find changes
};

} // End of namespace Director

#endif
