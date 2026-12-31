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
#include "common/str-enc.h"
#include "common/util.h"
#include "graphics/surface.h"
#include "hollywood/runaway/font.h"
#include "hollywood/runaway/graphics.h"
#include "hollywood/runaway/strings.h"

namespace Hollywood {
namespace {

// The German demo's character table at 0x4641f0 uses DOS 850, with additional
// punctuation in otherwise unused positions. 254 denotes a space.
const byte kGlyphMap[256] = {
	149, 149, 149, 149, 149, 149, 149, 149, 149, 149, 149, 149, 149, 149, 149, 149,
	149, 149, 149, 149, 149, 149, 149, 149, 149, 149, 149, 149, 149, 149, 149, 149,
	254, 83, 149, 89, 112, 90, 113, 149, 68, 69, 149, 71, 77, 70, 79, 75,
	58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 80, 78, 73, 72, 74, 85,
	118, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14,
	15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 87, 76, 88, 149, 107,
	149, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 41,
	42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 149, 149, 149, 91, 149,
	94, 108, 54, 149, 139, 96, 149, 95, 149, 140, 97, 141, 149, 98, 144, 149,
	102, 149, 149, 149, 142, 99, 149, 100, 143, 147, 109, 149, 149, 149, 149, 149,
	53, 55, 56, 57, 40, 86, 149, 149, 84, 114, 149, 149, 149, 82, 110, 111,
	149, 149, 149, 149, 149, 101, 149, 149, 106, 149, 149, 149, 149, 149, 149, 149,
	149, 149, 149, 149, 149, 149, 149, 149, 149, 149, 149, 149, 149, 149, 149, 115,
	116, 149, 149, 145, 149, 149, 103, 149, 146, 149, 149, 149, 149, 149, 149, 149,
	104, 93, 149, 149, 149, 149, 149, 149, 149, 105, 149, 149, 149, 149, 149, 149,
	92, 81, 149, 149, 149, 149, 149, 149, 149, 149, 117, 149, 149, 149, 149, 149,
};

// Localized executables assign their additional accented letters to these
// font slots. The byte values are DOS 852 in Czech, Hungarian and Polish.
const struct {
	Common::Language language;
	byte character;
	byte glyph;
} kLocalizedGlyphs[] = {
	{Common::CS_CZE, 0x84, 149},
	{Common::CS_CZE, 0x85, 126},
	{Common::CS_CZE, 0x89, 149},
	{Common::CS_CZE, 0x8b, 149},
	{Common::CS_CZE, 0x8e, 149},
	{Common::CS_CZE, 0x94, 149},
	{Common::CS_CZE, 0x98, 149},
	{Common::CS_CZE, 0x99, 149},
	{Common::CS_CZE, 0x9b, 135},
	{Common::CS_CZE, 0x9c, 125},
	{Common::CS_CZE, 0x9f, 119},
	{Common::CS_CZE, 0xa6, 138},
	{Common::CS_CZE, 0xa7, 128},
	{Common::CS_CZE, 0xac, 129},
	{Common::CS_CZE, 0xb7, 131},
	{Common::CS_CZE, 0xd2, 130},
	{Common::CS_CZE, 0xd3, 149},
	{Common::CS_CZE, 0xd4, 120},
	{Common::CS_CZE, 0xd5, 132},
	{Common::CS_CZE, 0xd8, 121},
	{Common::CS_CZE, 0xde, 136},
	{Common::CS_CZE, 0xe5, 122},
	{Common::CS_CZE, 0xe6, 134},
	{Common::CS_CZE, 0xe7, 124},
	{Common::CS_CZE, 0xec, 127},
	{Common::CS_CZE, 0xed, 137},
	{Common::CS_CZE, 0xfc, 133},
	{Common::CS_CZE, 0xfd, 123},
	{Common::HU_HUN, 0x8a, 161},
	{Common::HU_HUN, 0x8b, 160},
	{Common::HU_HUN, 0xeb, 163},
	{Common::HU_HUN, 0xfb, 162},
	{Common::IT_ITA, 0xb7, 155},
	{Common::IT_ITA, 0xd4, 156},
	{Common::IT_ITA, 0xde, 157},
	{Common::IT_ITA, 0xe3, 158},
	{Common::IT_ITA, 0xeb, 159},
	{Common::PL_POL, 0x86, 173},
	{Common::PL_POL, 0x88, 175},
	{Common::PL_POL, 0x8d, 170},
	{Common::PL_POL, 0x8f, 165},
	{Common::PL_POL, 0x97, 169},
	{Common::PL_POL, 0x98, 177},
	{Common::PL_POL, 0x9d, 167},
	{Common::PL_POL, 0xa4, 164},
	{Common::PL_POL, 0xa5, 172},
	{Common::PL_POL, 0xa8, 166},
	{Common::PL_POL, 0xa9, 174},
	{Common::PL_POL, 0xab, 178},
	{Common::PL_POL, 0xbd, 171},
	{Common::PL_POL, 0xbe, 179},
	{Common::PL_POL, 0xe3, 168},
	{Common::PL_POL, 0xe4, 176},
};

} // End of anonymous namespace

uint16 RunawayFont::getColor(byte index) {
	// Original font palette, shared by captions, dialogue choices and speech.
	static const byte colors[][3] = {
		{255, 255, 255}, {0, 0, 0}, {255, 223, 206}, {189, 166, 148},
		{140, 125, 107}, {255, 255, 255}, {148, 174, 206}, {99, 117, 140},
		{66, 65, 66}, {189, 166, 148}, {255, 223, 206}, {255, 255, 255},
		{0, 0, 0}, {158, 167, 0}, {255, 124, 165}, {189, 166, 148},
		{255, 223, 206}, {202, 78, 167}, {107, 189, 200}, {83, 216, 63},
		{57, 186, 240}, {216, 213, 63}, {168, 128, 210}, {63, 47, 47},
		{242, 36, 103}, {255, 146, 70}, {147, 188, 242}, {186, 219, 149},
		{193, 242, 36}, {228, 151, 255}, {43, 237, 247}, {81, 162, 255},
		{165, 223, 193}, {255, 224, 74}, {134, 229, 255}, {82, 236, 27},
		{228, 54, 54}, {189, 149, 49}, {252, 106, 46}
	};
	assert(index < ARRAYSIZE(colors));
	return kRunawayRGB565.RGBToColor(colors[index][0], colors[index][1], colors[index][2]);
}

bool RunawayFont::loadDOS(Common::Array<byte> pixels, const Common::Array<byte> &metrics, Common::Language language) {
	if (!loadGlyphs(Common::move(pixels), metrics, 2, 28))
		return false;
	setLanguage(language);
	return true;
}

bool RunawayFont::loadWindows(Common::Array<byte> pixels, const Common::Array<byte> &metrics, Common::CodePage codePage) {
	static const byte glyphs[] = {
		190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190,
		190, 190, 92, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190,
		254, 83, 81, 89, 112, 180, 113, 90, 68, 69, 190, 71, 77, 70, 79, 75,
		58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 80, 78, 73, 72, 74, 85,
		118, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14,
		15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 87, 76, 88, 190, 107,
		190, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 41,
		42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 190, 190, 190, 91, 190,
		190, 190, 190, 190, 190, 187, 190, 190, 190, 190, 190, 190, 153, 190, 190, 190,
		190, 90, 90, 190, 190, 190, 70, 190, 190, 190, 190, 190, 154, 190, 190, 190,
		190, 82, 190, 190, 115, 190, 190, 190, 190, 106, 190, 110, 190, 190, 114, 190,
		190, 190, 181, 190, 190, 190, 190, 117, 190, 190, 190, 111, 188, 190, 190, 84,
		155, 101, 182, 190, 144, 190, 190, 94, 156, 102, 183, 145, 157, 103, 184, 146,
		190, 86, 158, 104, 185, 190, 147, 190, 190, 159, 105, 186, 109, 190, 190, 93,
		96, 53, 148, 189, 139, 190, 190, 95, 97, 54, 149, 140, 98, 55, 150, 141,
		116, 40, 99, 56, 151, 190, 142, 190, 190, 100, 57, 152, 108, 190, 190, 143,
	};
	if (metrics.size() != 191 * 7 || !loadGlyphs(Common::move(pixels), metrics, 4, 30))
		return false;
	memcpy(_glyphMap, glyphs, sizeof(_glyphMap));
	if (codePage == Common::kWindows1250) {
		// Double acute vowels in both Hungarian fonts.
		_glyphMap[0xf5] = 160; // ő
		_glyphMap[0xd5] = 161; // Ő
		_glyphMap[0xfb] = 162; // ű
		_glyphMap[0xdb] = 163; // Ű
		_glyphMap[0x84] = 92;
		_glyphMap[0x94] = 81;
		_glyphMap['*'] = 117; // Use the middle dot for censored text.
	}
	_windowsGlyphs = true;
	_missingGlyph = _glyphs.size() - 1;
	byte high[128];
	for (uint i = 0; i < ARRAYSIZE(high); ++i)
		high[i] = 128 + i;
	_characters = Common::U32String((const char *)high, ARRAYSIZE(high), codePage);
	return true;
}

bool RunawayFont::loadGlyphs(Common::Array<byte> pixels, const Common::Array<byte> &metrics, uint offsetBytes, uint maxWidth) {
	const uint stride = offsetBytes + 3;
	if ((offsetBytes != 2 && offsetBytes != 4) || metrics.empty() || metrics.size() % stride || metrics.size() / stride > 255)
		return false;
	_maxCharWidth = 28;
	_pixels = Common::move(pixels);
	_glyphs.resize(metrics.size() / stride);
	for (uint i = 0; i < _glyphs.size(); ++i) {
		const byte *data = &metrics[i * stride];
		Glyph &glyph = _glyphs[i];
		glyph.offset = offsetBytes == 2 ? READ_LE_UINT16(data) : READ_LE_UINT32(data);
		glyph.top = data[offsetBytes];
		glyph.height = data[offsetBytes + 1];
		glyph.width = data[offsetBytes + 2];
		_maxCharWidth = MAX(_maxCharWidth, glyph.width);
		if (glyph.width > maxWidth || glyph.top + glyph.height > 28 || glyph.offset > _pixels.size() ||
				glyph.width * glyph.height > _pixels.size() - glyph.offset)
			return false;
	}
	// Native 0x40ee40 packs adjacent contours, trying up to five pixels
	// of overlap. Value 17 contributes only to the left glyph's spacing.
	_kerning.resize(_glyphs.size() * _glyphs.size());
	for (uint left = 0; left < _glyphs.size(); ++left) {
		const Glyph &a = _glyphs[left];
		for (uint right = 0; right < _glyphs.size(); ++right) {
			const Glyph &b = _glyphs[right];
			int shift = 1;
			for (; shift < 5; ++shift) {
				bool collision = false;
				for (uint y = 0; y < b.height && !collision; ++y) {
					const int ay = b.top + y - a.top;
					if (ay < 0 || ay >= a.height)
						continue;
					for (uint x = 0; x < b.width; ++x) {
						const int ax = a.width - shift + x;
						if (ax >= 0 && ax < a.width && _pixels[b.offset + y * b.width + x] < 17 &&
								_pixels[a.offset + ay * a.width + ax] < 18) {
							collision = true;
							break;
						}
					}
				}
				if (collision)
					break;
				if (shift >= b.width) {
					shift = 1;
					break;
				}
			}
			_kerning[left * _glyphs.size() + right] = -shift;
		}
	}
	return true;
}

void RunawayFont::setLanguage(Common::Language language) {
	_windowsGlyphs = false;
	memcpy(_glyphMap, kGlyphMap, sizeof(_glyphMap));
	_missingGlyph = _glyphs.size() <= 119 ? 255 : _glyphs.size() - 1;
	// English CD and GOG releases retain the DOS character mapping, moving
	// only the missing-character box to the end of their larger fonts.
	if (_glyphs.size() == 161 || _glyphs.size() == 181) {
		for (uint i = 0; i < ARRAYSIZE(_glyphMap); ++i) {
			if (_glyphMap[i] == 149)
				_glyphMap[i] = _missingGlyph;
		}
	}
	// Museum and Spanish tables use the first 117 and 119 glyphs respectively,
	// marking unsupported characters with 255, without a fallback picture.
	if (_glyphs.size() <= 119) {
		for (uint i = 0; i < ARRAYSIZE(_glyphMap); ++i) {
			if (_glyphMap[i] >= _glyphs.size() && _glyphMap[i] != 254)
				_glyphMap[i] = _missingGlyph;
		}
	}
	// French circumflex vowels and ligatures occupy the same slots in the
	// demo (0x46f1e0), DVD (0x5a6210) and iOS fonts. Italian and Dutch share these glyphs.
	_frenchGlyphs = _glyphs.size() == 156 || (_glyphs.size() == 161 && language == Common::NL_NLD) ||
		((_glyphs.size() == 161 || _glyphs.size() == 181) && (language == Common::FR_FRA || language == Common::IT_ITA));
	if (_frenchGlyphs) {
		for (uint i = 0; i < ARRAYSIZE(_glyphMap); ++i) {
			if (_glyphMap[i] == 149)
				_glyphMap[i] = _missingGlyph;
		}
		_glyphMap[0x83] = 148;
		_glyphMap[0x88] = 149;
		_glyphMap[0x8c] = 150;
		_glyphMap[0x93] = 151;
		_glyphMap[0x96] = 152;
	}
	for (uint i = 0; i < ARRAYSIZE(kLocalizedGlyphs); ++i) {
		if (kLocalizedGlyphs[i].language == language)
			_glyphMap[kLocalizedGlyphs[i].character] = kLocalizedGlyphs[i].glyph;
	}
	char bytes[128];
	for (uint i = 0; i < 128; ++i)
		bytes[i] = i + 128;
	_characters = Common::U32String(bytes, 128, RunawayStrings::codePage(language));
}

uint RunawayFont::glyphIndex(uint32 chr) const {
	// These signs use game-specific positions rather than their DOS codes.
	if (!_windowsGlyphs) {
		switch (chr) {
		case 0x201c: return 92;
		case 0x201d: return 81;
		case 0x201e: return 92;
		case '\'': return 90;
		case '"': return 81;
		case 0x0152: return _frenchGlyphs ? 153 : _missingGlyph;
		case 0x0153: return _frenchGlyphs ? 154 : _missingGlyph;
		}
	}
	if (chr < 128)
		return _glyphMap[chr];
	for (uint i = 0; i < _characters.size(); ++i) {
		if (_characters[i] == chr)
			return _glyphMap[i + 128];
	}
	return _missingGlyph;
}

int RunawayFont::getCharWidth(uint32 chr) const {
	const uint glyph = glyphIndex(chr);
	return glyph == 254 ? 8 : glyph < _glyphs.size() ? _glyphs[glyph].width : 0;
}

int RunawayFont::getKerningOffset(uint32 left, uint32 right) const {
	const uint a = glyphIndex(left), b = glyphIndex(right);
	return !left || !right || a >= _glyphs.size() || b >= _glyphs.size() ? 0 : _kerning[a * _glyphs.size() + b];
}

void RunawayFont::drawChar(Graphics::Surface *dst, uint32 chr, int x, int y, uint32 color) const {
	const uint index = glyphIndex(chr);
	if (index >= _glyphs.size() || dst->format.bytesPerPixel != 2)
		return;
	const Glyph &glyph = _glyphs[index];
	const uint r = (color >> 11) & 31, g = (color >> 5) & 63, b = color & 31;
	for (uint row = 0; row < glyph.height; ++row) {
		const int dy = y + glyph.top + row;
		if (dy < 0 || dy >= dst->h)
			continue;
		for (uint column = 0; column < glyph.width; ++column) {
			const int dx = x + column;
			const byte level = _pixels[glyph.offset + row * glyph.width + column];
			if (dx < 0 || dx >= dst->w || level >= 17)
				continue;
			const uint16 pixel = (((r * level + 8) / 16) << 11) |
				(((g * level + 8) / 16) << 5) | ((b * level + 8) / 16);
			uint16 *out = (uint16 *)dst->getBasePtr(dx, dy);
			// The native text buffer keeps the brighter of overlapping glyphs.
			*out = MAX<uint16>(*out, pixel);
		}
	}
}

void RunawayFont::drawMenuString(Graphics::Surface *dst, const Common::U32String &text, int x, int y, int width,
		uint16 color, Graphics::TextAlign align) const {
	if (text.empty() || width <= 0 || dst->format.bytesPerPixel != 2)
		return;
	const int textWidth = getStringWidth(text);
	const int left = MAX(0, x), right = MIN<int>(dst->w, x + width);
	if (left >= right)
		return;
	if (align == Graphics::kTextAlignCenter)
		x += (width - textWidth) / 2;
	else if (align == Graphics::kTextAlignRight)
		x += width - textWidth;
	Common::Array<byte> coverage;
	coverage.resize((right - left) * getFontHeight());
	memset(coverage.data(), 255, coverage.size());
	uint32 previous = 0;
	for (uint i = 0; i < text.size(); ++i) {
		const uint32 chr = text[i];
		x += getKerningOffset(previous, chr);
		const uint index = glyphIndex(chr);
		if (index < _glyphs.size()) {
			const Glyph &glyph = _glyphs[index];
			for (uint row = 0; row < glyph.height; ++row) {
				const int dy = y + glyph.top + row;
				if (dy < 0 || dy >= dst->h)
					continue;
				for (uint column = 0; column < glyph.width; ++column) {
					const int dx = x + column;
					const byte level = _pixels[glyph.offset + row * glyph.width + column];
					if (dx < left || dx >= right || level >= 18)
						continue;
					byte &covered = coverage[(glyph.top + row) * (right - left) + dx - left];
					uint16 &pixel = *(uint16 *)dst->getBasePtr(dx, dy);
					// Native menu text compares glyph coverage, not the background color.
					if (level == 17) {
						if (covered == 255) {
							pixel = (((pixel >> 11) * 2 / 3) << 11) |
								((((pixel >> 5) & 63) * 2 / 3) << 5) | ((pixel & 31) * 2 / 3);
							covered = 17;
						}
					} else if (covered >= 17 || level > covered) {
						pixel = ((((color >> 11) * level + 8) / 16) << 11) |
							(((((color >> 5) & 63) * level + 8) / 16) << 5) | (((color & 31) * level + 8) / 16);
						covered = level;
					}
				}
			}
		}
		x += getCharWidth(chr);
		previous = chr;
	}
}

} // End of namespace Hollywood
