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

#ifndef NGI_MDREAM_ALBUM_GFX_H
#define NGI_MDREAM_ALBUM_GFX_H

#include "common/array.h"
#include "common/rect.h"

#include "ngi/gfx.h"

namespace NGI {

namespace Mdream {

/** A picture of 8 bit pixels in rows from the bottom (the CB form of the DIB header of the exe) */
struct Dib {
	int _x = 0;
	int _y = 0;
	int _width = 0;
	int _height = 0;
	uint32 _flags = 0;
	Common::Array<byte> _pixels;

	/** Bytes of a row: the width up to a multiple of 4 */
	int stride() const { return 4 * ((_width + 3) / 4); }
	/** The pixel at x, y counted from the top (gfx_getPixel), 0 outside */
	byte pixel(int x, int y) const;
	/** The row y counted from the top, null outside */
	byte *row(int y);
	const byte *row(int y) const;
	/** The size and the pixels are set, the pixels are 0 */
	void create(int width, int height);
};

/** Palette_findColor (416AF0): the first entry that is white, 0 when there is none */
byte paletteWhite();
/** Palette_findColor (416AF0): the first entry that is black, 0 when there is none */
byte paletteBlack();

/** Decode (417340): the run length picture turns into rows, the gaps are white */
Dib decodeBitmap(const Bitmap &bitmap);
/** Encode (4176C0): a run length bitmap, the white pixels are gaps */
Bitmap *encodeBitmap(const Dib &dib);
/** The picture as the screen shows it (gfx_putDib 417910): white is transparent */
Bitmap *displayBitmap(const Dib &dib);
/** CutPicture (417AA0): the rectangle of the picture, the size is clipped to the picture */
Dib cutDib(const Dib &src, int x, int y, int width, int height);
/** gfx_blitKeyed (418A50): the pixels of src that are not white go to dest at x, y */
void blitKeyed(Dib &dest, const Dib &src, int x, int y);
/** sub_418B80: a picture of the size of small, filled with colour, with small and hint on it */
Dib makeHintDib(byte colour, const Dib &small, const Dib *hint);
/** gfx_replaceColor (418DF0) */
void replaceColor(Dib &dib, byte oldColour, byte newColour);
/** gfx_remapColors (418ED0): a pixel of the table of source colours gets its target colour */
void remapColors(Dib &dib, int count, const int *source, const int *target);
/** gfx_markUsedColors (418FE0): used[colour] = 1 for every colour that the picture has */
void markUsedColors(const Dib &dib, int *used);
/** gfx_recolorByPick (4190D0): the pixels of the colour at x, y get newColour in dest */
void recolorByPick(Dib &dib, byte newColour, int x, int y, Dib *dest);
/** gfx_dibsOverlap (418720) with the pictures both at 0, 0: a pixel that is not white in both */
bool dibsOverlap(const Dib &first, const Dib &second);
/** sub_4196F0: the region of the mask around the seed, with the pixels of the colours */
Dib extractRegion(const Dib &mask, const Dib &colours, Common::Point *seed, Common::Point *origin);
/** gfx_drawBlackBorder (419B60): the border of one pixel is black */
void drawBlackBorder(Dib &dib);

} // End of namespace Mdream

} // End of namespace NGI

#endif
