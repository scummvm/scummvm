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


#ifndef NGI_ANIGAMES_UI_SCREEN_H
#define NGI_ANIGAMES_UI_SCREEN_H

#include "common/rect.h"
#include "common/str.h"

#include "ngi/ngi32.h"

namespace Graphics {
class ManagedSurface;
}

namespace NGI {

namespace AniGames {

struct FontData;
struct Picture;

// The Ngi32 screen of Leo.exe (dword_482D38), 1024 x 768 RGB565
class Screen {
public:
	// the calls as lines of text (the tests compare them)
	class Trace {
	public:
		virtual ~Trace() {}

		virtual void line(const Common::String &text) = 0;
	};

	explicit Screen(Graphics::ManagedSurface *surface) : _surface(surface) {}

	void setTrace(Trace *trace) { _trace = trace; }
	Graphics::ManagedSurface *surface() const { return _surface; }

	// vrtRectangle (NGI32_18): the colour is 0x00RRGGBB, both corners are drawn
	void rectangle(uint32 color, int left, int top, int right, int bottom);
	// vrtLine (NGI32_17) with the pattern -1
	void line(uint32 color, int x1, int y1, int x2, int y2);
	// vrtLine with a pattern of 32 bits
	void line(uint32 color, uint32 pattern, int x1, int y1, int x2, int y2);
	// vrtPutPixel (NGI32_15)
	void pixel(uint32 color, int x, int y);
	// vrtSetClipRect (NGI32_13), vrtPushClipRect, vrtPopClipRect (NGI32_319, NGI32_320)
	void setClipRect(int left, int top, int right, int bottom);
	void pushClipRect(int left, int top, int right, int bottom);
	void popClipRect();
	// vrtSetAlphaBlendMode (NGI32_308): the mode 1 blends the next rectangles and pictures
	void setAlphaBlend(int mode, int alpha);
	// vrtPutText (NGI32_316); the colour of the font is the word that is drawn
	void text(const FontData *font, const char *text, int x, int y);
	// ngiGetTextWidth (NGI32_317)
	int textWidth(const FontData *font, const char *text) const;
	// vrtPushClipY, vrtPopClipY (NGI32_321, NGI32_322)
	void pushClipY(int top, int bottom);
	void popClipY();
	// vrtApplyFX (NGI32_328)
	void applyFx(int fx, int left, int top, int right, int bottom);
	// vrtSetScan (NGI32_11) belongs to the dirty rows of the DLL, the port presents by itself
	void setScan(bool on);
	// the palette (NGI32_311), then vrtPutNgb (NGI32_16) or vrtPutDib (NGI32_20)
	void putPicture(Picture *picture);

	// the part of the screen that was drawn goes to the host (vrtFlush)
	void present();

private:
	void add(const Common::Rect &area);
	void log(const Common::String &text);

	Graphics::ManagedSurface *_surface;
	Trace *_trace = nullptr;
	Common::Rect _drawn;
	int _blendMode = 0;
	byte _alpha = 0xFF;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
