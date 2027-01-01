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

#include "director/flash/raster.h"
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

using Flash::kTwips;
using Flash::limitPlace;
using Flash::makeSegment;
using Flash::ShapeCurve;
using Flash::ShapeSegment;

// How the shape is placed in the picture
struct ShapeView {
	int width, height;		// Of the picture
	double fitWidth, fitHeight;	// The part of it which the shape has to fit in
	int points;			// In both directions for one pixel: 1, 2 or 4
	bool isTransparent;
	Common::String scaleMode, originMode;
	double originH, originV, viewH, viewV, viewScale, scale;
	double rotation, skew;	// In degrees
	byte color[3];		// Tints the shape
	int alpha;			// Of 256
};

// Places points of the shape in the picture
struct ShapeTransform : public Flash::Transform {
	// The original loses a twip of the size when it draws
	ShapeTransform(const ShapeView &view, const Common::Rect32 &bounds, int scale, int lostTwips = 0) {
		const double docWidth = floor((bounds.width() - lostTwips) * view.viewScale);
		const double docHeight = floor((bounds.height() - lostTwips) * view.viewScale);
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

		dx = -originX - bounds.left;
		dy = -originY - bounds.top;
		concat(Transform(scaleX, 0, 0, scaleY));

		const double turn = view.rotation * M_PI / 180, skew = view.skew * M_PI / 180;
		if (skew)
			concat(Transform(1, 0, -sin(skew), cos(skew)));
		if (turn)
			concat(Transform(cos(turn), sin(turn), -sin(turn), cos(turn)));
		if (view.scale != 1)
			concat(Transform(view.scale, 0, 0, view.scale));
		dx += view.width * scale / 2 - roundTo((int)(view.viewH * kTwips) * scaleX, 1);
		dy += view.height * scale / 2 - roundTo((int)(view.viewV * kTwips) * scaleY, 1);
	}
};

// Of its tint and blend
Flash::ColorTransform getColors(const ShapeView &view);

// Takes the picture
Graphics::MacWidget *createShapeWidget(Graphics::Surface *picture, const Common::Rect &bbox, bool isTransparent);

// Between the stage and the shape, which has these bounds
Datum convertShapePoint(const ShapeView &view, const Common::Rect32 &bounds, const Common::Rect &bbox, const Datum &point, bool isToStage, int lostTwips = 0);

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
