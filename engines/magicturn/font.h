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

#ifndef MAGICTURN_FONT_H
#define MAGICTURN_FONT_H

#include "common/rect.h"
#include "common/str.h"

#include "graphics/managed_surface.h"

namespace Image {
class PCXDecoder;
}

namespace MagicTurn {

/** The font of the game, white with a black outline (font1.pcx, font.txt) */
class Font {
public:
	Font();

	/** Returns 0 if the font does not have the character */
	int getCharWidth(byte chr) const { return _charWidths[chr]; }
	int getStringWidth(const Common::String &str) const;

	/** Get the surface that contains all the characters */
	const Graphics::ManagedSurface &getSurface() const { return _surface; }
	static Common::Rect getCharRect(byte chr);

private:
	void loadChar(byte chr, const Image::PCXDecoder &source, int left, int top);
	static bool isInk(const Image::PCXDecoder &source, int x, int y);

	int _charWidths[256];
	Graphics::ManagedSurface _surface;
};

} // End of namespace MagicTurn

#endif // MAGICTURN_FONT_H
