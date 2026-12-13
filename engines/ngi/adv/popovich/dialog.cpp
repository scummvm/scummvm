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

// dialog_drawTextBox (440230): a translucent white box (alpha 127), then the lines
void dialog_drawTextBox(const FontInfo *fontInfo, char **lines, int count, int x1, int bottom, int x2, int color, int textDx, int pad) {
	Graphics::ManagedSurface &surface = g_ngi->_backgroundSurface;
	const int height = fontInfo->_height;
	int y = bottom - height * (count - 1);
	const Common::Rect box(x1, y, x2, count * height + y + 2 * pad);
	const Common::Rect area = box.findIntersectingRect(Common::Rect(0, 0, surface.w, surface.h));

	for (int py = area.top; py < area.bottom; py++) {
		for (int px = area.left; px < area.right; px++) {
			byte r, g, b;

			surface.format.colorToRGB(surface.getPixel(px, py), r, g, b);

			// (255 - alpha) of the picture and alpha of the colour with the alpha 127
			r = (r * 128 + ((color >> 16) & 0xFF) * 127) / 255;
			g = (g * 128 + ((color >> 8) & 0xFF) * 127) / 255;
			b = (b * 128 + (color & 0xFF) * 127) / 255;
			surface.setPixel(px, py, surface.format.RGBToColor(r, g, b));
		}
	}

	for (int i = 0; i < count; i++) {
		vrtPutText(fontInfo, lines[i], textDx + x1, y + pad);
		y += height;
	}
}

} // End of namespace Popovich

} // End of namespace NGI
