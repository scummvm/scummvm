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

#ifndef HOLLYWOOD_TNBT_FONT_H
#define HOLLYWOOD_TNBT_FONT_H

#include "common/array.h"
#include "common/hashmap.h"
#include "graphics/font.h"

namespace Hollywood {

class ChunkArchive;

namespace NextBigThing {

// RESOURCE.IFZ stores the glyphs as white letters with a black contour over a green key.
class Font : public Graphics::Font {
public:
	enum Size { kSize16, kSize20, kSize26, kSize32, kSize36, kSize42, kSize48 };

	bool load(ChunkArchive &archive, Size size);
	int getFontHeight() const override { return _height; }
	int getMaxCharWidth() const override { return _maxCharWidth; }
	int getCharWidth(uint32 chr) const override;
	int getKerningOffset(uint32 left, uint32 right) const override;
	void drawChar(Graphics::Surface *dst, uint32 chr, int x, int y, uint32 color) const override;

private:
	enum { kGlyphCount = 191, kMissingGlyph = 190, kSpace = 254 };

	struct Glyph {
		uint32 offset;
		byte top, height, width;
	};

	byte glyphIndex(uint32 chr) const;
	byte level(const Glyph &glyph, int x, int y) const;
	int computeKerning(const Glyph &left, const Glyph &right) const;

	Glyph _glyphs[kGlyphCount];
	Common::Array<byte> _pixels;
	Common::HashMap<uint32, byte> _glyphMap;
	byte _height = 0, _spaceWidth = 0, _maxCharWidth = 0;
};

} // End of namespace NextBigThing
} // End of namespace Hollywood

#endif
