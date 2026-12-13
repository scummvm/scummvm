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

#include "common/endian.h"

#include "ngi/ngi.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Popovich {

// FONTnn.EFT as read in Ngi32.dll: "Efnt", uint32 height, spacing, unknown, then 256 records
// of {offset, width} and from 0x810 the glyphs of width * height bytes (not 0 = pixel)
// The colour (FontInfo[2]) is 0x00RRGGBB, the virtual screen is 32 bit

enum {
	kRecords = 0x10,
	kGlyphs = 0x810
};

// ngiGetFntInfo (Ngi32 100010F0)
void ngiGetFntInfo(const byte *file, FontInfo *info) {
	info->_file = file;
	info->_height = READ_LE_UINT32(file + 4);
	info->_spacing = READ_LE_UINT32(file + 8);
	info->_color = 0xFFFF;
	info->_field4 = READ_LE_UINT32(file + 12);
}

// ngiGetTextWidth (Ngi32 10006F20)
int ngiGetTextWidth(const FontInfo *info, const char *text) {
	int width = 0;

	for (; *text; text++) {
		const byte *record = info->_file + kRecords + 8 * (byte)text[0];

		width += READ_LE_UINT32(record + 4) + info->_spacing;
	}

	return width;
}

// vrtPutText (Ngi32 10006DF0): a line or glyph that does not fit the clip is skipped
void vrtPutText(const FontInfo *info, const char *text, int x, int y) {
	Graphics::ManagedSurface &surface = g_ngi->_backgroundSurface;
	const uint32 color = surface.format.RGBToColor((info->_color >> 16) & 0xFF, (info->_color >> 8) & 0xFF, info->_color & 0xFF);
	const int right = surface.w - 1;
	const int bottom = surface.h - 1;

	if (y < 0 || info->_height + y >= bottom)
		return;

	const int first = MAX(x, 0);

	for (; *text; text++) {
		const byte *record = info->_file + kRecords + 8 * (byte)text[0];
		const uint32 offset = READ_LE_UINT32(record);
		const int width = READ_LE_UINT32(record + 4);
		const byte *glyph = info->_file + kGlyphs + offset;

		if (x >= 0 && width + x < right) {
			for (int row = 0; row < info->_height; row++) {
				for (int col = 0; col < width; col++) {
					if (glyph[row * width + col])
						surface.setPixel(x + col, y + row, color);
				}
			}
		}

		x += width + info->_spacing;
	}

	// the screen shows what a drawing call changed
	if (x > first)
		g_ngi->presentRect(first, y, MIN(x, right + 1) - first, info->_height);
}

// vrtRectangle (Ngi32 100059B0): both corners are inside, the colour is 0x00RRGGBB
void vrtRectangle(uint32 color, int x1, int y1, int x2, int y2) {
	Graphics::ManagedSurface &surface = g_ngi->_backgroundSurface;
	const Common::Rect area = Common::Rect(x1, y1, x2 + 1, y2 + 1).findIntersectingRect(Common::Rect(0, 0, surface.w, surface.h));

	if (area.isEmpty())
		return;

	surface.fillRect(area, surface.format.RGBToColor((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF));
	g_ngi->presentRect(area.left, area.top, area.width(), area.height());
}

} // End of namespace Popovich

} // End of namespace NGI
