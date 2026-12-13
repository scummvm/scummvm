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
	/** [4] header +12 */
	int _field4 = 0;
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
/** vrtRectangle: both corners are inside, colour 0x00RRGGBB; alpha < 255 is blend mode 1 */
void vrtRectangle(uint32 color, int x1, int y1, int x2, int y2, byte alpha = 0xFF);

} // End of namespace NGI

#endif
