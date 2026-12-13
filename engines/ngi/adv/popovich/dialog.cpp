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

#include "ngi/ngi.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Popovich {

// dialog_drawTextBox (440230): vrtRectangle with the alpha blend mode 1, alpha 127, then the lines
void dialog_drawTextBox(const FontInfo *fontInfo, char **lines, int count, int x1, int bottom, int x2, int color, int textDx, int pad) {
	Graphics::ManagedSurface &surface = g_ngi->_backgroundSurface;
	const int height = fontInfo->_height;
	int y = bottom - height * (count - 1);

	// vrtRectangle (Ngi32 100059B0): the corners are inside, clip 0, 0, 799, 599
	const int left = MAX(x1, 0);
	const int right = MIN(x2, surface.w - 1);
	const int top = MAX(y, 0);
	const int low = MIN(count * height + y + 2 * pad, surface.h - 1);

	if (x1 <= surface.w - 1 && x2 >= 0 && y <= surface.h - 1 && count * height + y + 2 * pad >= 0 && right - left + 1 > 0) {
		const int alpha = 127;

		for (int py = top; py <= low; py++) {
			for (int px = left; px <= right; px++) {
				byte a, r, g, b;

				surface.format.colorToARGB(surface.getPixel(px, py), a, r, g, b);

				// sub_10003E10: (picture * (255 - alpha) + colour * alpha) >> 8 of each channel
				r = (r * (255 - alpha) + ((color >> 16) & 0xFF) * alpha) >> 8;
				g = (g * (255 - alpha) + ((color >> 8) & 0xFF) * alpha) >> 8;
				b = (b * (255 - alpha) + (color & 0xFF) * alpha) >> 8;
				surface.setPixel(px, py, surface.format.ARGBToColor(a, r, g, b));
			}
		}

		g_ngi->presentRect(left, top, right - left + 1, low - top + 1);
	}

	for (int i = 0; i < count; i++) {
		vrtPutText(fontInfo, lines[i], textDx + x1, y + pad);
		y += height;
	}
}

} // End of namespace Popovich

} // End of namespace NGI
