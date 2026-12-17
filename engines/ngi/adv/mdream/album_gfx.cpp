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
#include "ngi/adv/mdream/album_gfx.h"

namespace NGI {

namespace Mdream {

namespace {

byte findColor(uint32 rgb) {
	const Palette &palette = *g_ngi->_globalPalette;

	for (int i = 0; i < 256; i++) {
		if ((palette.pal[i] & 0xFFFFFF) == rgb)
			return i;
	}

	return 0;
}

// the crash guard for a row that reaches over the pixels of the picture
int rowBytes(const Dib &dib, int memoryRow) {
	return memoryRow >= 0 && memoryRow < dib._height ? dib.stride() * memoryRow : -1;
}

} // End of namespace

byte Dib::pixel(int x, int y) const {
	const byte *line = row(y);

	return line && x >= 0 && x < _width ? line[x] : 0;
}

byte *Dib::row(int y) {
	const int offset = rowBytes(*this, _height - y - 1);

	return offset < 0 ? nullptr : _pixels.data() + offset;
}

const byte *Dib::row(int y) const {
	const int offset = rowBytes(*this, _height - y - 1);

	return offset < 0 ? nullptr : _pixels.data() + offset;
}

void Dib::create(int width, int height) {
	_width = width;
	_height = height;
	_pixels.clear();
	_pixels.resize(stride() * height);
}

// Palette_findColor (416AF0)
byte paletteWhite() {
	return findColor(0xFFFFFF);
}

byte paletteBlack() {
	return findColor(0);
}

// Decode (417340)
Dib decodeBitmap(const Bitmap &bitmap) {
	Dib dib;

	dib._x = bitmap._x;
	dib._y = bitmap._y;
	dib.create(bitmap._width, bitmap._height);

	const byte white = paletteWhite();

	if (!bitmap._dib)
		return dib;

	if (bitmap._type != static_cast<int>(MKTAG('R', 'B', 0, 0))) {
		// a picture in rows is taken as it is
		const uint size = MIN<uint>(dib._pixels.size(), bitmap._dib->size());

		if (size)
			memcpy(dib._pixels.data(), bitmap._dib->data(), size);

		dib._flags = bitmap._flags;
		return dib;
	}

	const Common::Array<byte> &data = *bitmap._dib;
	const int stride = dib.stride();
	const int height = bitmap._height;
	uint pos = 0;
	int column = 0;
	int line = 0;

	memset(dib._pixels.data(), white, dib._pixels.size());

	while (pos + 1 < data.size()) {
		const uint count = data[pos];
		const uint code = data[pos + 1];

		pos += 2;

		if (count) {
			for (uint i = 0; i < count; i++) {
				if (line < height && column + static_cast<int>(i) < stride)
					dib._pixels[stride * line + column + i] = code;
			}

			column += count;
			continue;
		}

		if (code == 0) {
			column = 0;
			line++;
		} else if (code == 1) {
			break;
		} else if (code == 2) {
			if (pos + 1 >= data.size())
				break;

			column += data[pos];
			line += data[pos + 1];
			pos += 2;
		} else {
			if (pos + code > data.size())
				break;

			for (uint i = 0; i < code; i++) {
				if (line < height && column + static_cast<int>(i) < stride)
					dib._pixels[stride * line + column + i] = data[pos + i];
			}

			column += code;
			pos += code;

			if (pos & 1)
				pos++;
		}
	}

	dib._flags = white | 0x1000000;

	return dib;
}

// Encode (4176C0)
Bitmap *encodeBitmap(const Dib &dib) {
	const byte white = paletteWhite();
	const int stride = dib.stride();
	Common::Array<byte> out;

	for (int line = 0; line < dib._height; line++) {
		const byte *src = dib._pixels.data() + stride * line;
		int column = 0;

		while (column < dib._width) {
			const byte colour = src[column];
			int count = 0;

			while (column < dib._width && count < 255) {
				const byte next = column + 1 < stride ? src[column + 1] : colour;

				count++;
				column++;

				if (next != colour)
					break;
			}

			if (colour == white) {
				out.push_back(0);
				out.push_back(2);
				out.push_back(count);
				out.push_back(0);
			} else {
				out.push_back(count);
				out.push_back(colour);
			}
		}

		out.push_back(0);
		out.push_back(0);
	}

	out.push_back(0);
	out.push_back(1);

	Bitmap *bitmap = new Bitmap();

	bitmap->_x = 0;
	bitmap->_y = 0;
	bitmap->_width = dib._width;
	bitmap->_height = dib._height;
	bitmap->_type = MKTAG('R', 'B', 0, 0);
	bitmap->_dataSize = out.size();
	bitmap->_flags = 0x100000FF;
	bitmap->setDib(out.data(), out.size());

	return bitmap;
}

// gfx_putDib (417910): every picture is drawn encoded, the white pixels are gaps
Bitmap *displayBitmap(const Dib &dib) {
	Bitmap *bitmap = encodeBitmap(dib);

	bitmap->_x = dib._x;
	bitmap->_y = dib._y;

	return bitmap;
}

// CutPicture (417AA0)
Dib cutDib(const Dib &src, int x, int y, int width, int height) {
	if (x + width >= src._width)
		width = src._width - x;

	if (y + height >= src._height)
		height = src._height - y;

	Dib dib;

	dib.create(MAX(width, 0), MAX(height, 0));

	const int stride = dib.stride();

	for (int line = 0; line < height; line++) {
		const int offset = src.stride() * (src._height - height - y + line) + x;

		for (int i = 0; i < stride; i++) {
			if (offset + i >= 0 && offset + i < static_cast<int>(src._pixels.size()))
				dib._pixels[stride * line + i] = src._pixels[offset + i];
		}
	}

	return dib;
}

// gfx_blitKeyed (418A50)
void blitKeyed(Dib &dest, const Dib &src, int x, int y) {
	const byte white = paletteWhite();

	for (int line = 0; line < src._height; line++) {
		const byte *from = src._pixels.data() + src.stride() * line;
		const int offset = dest.stride() * (y + line) + x;

		for (int i = 0; i < src._width; i++) {
			if (from[i] != white && offset + i >= 0 && offset + i < static_cast<int>(dest._pixels.size()))
				dest._pixels[offset + i] = from[i];
		}
	}
}

// sub_418B80
Dib makeHintDib(byte colour, const Dib &small, const Dib *hint) {
	Dib dib;

	dib.create(small._width, small._height);
	dib._flags = paletteWhite() | 0x1000000;
	memset(dib._pixels.data(), colour, dib._pixels.size());

	// the rest of the rows is 0
	for (int line = 0; line < dib._height; line++)
		memset(dib._pixels.data() + dib.stride() * line + dib._width, 0, dib.stride() - dib._width);

	blitKeyed(dib, small, 0, 0);

	if (hint)
		blitKeyed(dib, *hint, small._width - hint->_width - 4, 4);

	return dib;
}

// gfx_replaceColor (418DF0)
void replaceColor(Dib &dib, byte oldColour, byte newColour) {
	for (uint i = 0; i < dib._pixels.size(); i++) {
		if (dib._pixels[i] == oldColour && static_cast<int>(i % dib.stride()) < dib._width)
			dib._pixels[i] = newColour;
	}
}

// gfx_remapColors (418ED0)
void remapColors(Dib &dib, int count, const int *source, const int *target) {
	for (uint i = 0; i < dib._pixels.size(); i++) {
		if (static_cast<int>(i % dib.stride()) >= dib._width)
			continue;

		for (int j = 0; j < count; j++) {
			if (static_cast<byte>(source[j]) == dib._pixels[i]) {
				dib._pixels[i] = static_cast<byte>(target[j]);
				break;
			}
		}
	}
}

// gfx_markUsedColors (418FE0)
void markUsedColors(const Dib &dib, int *used) {
	for (int y = 0; y < dib._height; y++) {
		for (int x = 0; x < dib._width; x++)
			used[dib.pixel(x, y)] = 1;
	}
}

// gfx_recolorByPick (4190D0)
void recolorByPick(Dib &dib, byte newColour, int x, int y, Dib *dest) {
	const byte key = dib.pixel(x, y);

	if (!dest) {
		replaceColor(dib, key, newColour);
		return;
	}

	const int stride = dib.stride();

	for (uint i = 0; i < dib._pixels.size(); i++) {
		if (static_cast<int>(i % stride) < dib._width && dib._pixels[i] == key && i < dest->_pixels.size())
			dest->_pixels[i] = newColour;
	}
}

// gfx_dibsOverlap (418720): the rectangles lose the last column and row
bool dibsOverlap(const Dib &first, const Dib &second) {
	const int width = MIN(first._width, second._width) - 1;
	const int height = MIN(first._height, second._height) - 1;

	if (width <= 0 || height <= 0)
		return false;

	const byte white = paletteWhite();

	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			if (first.pixel(x, y) != white && second.pixel(x, y) != white)
				return true;
		}
	}

	return false;
}

// gfx_drawBlackBorder (419B60)
void drawBlackBorder(Dib &dib) {
	const byte black = paletteBlack();
	const int stride = dib.stride();

	if (dib._width <= 0 || dib._height <= 0)
		return;

	memset(dib._pixels.data(), black, dib._width);
	memset(dib._pixels.data() + stride * (dib._height - 1), black, dib._width);

	for (int line = 0; line < dib._height - 1; line++) {
		dib._pixels[stride * line] = black;
		dib._pixels[stride * line + dib._width - 1] = black;
	}
}

} // End of namespace Mdream

} // End of namespace NGI
