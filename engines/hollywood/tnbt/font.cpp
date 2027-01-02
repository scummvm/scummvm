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
#include "common/ustr.h"
#include "common/util.h"
#include "graphics/surface.h"
#include "hollywood/resource.h"
#include "hollywood/tnbt/font.h"

namespace Hollywood {
namespace NextBigThing {

// Glyphs of the Windows-1252 characters from 32 to 255.
static const byte kGlyphs[] = {
	254, 83, 81, 89, 112, 180, 113, 90, 68, 69, 190, 71, 77, 70, 79, 75,
	58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 80, 78, 73, 72, 74, 85,
	118, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14,
	15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 87, 76, 88, 190, 107,
	190, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 41,
	42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 115, 190, 116, 91, 190,
	190, 190, 190, 190, 190, 187, 190, 190, 190, 190, 190, 190, 154, 190, 190, 190,
	190, 90, 90, 190, 190, 190, 70, 190, 190, 190, 190, 190, 153, 190, 190, 190,
	190, 82, 190, 190, 190, 190, 190, 190, 190, 106, 115, 110, 190, 190, 114, 190,
	116, 190, 181, 190, 190, 190, 190, 117, 190, 190, 116, 111, 188, 190, 190, 84,
	155, 101, 182, 190, 144, 190, 190, 94, 156, 102, 183, 145, 157, 103, 184, 146,
	190, 86, 158, 104, 185, 190, 147, 190, 190, 159, 105, 186, 109, 190, 190, 93,
	96, 53, 148, 189, 139, 190, 190, 95, 97, 54, 149, 140, 98, 55, 150, 141,
	190, 40, 99, 56, 151, 190, 142, 190, 190, 100, 57, 152, 108, 190, 190, 143
};

static const struct {
	byte chunk, height, spaceWidth;
} kFonts[] = {
	{57, 16, 5}, {5, 20, 6}, {7, 26, 8}, {9, 32, 10}, {11, 36, 11}, {13, 42, 13}, {15, 48, 15}
};

bool Font::load(ChunkArchive &archive, Size size) {
	const uint kGlyphSize = 7;
	Common::Array<byte> metrics;
	if (!archive.readVariableChunk(kFonts[size].chunk, metrics) || metrics.size() != kGlyphCount * kGlyphSize ||
			!archive.readVariableChunk(kFonts[size].chunk + 1, _pixels))
		return false;
	_height = kFonts[size].height;
	_spaceWidth = _maxCharWidth = kFonts[size].spaceWidth;
	for (uint i = 0; i < kGlyphCount; ++i) {
		const byte *data = &metrics[i * kGlyphSize];
		Glyph &glyph = _glyphs[i];
		glyph.offset = READ_LE_UINT32(data);
		glyph.top = data[4];
		glyph.height = data[5];
		glyph.width = data[6];
		_maxCharWidth = MAX(_maxCharWidth, glyph.width);
		if (glyph.top + glyph.height > _height || glyph.offset > _pixels.size() ||
				glyph.width * glyph.height * 3u > _pixels.size() - glyph.offset)
			return false;
	}

	_glyphMap.clear();
	for (uint i = 0; i < ARRAYSIZE(kGlyphs); ++i) {
		const char chr = (char)(i + 32);
		if (kGlyphs[i] != kMissingGlyph)
			_glyphMap[Common::U32String(&chr, 1, Common::kWindows1252)[0]] = kGlyphs[i];
	}
	return true;
}

byte Font::glyphIndex(uint32 chr) const {
	return _glyphMap.getValOrDefault(chr, kMissingGlyph);
}

byte Font::level(const Glyph &glyph, int x, int y) const {
	y -= glyph.top;
	if (x < 0 || x >= glyph.width || y < 0 || y >= glyph.height)
		return 0;
	const byte *pixel = &_pixels[glyph.offset + (y * glyph.width + x) * 3];
	return pixel[0] ? (pixel[0] + pixel[1] + pixel[2]) / 3 : 0;
}

// The original moves the right glyph over the left one until their letters are about to touch.
int Font::computeKerning(const Glyph &left, const Glyph &right) const {
	const int kLight = 95, kDark = 15;
	static const int8 kNear[][2] = {{0, 0}, {0, -1}, {0, 1}, {-1, 0}, {1, 0}};
	static const int8 kFar[][2] = {{0, -2}, {0, 2}, {-2, 0}, {2, 0}};
	const int limit = right.width > _spaceWidth ? right.width / 3 : right.width / 2;
	for (int shift = 1; shift <= left.width; ++shift) {
		if (shift >= limit)
			return -shift;
		for (int y = MAX<int>(right.top, 1); y < MIN(right.top + right.height, _height - 1); ++y) {
			for (int x = 0; x < right.width; ++x) {
				const int light = level(right, x, y);
				if (!light)
					continue;
				const int leftX = left.width - shift + x;
				for (const int8 *offset : kNear) {
					const int other = level(left, leftX + offset[0], y + offset[1]);
					if (other - light > kLight || (light > kDark && other > kLight))
						return -shift;
				}
				for (const int8 *offset : kFar) {
					if (light > kDark && level(left, leftX + offset[0], y + offset[1]) > kLight)
						return -shift;
				}
			}
		}
	}
	return -left.width;
}

int Font::getCharWidth(uint32 chr) const {
	const byte glyph = glyphIndex(chr);
	return glyph == kSpace ? _spaceWidth : _glyphs[glyph].width;
}

int Font::getKerningOffset(uint32 left, uint32 right) const {
	const byte a = glyphIndex(left), b = glyphIndex(right);
	return !left || !right || a == kSpace || b == kSpace ? 0 : computeKerning(_glyphs[a], _glyphs[b]);
}

void Font::drawChar(Graphics::Surface *dst, uint32 chr, int x, int y, uint32 color) const {
	const byte index = glyphIndex(chr);
	if (index == kSpace || dst->format.bytesPerPixel != 4)
		return;
	const Glyph &glyph = _glyphs[index];
	byte r, g, b;
	dst->format.colorToRGB(color, r, g, b);
	const byte *pixel = &_pixels[glyph.offset];
	for (int dy = y + glyph.top; dy < y + glyph.top + glyph.height; ++dy) {
		for (int dx = x; dx < x + glyph.width; ++dx, pixel += 3) {
			// The green that exceeds the gray level is the transparency.
			const uint light = pixel[0], under = MAX(pixel[1] - pixel[0], 0);
			if (dx < 0 || dx >= dst->w || dy < 0 || dy >= dst->h || under == 255)
				continue;
			uint32 *out = (uint32 *)dst->getBasePtr(dx, dy);
			byte r2, g2, b2;
			dst->format.colorToRGB(*out, r2, g2, b2);
			*out = dst->format.RGBToColor((r * light + r2 * under) / 255, (g * light + g2 * under) / 255,
				(b * light + b2 * under) / 255);
		}
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
