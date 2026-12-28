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

#include "common/file.h"
#include "common/textconsole.h"

#include "image/pcx.h"

#include "magicturn/font.h"

namespace MagicTurn {

enum {
	kSourceCharSize = 26,
	kSourceMargin = 20,
	kOutlineSize = 2,
	kCharSize = kSourceCharSize + kOutlineSize * 2,
	kCellSize = 32,
	kCellsPerRow = 16
};

Font::Font() : _charWidths() {
	Common::File file;
	Image::PCXDecoder source;
	if (!file.open("font1.pcx") || !source.loadStream(file) || source.getSurface()->format.bytesPerPixel != 1)
		error("Could not load font1.pcx");
	file.close();
	_surface.create(kCellsPerRow * kCellSize, kCellsPerRow * kCellSize, Graphics::PixelFormat::createFormatRGBA32());

	// Each line has the row and the column of a character, for example "A0 # 'Q'"
	if (!file.open("font.txt"))
		error("Could not open font.txt");
	while (!file.eos()) {
		const Common::String line = file.readLine();
		char row, column, chr;
		if (sscanf(line.c_str(), " %c%c # '%c", &row, &column, &chr) == 3)
			loadChar(chr, source, kSourceMargin + (column - '0') * kSourceCharSize, kSourceMargin + (row - 'A') * kSourceCharSize);
	}
}

bool Font::isInk(const Image::PCXDecoder &source, int x, int y) {
	const byte kMinBrightness = 200;
	byte r, g, b;
	source.getPalette().get(*(const byte *)source.getSurface()->getBasePtr(x, y), r, g, b);
	return r > kMinBrightness && g > kMinBrightness && b > kMinBrightness;
}

void Font::loadChar(byte chr, const Image::PCXDecoder &source, int left, int top) {
	const int kSpacing = 4;
	const int kBlankWidth = 9;
	if (left < 0 || top < 0 || left + kSourceCharSize > source.getSurface()->w || top + kSourceCharSize > source.getSurface()->h)
		error("Invalid position of character %d in font.txt", chr);

	const Common::Rect cell = getCharRect(chr);
	const uint32 white = _surface.format.ARGBToColor(255, 255, 255, 255);
	const uint32 black = _surface.format.ARGBToColor(255, 0, 0, 0);
	int width = kBlankWidth;
	for (int x = 0; x < kSourceCharSize; x++) {
		for (int y = 0; y < kSourceCharSize; y++) {
			if (!isInk(source, left + x, top + y))
				continue;
			width = x + kSpacing;
			for (int dx = -kOutlineSize; dx <= kOutlineSize; dx++) {
				for (int dy = -kOutlineSize; dy <= kOutlineSize; dy++) {
					uint32 *pixel = (uint32 *)_surface.getBasePtr(cell.left + kOutlineSize + x + dx, cell.top + kOutlineSize + y + dy);
					const bool isCorner = ABS(dx) == kOutlineSize && ABS(dy) == kOutlineSize;
					if (!isCorner && *pixel != white)
						*pixel = black;
				}
			}
			*(uint32 *)_surface.getBasePtr(cell.left + kOutlineSize + x, cell.top + kOutlineSize + y) = white;
		}
	}
	_charWidths[chr] = width;
}

Common::Rect Font::getCharRect(byte chr) {
	return Common::Rect(Common::Point(chr % kCellsPerRow * kCellSize, chr / kCellsPerRow * kCellSize), kCharSize, kCharSize);
}

int Font::getStringWidth(const Common::String &str) const {
	int width = 0;
	for (uint i = 0; i < str.size(); i++) {
		if (!_charWidths[(byte)str[i]])
			error("Character %d is not in the font", (byte)str[i]);
		width += _charWidths[(byte)str[i]];
	}
	return width;
}

} // End of namespace MagicTurn
