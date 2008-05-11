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

#ifndef COMET_SCREEN_H
#define COMET_SCREEN_H

#include "common/scummsys.h"
#include "common/util.h"

#include "comet/comet.h"

namespace Comet {

enum PaletteFadeType {
	kFadeNone,
	kFadeIn,
	kFadeOut
};

class Screen {
public:
	Screen(CometEngine *vm);
	~Screen();
	
	void update();
	
	void enableTransitionEffect();
	void setZoom(int zoomFactor, int x, int y);
	void setFadeType(PaletteFadeType fadeType);
	void setFadeValue(int fadeValue);

	void screenZoomEffect2x(int x, int y);
	void screenZoomEffect3x(int x, int y);
	void screenZoomEffect4x(int x, int y);
	void screenTransitionEffect();

	void buildPalette(byte *sourcePal, byte *destPal, int value);
	void paletteFadeIn();
	void paletteFadeOut();

	void putPixel(int x, int y, byte color);
	void line(int x1, int y1, int x2, int y2, byte color);
	void hLine(int x, int y, int x2, byte color);
	void vLine(int x, int y, int y2, byte color);
	void fillRect(int x1, int y1, int x2, int y2, byte color);
	void frameRect(int x1, int y1, int x2, int y2, byte color);
	void filledPolygonColor(PointArray &poly, byte color);

	void setPartialPalette(byte *palette, int start, int count);
	void setFullPalette(byte *palette);

	void clearScreen();

	byte *getScreen() const {
		return _workScreen;
	}

	void loadFont(const char *pakName, int index);
	void setFontColor(byte color);
	void drawText(int x, int y, char *text);
	int drawText3(int x, int y, char *text, byte color, int flag);

	static void plotProc(int x, int y, int color, void *data);

protected:

	CometEngine *_vm;

	byte *_workScreen;

	bool _screenTransitionEffectFlag;
	int _screenZoomFactor, _screenZoomXPos, _screenZoomYPos;
	
	PaletteFadeType _fadeType;
	int _fadeValue;
	bool _palFlag;

	//byte *_paletteBuffer;

// FIXME
public:
	Font *_font;

protected:
	// FIXME: Remove static vars
	static int *gfxPrimitivesPolyInts;
	static uint gfxPrimitivesPolyAllocated;

};

}

#endif
