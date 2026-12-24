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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY1_FONT_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY1_FONT_H

#include "common/array.h"
#include "common/language.h"
#include "common/ustr.h"
#include "graphics/font.h"

namespace Hollywood {

// RESOURCE.000 stores antialiased glyphs, including their contour masks.
class RunawayFont : public Graphics::Font {
public:
	bool load(bool menuFont = false, bool museum = false, Common::Language language = Common::EN_ANY);
	bool loadTurtleDemo(Common::Array<byte> pixels, const Common::Array<byte> &metrics, Common::CodePage codePage = Common::kWindows1252);
	void setLanguage(Common::Language language);
	static uint16 getColor(byte index);
	int getFontHeight() const override { return 28; }
	int getMaxCharWidth() const override { return _maxCharWidth; }
	int getCharWidth(uint32 chr) const override;
	int getKerningOffset(uint32 left, uint32 right) const override;
	void drawChar(Graphics::Surface *dst, uint32 chr, int x, int y, uint32 color) const override;
	void drawMenuString(Graphics::Surface *dst, const Common::U32String &text, int x, int y, int width,
		uint16 color, Graphics::TextAlign align = Graphics::kTextAlignLeft) const;

private:
	bool load(Common::Array<byte> pixels, const Common::Array<byte> &metrics, uint offsetBytes, Common::Language language, uint maxWidth = 28);
	struct Glyph {
		uint32 offset;
		byte top, height, width;
	};
	uint glyphIndex(uint32 chr) const;
	Common::Array<Glyph> _glyphs;
	Common::Array<int8> _kerning;
	byte _glyphMap[256];
	byte _missingGlyph = 255, _maxCharWidth = 28;
	bool _frenchGlyphs = false, _windowsGlyphs = false;
	Common::Array<byte> _pixels;
	Common::U32String _characters;
};

} // End of namespace Hollywood

#endif
