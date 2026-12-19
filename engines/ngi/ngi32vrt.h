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

#ifndef NGI_NGI32VRT_H
#define NGI_NGI32VRT_H

#include "common/array.h"
#include "common/rect.h"
#include "common/scummsys.h"

#include "graphics/managed_surface.h"

#include "ngi/ngi32.h"

namespace NGI {

// The contexts of the 1999 Ngi32.dll (vrtBind): every context has its own 8 bit picture, origin,
// clip rectangle and shade ratio. The drawing of the 8 bit group of ngi32.cpp runs on them.

/** rsLoadFadeTable: the shade tables of a .FAD member, N = size >> 8 tables of 256 bytes each */
class FadeTable {
public:
	bool load(const byte *data, uint size);
	void clear();

	int count() const { return _count; }
	/** Table k, null when there is none */
	const byte *table(int level) const;
	/** The shade ratio table: round_half_even((N - 1) * ratio) cut to 0 .. N - 1, not float32 */
	const byte *tableFor(float ratio) const;
	/** The level of the shade ratio */
	static int levelFor(int count, float ratio);

private:
	Common::Array<byte> _tables;
	int _count = 0;
};

/** vrtBind: a picture of the screen, w * h pixels of the 8 bit palette, area from (x, y) */
class Vrt {
public:
	enum {
		kFlagOrigin = 0x100,
		kFlagSingleBuffer = 0x200
	};

	/** x and w must be multiples of 4, x and y not negative (else the DLL calls ngiProcessError) */
	Vrt(int x, int y, int w, int h, uint32 flags);

	/** The area on the screen, the right and bottom are excluded */
	const Common::Rect &area() const { return _area; }
	/** The clip rectangle (absolute, the right and bottom are included) */
	const Common::Rect &clip() const { return _clip; }
	int originX() const { return _originX; }
	int originY() const { return _originY; }
	Graphics::ManagedSurface &surface() { return _surface; }
	const Graphics::ManagedSurface &surface() const { return _surface; }
	/** The draw counter: negative until the first flush (a full redraw is pending), 0 after a flush */
	int32 drawCount() const { return _drawn; }
	bool hasCompareBuffer() const { return _hasCompare; }

	/** vrtSetClipRect: relative to the origin, cut to the area; false if the rectangle is outside */
	bool setClipRect(int left, int top, int right, int bottom);
	/** vrtSetBuffer: 1 drops the compare buffer, 2 makes it from the picture */
	void setBuffer(int mode);
	/** vrtSetFadeTable: the shade tables (shared, owned by the caller); null: no shading */
	void setFadeTable(const FadeTable *fade);
	/** vrtSetFadeRatio */
	void setFadeRatio(float ratio) { _ratio = ratio; }
	float fadeRatio() const { return _ratio; }

	/** vrtPutNgb: returns the area that changed */
	Common::Rect putNgb(const Ngb &ngb);
	/** vrtPutNgbWithShadow: the colour 1 of the frame shades the picture */
	Common::Rect putNgbWithShadow(const Ngb &ngb);
	/** vrtPutShadedNgb: the colours of the frame go through the shade table */
	Common::Rect putShadedNgb(const Ngb &ngb);
	/** vrtStretchNgb: the frame (origin unused) fills x, y, w, h, nearest pixel in 16.16 steps */
	Common::Rect stretchNgb(const Ngb &ngb, int x, int y, int w, int h);
	/** vrtRectangle: inclusive corners relative to the origin; a fade table maps the colour */
	Common::Rect rectangle(int color, int x1, int y1, int x2, int y2);
	/** vrtPutDib (1997 DLL, 10011E80): the DIB at its position, the key colour is not drawn */
	Common::Rect putDib(const Dib16 &dib);
	/** vrtPutShadedDib (#111): the colours go through the shade table of the ratio */
	Common::Rect putShadedDib(const Dib16 &dib);
	/** vrtPutDibWithShadow (100129D0): the colour 1 darkens what is under it; no fade table: putDib */
	Common::Rect putDibWithShadow(const Dib16 &dib);
	/** vrtRotateImageOld (10013CE0): a square of size * size pixels (colour 0 is the key) turned into
	 *  an ellipse w * h at x, y; cs = sin, cos; the rows start at size * row; returns the area */
	Common::Rect rotateImageOld(const byte *texture, uint32 textureSize, int size, int row, int x, int y, const float cs[2], int w, int h);
	/** vrtTextOut: NFT glyphs (16 byte head, offset/advance pairs from byte 32) from x, y */
	Common::Rect textOut(const Common::Array<byte> &font, const char *text, int len, int x, int y);
	/** vrtLine: colour index, or the table (if not null) maps the pixel; pattern bit (x + y) & 31 */
	void line(int color, const byte *table, uint32 pattern, int x1, int y1, int x2, int y2);
	/** vrtGetCmp: a raw NGB frame (16 byte head, then the whole picture) */
	void getCmp(Common::Array<byte> &frame) const;
	/** vrtFlush: the picture goes to the screen at the area; returns the changed part of the screen */
	Common::Rect flush(Graphics::ManagedSurface &screen);
	/** vrtRedrawRect: absolute inclusive corners, rounded to 4 columns; the picture is unchanged */
	Common::Rect redrawRect(int x1, int y1, int x2, int y2, Graphics::ManagedSurface &screen);

private:
	enum PutMode {
		kPut,
		kPutShadow,
		kPutShaded
	};

	Graphics::ManagedSurface _surface;
	/** The picture of the last flush (a context with a compare buffer) */
	Graphics::ManagedSurface _shown;
	Common::Rect _area;
	Common::Rect _clip;
	int _originX;
	int _originY;
	const FadeTable *_fade = nullptr;
	float _ratio = 1.0f;
	bool _hasCompare;
	int32 _drawn;

	Common::Rect putCore(const Ngb &ngb, PutMode mode);
	Common::Rect putDibCore(const Dib16 &dib, const byte *table, bool shaded = false, const byte *runTable = nullptr);
	bool pointVisible(int x, int y) const;
	void put(int x, int y, int color, const byte *table);
	Common::Rect copyToScreen(const Graphics::ManagedSurface &source, const Common::Rect &part, Graphics::ManagedSurface &screen) const;
};

/** ngiGetNgbPixel: the palette index, or key | 0x80000000 outside the frame, in a gap, on key */
uint32 ngiGetNgbPixel(const Ngb &ngb, int x, int y);
/** ngiGetSinCos: out[0] = sin, out[1] = cos, as float32 */
void ngiGetSinCos(double angle, float out[2]);
/** ngiFixedMemMaxBlock (1000B830): the free physical memory in bytes (a constant here) */
uint32 ngiFixedMemMaxBlock();
/** ngiStrLength: the advances of the first len characters of the NFT font, summed, no NUL test */
int ngiStrLength(const Common::Array<byte> &font, const char *text, int len);
/** ngiProcessError (ordinal 31), text: the text of the message box, at most 511 characters */
Common::String ngiProcessErrorText(const char *text);
/** ngiProcessError (ordinal 31), text: the message box and the exit of the DLL become error() */
NORETURN_PRE void ngiProcessError(const char *text) NORETURN_POST;
/** ngiGetMemSize: the size of a buffer that vrtGetCmp made */
inline uint32 ngiGetMemSize(const Common::Array<byte> &buffer) {
	return buffer.size();
}

} // End of namespace NGI

#endif
