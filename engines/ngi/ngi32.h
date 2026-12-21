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

#ifndef NGI_NGI32_H
#define NGI_NGI32_H

#include "common/array.h"
#include "common/rect.h"
#include "common/scummsys.h"

namespace Graphics {
class ManagedSurface;
}

namespace NGI {

struct Bitmap;

// The drawing of Ngi32.dll on the 32 bit virtual screen (200502 on), see docs/ngi32-builds.md

/** FONTnn.EFT as ngiGetFntInfo reads it (FNTINFO of the DLL); the colour is 0x00RRGGBB */
struct FontInfo {
	/** [0] height of a glyph row set, header +4 */
	int _height = 0;
	/** [1] spacing added to every glyph advance, header +8 */
	int _spacing = 0;
	/** [2] colour 0x00RRGGBB, ngiGetFntInfo sets 0xFFFF */
	uint32 _color = 0xFFFF;
	/** [3] the file */
	const byte *_file = nullptr;
	/** [4] header +12, no reader in vrtPutText and ngiGetTextWidth */
	int _header12 = 0;
};

/** vrtPutDib: the part src at (x, y), blend mode 1 if alpha < 255; false for other pictures */
bool vrtPutDib(Graphics::ManagedSurface &surface, const Bitmap &bitmap, const Common::Rect &src, int x, int y, byte alpha);
/** ngiDibRleTo8888: the pixels in memory order (the bottom row first) */
void ngiDibRleTo8888(const byte *rle, int size, int width, int height, uint32 *pixels);
/** ngiDib8888ToRle */
void ngiDib8888ToRle(const uint32 *pixels, int width, int height, Common::Array<byte> &rle);
/** ngiGetFntInfo: the file stays owned by the caller */
void ngiGetFntInfo(const byte *file, FontInfo *info);
/** ngiGetTextWidth */
int ngiGetTextWidth(const FontInfo *info, const char *text);
/** vrtPutText: the glyphs are drawn into the screen surface at (x, y) */
void vrtPutText(const FontInfo *info, const char *text, int x, int y);
/** vrtLine (10005970): the pixels of the pattern (all bits set: solid), clipped to the screen */
void vrtLine(uint32 color, uint32 pattern, int x1, int y1, int x2, int y2);
/** vrtPutPixel (vladimir import, debug circle only): a STUB, it warns and draws nothing */
void vrtPutPixel(uint32 color, int mode, int x, int y);
/** vrtRectangle: both corners are inside, colour 0x00RRGGBB; alpha < 255 is blend mode 1 */
void vrtRectangle(uint32 color, int x1, int y1, int x2, int y2, byte alpha = 0xFF);

// The 16 bit virtual screen (ngiTuneDirectDraw 0x1004 or 0x2004)

/** The DIB of the DLL: x, y, width, height, data, type, flags (+ the size of the data) */
struct Dib16 {
	int _x = 0;
	int _y = 0;
	int _width = 0;
	int _height = 0;
	/** [4] the pixels as the file has them */
	const byte *_data = nullptr;
	/** the bytes at _data, nothing is read beyond them (crash guard) */
	int _size = 0;
	/** [5] RB, CB 00 00 or CB 05 65 */
	uint32 _type = 0;
	/** [7] bit 24 is the colour key */
	uint32 _flags = 0;
};

/** ngiSetPalettePointer (10001270): 256 dwords of 565 colours, the table is copied */
void ngiSetPalettePointer(const uint32 *palette);
/** ngiGetPalettePointer (10001280): the 256 dwords that ngiSetPalettePointer set */
const uint32 *ngiGetPalettePointer();
/** vrtBind (10004D00) of the 16 bit screen: origin 0, 0, the clip rectangle is the whole screen */
void vrtBind16(int width, int height);
/** vrtSetOrigin (10004E90) */
void vrtSetOrigin(int x, int y);
/** vrtSetClipRect (10004ED0): inclusive corners, relative to the origin, cut to the screen */
void vrtSetClipRect(int left, int top, int right, int bottom);
/** vrtGetClipRect (10004F40): left, top, right, bottom relative to the origin */
void vrtGetClipRect(int *rect);
/** vrtPutDib (10006340), 16 bit: blend mode 1 blends with alpha; returns the changed rectangle */
Common::Rect vrtPutDib16(Graphics::ManagedSurface &surface, const Dib16 &dib, int blendMode, byte alpha);
/** Bitmap_reverseImage (431440): the mirrored pixels of a DIB, empty for other types */
void ngiReverseDib(const Dib16 &dib, int size, Common::Array<byte> &mirrored);
/** vrtRectangle (10005980), 16 bit: colour 0x00RRGGBB, inclusive corners; returns the area */
Common::Rect vrtRectangle16(Graphics::ManagedSurface &surface, uint32 color, int x1, int y1, int x2, int y2, int blendMode, byte alpha);
/** vrtPutText (10006CE0), 16 bit: no clip; the 2002 DLL takes the colour as a 565 word */
Common::Rect vrtPutText16(Graphics::ManagedSurface &surface, const FontInfo *info, const char *text, int x, int y);

// The 2002 Ngi32.dll: clip stack, line and pixel of the 16 bit screen

/** vrtPushClipRect (10006640): absolute corners, cut to the screen, not to the clip rectangle */
void vrtPushClipRect(int left, int top, int right, int bottom);
/** vrtPopClipRect (100066B0) */
void vrtPopClipRect();
/** vrtPushClipY (100066E0): the rows are cut to the clip rectangle */
void vrtPushClipY(int top, int bottom);
/** vrtPopClipY (10006730) */
void vrtPopClipY();
/** vrtLine (100052E0, 10004EB0): the pixels of the pattern (bit (x + y) & 31); returns the area */
Common::Rect vrtLine16(Graphics::ManagedSurface &surface, uint32 color, uint32 pattern, int x1, int y1, int x2, int y2);
/** vrtPutPixel (100049B0): colour 0x00RRGGBB, relative to the origin; returns the area */
Common::Rect vrtPutPixel16(Graphics::ManagedSurface &surface, uint32 color, int x, int y);

// The 8 bit virtual screen of the 1997 builds (Ngi32 of 199705): the picture copies palette indices

/** vrtPutDib, 8 bit: rows from the bottom, keyColor >= 0 is not copied, RB skips; returns area */
Common::Rect vrtPutDib8(Graphics::ManagedSurface &surface, const Dib16 &dib, int keyColor);
/** vrtPutShadedDib, 8 bit: the colours go through the table (null: none), the key of CB stays */
Common::Rect vrtPutShadedDib8(Graphics::ManagedSurface &surface, const Dib16 &dib, const byte *table);
/** FlipVerticalCmp, FlipVerticalRle: the rows of a DIB in the reverse order */
void ngiFlipDibVertical(const Dib16 &dib, Common::Array<byte> &flipped);
/** rsLoadFadeTable, vrtSetFadeTable: the shade tables, 256 bytes for every level */
void ngiSetFadeTables(const byte *data, uint size);
/** The table of the shade ratio, round_half_even((levels - 1) * ratio); null without tables */
const byte *ngiGetFadeTable(float ratio);

/** A frame of an NGB file (shadows): 16 byte head, run length (AB CD EF 01) or raw (AB CD F0 01) */
struct Ngb {
	int _x0 = 0;
	int _y0 = 0;
	int _x1 = 0;
	int _y1 = 0;
	byte _key = 0;
	bool _keyed = false;
	bool _raw = false;
	/** AB CD F0 16 (the 2002 DLL): 565 words, as vrtGetCmp makes them, the top row first */
	bool _is565 = false;
	Common::Array<byte> _data;

	bool load(const byte *file, uint size);
	/** ngiGetNgbWidth, ngiGetNgbHeight */
	int width() const { return _x1 - _x0 + 1; }
	int height() const { return _y1 - _y0 + 1; }
	/** ngiSetNgbOrigin, ngiShiftNgbOrigin */
	void setOrigin(int x, int y);
	void shiftOrigin(int dx, int dy);
	/** ngiSetNgbOriginX, ngiSetNgbOriginY */
	void setOriginX(int x);
	void setOriginY(int y);
};

// The 2002 Ngi32.dll: NGB frames on the 16 bit screen

/** vrtPutNgb (10004A40): blend mode 1 blends with alpha; returns the area */
Common::Rect vrtPutNgb16(Graphics::ManagedSurface &surface, const Ngb &ngb, int blendMode, byte alpha);
/** vrtGetCmp (10006410): the screen as an NGB frame of 565 words */
void vrtGetCmp16(const Graphics::ManagedSurface &surface, Ngb &frame);
/** vrtPutNgbWithShadow (10004E80): the DLL stops with an error */
void vrtPutNgbWithShadow16();
/** vrtPutShadedDib (10005A00), vrtPutDibWithShadow (10005A10): the DLL stops with an error */
void vrtPutShadedDib16();
void vrtPutDibWithShadow16();
/** vrtStretchDib (10005D60): the picture scaled to width x height; RLE stops with an error */
Common::Rect vrtStretchDib16(Graphics::ManagedSurface &surface, const Dib16 &dib, int width, int height);
/** vrtApplyFX (10006770): fx 0 grays and darkens, fx 1 brightens the green; returns the area */
Common::Rect vrtApplyFX16(Graphics::ManagedSurface &surface, int fx, int x1, int y1, int x2, int y2);
/** The gamma factor of vrtFade at the time in ms, < 0: nothing to do; last: the fade ends */
float vrtFadeFactor(int mode, uint32 elapsed, float seconds, bool *last);
/** The entry of the gamma ramp (starts as value * 257) scaled by the factor */
uint16 vrtFadeRamp(uint16 value, float factor);
/** vrtFade (10006880): mode 1 fades in, mode 2 out, over the seconds; the factor stays after it */
void vrtFade(int mode, float seconds);
/** The factor of the last fade (1.0: none) and the colour channel as the display shows it */
float vrtGetFade();
void vrtSetFade(float factor);
byte vrtGammaChannel(byte value);

/** vrtPutNgb and vrtPutNgbWithShadow (a table: the colour 1 shades the screen); returns the area */
Common::Rect vrtPutNgb8(Graphics::ManagedSurface &surface, const Ngb &ngb, const byte *shadowTable);
/** vrtRectangle, 8 bit: the colour through the shade table, inclusive corners; returns the area */
Common::Rect vrtRectangle8(Graphics::ManagedSurface &surface, int color, int x1, int y1, int x2, int y2, const byte *table);
/** vrtTextOut: the glyphs are DIBs of the font at the offsets, x advances by the character width */
Common::Rect vrtTextOut8(Graphics::ManagedSurface &surface, const Dib16 &font, const uint32 *offsets, const byte *advances, const byte *text, int length, int x, int y);

} // End of namespace NGI

#endif
