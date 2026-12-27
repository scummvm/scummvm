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

#ifndef DIRECTOR_LINGO_XTRAS_CAST_TRANSITIONXTRA_H
#define DIRECTOR_LINGO_XTRAS_CAST_TRANSITIONXTRA_H

#include "common/array.h"
#include "common/rect.h"

namespace Director {

enum TransitionXtraType {
	// DmFade and DmPack1
	kDMFade,
	kDMColor,
	kDMWipeUp,
	kDMWipeDown,
	kDMWipeLeft,
	kDMWipeRight,

	// DmXtremePack
	kDMRippleFade,
	kDMRippleFadeLight,
	kDMWormHoleOut,
	kDMWormHoleIn,
	kDMRollDown,
	kDMUnRollUp,
	kDMRollUp,
	kDMUnRollDown,
	kDMLaserWipe,
	kDMPixelate,
	kDMLaserWipe2,
	kDMThreshold,
	kDMGlass,
	kDMWipeDownUp,
	kDMWipeLeftRight,

	// DmPack2
	kDMCover,
	kDMZoomIn,
	kDMTwirl,
	kDMSwap,
	kDMPagePeelUL,
	kDMPagePeelDL,
	kDMPagePeelUR,
	kDMPagePeelDR,
	kDMPageTurnUR,
	kDMPageTurnLU,
	kDMPageTurnLD,
	kDMPageTurnDR,
	kDMCloseUp,
	kDMCloseDown
};

struct TransitionXtraProto {
	const char *symbol;
	TransitionXtraType type;
};

/** The transition with this symbol, or nullptr when no known Xtra has it. */
const TransitionXtraProto *findTransitionXtra(const Common::String &symbol);

/**
 * One transition of an Xtra. Its pictures have 0xRRGGBB pixels, and the row at the bottom comes first.
 * Those of DmPack2 also play with 256 colors, then the pixels are palette indices.
 */
class TransitionXtraEffect {
public:
	TransitionXtraEffect(TransitionXtraType type, int w, int h, int duration, int chunkSize, int color, bool isIndexed = false);

	/** These draw on all of the stage, whatever the changed area is. */
	static bool needsStage(TransitionXtraType type) {
		return type == kDMLaserWipe || type == kDMLaserWipe2 || type == kDMTwirl || type == kDMZoomIn || type == kDMCloseUp || type == kDMCloseDown;
	}

	/** Those of DmPack2, which draw a fixed number of frames. */
	static bool canBeIndexed(TransitionXtraType type) { return type >= kDMCover; }

	/** To be called when the pictures are there, before the first draw(). */
	void start();

	/** When the new picture is there, in ms from the start. */
	int length() const { return canBeIndexed(_type) ? _frames * _period : _duration + 1; }

	/** Draw the picture at a time from the start in ms into _out. The time may not go back. */
	void draw(int t);

	Common::Array<uint32> _from, _to, _out;
	Common::Rect _area;		///< What has changed, from the bottom like the rows. Only used with needsStage()

private:
	typedef Common::Array<uint32> Picture;

	uint32 *row(Picture &p, int y) { return &p[y * _w]; }
	void copyRow(Picture &dst, const Picture &src, int y, int srcY);
	void blend(Picture &dst, const Picture &from, const Picture &to, int f);
	void transpose(Picture &dst, const Picture &src, int w, int h);

	void drawColor(int t);
	void drawWipe(int t, bool fromEnd, bool isVertical);
	void drawRipple(int t, bool isLight);
	void drawWormHole(int t, const Picture &from, const Picture &to);
	void drawRoll(int t, bool isDown, const Picture &from, const Picture &to);
	void drawLaser(int t, int step, bool onlyChanged);
	void drawLaserSide(Common::Point &start, Common::Point &end, const Common::Point &lastStart, const Common::Point &lastEnd, bool onlyChanged);
	void drawLaserBeam(const Common::Point *points, int count);
	void drawPixelate(int t);
	void drawThreshold(int t);
	void drawGlass(int t);
	void drawDoubleWipe(int t, const Picture &from, const Picture &to, Picture &dst, int w, int h);

	void drawFrame(int frame);
	void drawPageTurn(int pos, bool isLeft, bool isUp);
	void drawPagePeelRight(int pos, bool isUp);
	void drawPagePeelLeft(int pos, bool isUp);
	void drawPaper(int y, int x, int value);
	void drawSwap(int frame);
	void drawTwirl(int frame);
	void drawZoom(int frame);
	void drawClose(int frame, bool isUp);
	void drawCover(int frame);

	TransitionXtraType _type;
	bool _isIndexed;
	int _w, _h, _duration, _chunkSize, _color;
	Picture _tmp;
	// DmPack2 draws a fixed number of frames, each over the one before it
	int _frames, _period;
	int _nextFrame;
	int _steps;		///< Parts of the duration, some transitions have more or less frames
	int _step;		///< Pixels from one frame to the next
	double _twirlSpeed;		///< Angle from one frame to the next
	Common::Array<int> _waves;	///< Sine table
	Common::Array<int> _spanMin, _spanMax;	///< Of a beam in each row
};

} // End of namespace Director

#endif
