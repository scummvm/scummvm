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

#include "agds/font.h"
#include "graphics/managed_surface.h"

namespace AGDS {

Font::Font(Graphics::ManagedSurface *surface, int gw, int gh) : _surface(surface),
																_glyphW(gw), _glyphH(gh) {

	const int cellW = surface->w / 16;
	const int cellH = surface->h / 16;
	for (int ch = 0; ch < 0x100; ++ch) {
		const int cellX = (ch & 0x0f) * cellW;
		const int cellY = (ch >> 4) * cellH;

		Common::Rect bounds;
		for (int y = cellY; y < cellY + MIN(gh, cellH); ++y) {
			const uint32 *pixels = static_cast<const uint32 *>(surface->getBasePtr(cellX, y));
			for (int x = cellX; x < cellX + MIN(gw, cellW); ++x, ++pixels) {
				uint8 a, r, g, b;
				surface->format.colorToARGB(*pixels, a, r, g, b);
				if (a == 0)
					continue;

				const Common::Rect pixel(x, y, x + 1, y + 1);
				if (bounds.isEmpty())
					bounds = pixel;
				else
					bounds.extend(pixel);
			}
		}
		_glyphs[ch] = bounds;
	}
}

void Font::drawChar(Graphics::Surface *dst, uint32 chr, int x, int y, uint32 color) const {
	if (chr >= 0x100)
		return;

	const Common::Rect &srcRect = _glyphs[chr];
	// align to the bottom
	if (!srcRect.isEmpty())
		_surface->blendBlitTo(*dst, x, y + _glyphH - srcRect.height(), Graphics::FLIP_NONE, &srcRect);
}

} // namespace AGDS
