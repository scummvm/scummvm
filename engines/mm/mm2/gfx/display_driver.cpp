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

#include "mm/mm2/gfx/display_driver.h"

namespace MM {
namespace MM2 {
namespace Gfx {

static const byte kCgaGlyphPatterns[256] = {
	0x00, 0x55, 0xaa, 0xff, 0x00, 0x00, 0x00, 0x00, 0x73, 0x07, 0x2e, 0xc7, 0x06, 0x4e, 0x02, 0x01,
	0x00, 0x80, 0xfe, 0xff, 0x75, 0x02, 0xfe, 0xc6, 0x80, 0xe2, 0x03, 0x2e, 0x88, 0x26, 0xd4, 0x07,
	0x06, 0x1f, 0x32, 0xff, 0x8a, 0xda, 0x2e, 0x8a, 0x97, 0xd0, 0x07, 0x2e, 0x88, 0x16, 0xd5, 0x07,
	0x2e, 0x88, 0x36, 0xd6, 0x07, 0x80, 0xfe, 0xff, 0x74, 0x0c, 0x8a, 0xde, 0x2e, 0x8a, 0x97, 0xd0,
	0x07, 0x2e, 0x88, 0x16, 0xd6, 0x07, 0x8a, 0xd5, 0x32, 0xf6, 0x8b, 0xfa, 0x8a, 0xd8, 0x8b, 0xf3,
	0x8a, 0xd1, 0x32, 0xf6, 0xd1, 0xe2, 0xb1, 0x03, 0xd3, 0xe6, 0xd3, 0xe7, 0x2e, 0x8e, 0x06, 0x4a,
	0x02, 0xff, 0x34, 0xff, 0x74, 0x02, 0xff, 0x74, 0x04, 0xff, 0x74, 0x06, 0x2e, 0xf6, 0x06, 0xd4,
	0x07, 0x04, 0x74, 0x04, 0xc6, 0x44, 0x07, 0xff, 0x2e, 0xf6, 0x06, 0xd4, 0x07, 0x08, 0x74, 0x0b,
	0xf7, 0x14, 0xf7, 0x54, 0x02, 0xf7, 0x54, 0x04, 0xf7, 0x54, 0x06, 0xb9, 0x08, 0x00, 0x8b, 0xdf,
	0xd1, 0xe7, 0x2e, 0x8b, 0xbd, 0x48, 0x00, 0x03, 0xfa, 0x2e, 0xa0, 0xd6, 0x07, 0x3c, 0xff, 0x74,
	0x05, 0x8a, 0xe0, 0x26, 0x89, 0x05, 0xac, 0x0a, 0xc0, 0x74, 0x3e, 0x53, 0x8a, 0xd8, 0x81, 0xe3,
	0xf0, 0x00, 0xd0, 0xeb, 0xd0, 0xeb, 0xd0, 0xeb, 0xd0, 0xeb, 0x2e, 0x8a, 0x9f, 0x38, 0x02, 0xf6,
	0xd3, 0x26, 0x20, 0x1d, 0xf6, 0xd3, 0x2e, 0x22, 0x1e, 0xd5, 0x07, 0x26, 0x08, 0x1d, 0x47, 0x8a,
	0xd8, 0x80, 0xe3, 0x0f, 0x2e, 0x8a, 0x9f, 0x38, 0x02, 0xf6, 0xd3, 0x26, 0x20, 0x1d, 0xf6, 0xd3,
	0x2e, 0x22, 0x1e, 0xd5, 0x07, 0x26, 0x08, 0x1d, 0x5b, 0x43, 0x8b, 0xfb, 0xe2, 0xa2, 0x8f, 0x44,
	0xfe, 0x8f, 0x44, 0xfc, 0x8f, 0x44, 0xfa, 0x8f, 0x44, 0xf8, 0x2e, 0xc7, 0x06, 0x4e, 0x02, 0x00,
};

DisplayDriver::DisplayDriver(bool cga) : _cga(cga) {
	memcpy(_cgaGlyphPatterns, kCgaGlyphPatterns, sizeof(_cgaGlyphPatterns));
}

byte DisplayDriver::getPixel(int x, int y) const {
	return inside(x, y) ? *(const byte *)_target->getBasePtr(x, y) : 0;
}

bool DisplayDriver::inside(int x, int y) const {
	return _target && x >= 0 && y >= 0 && x < _target->w && y < _target->h;
}

void DisplayDriver::setPixel(int x, int y, byte color) {
	if (inside(x, y))
		*(byte *)_target->getBasePtr(x, y) = color;
}

void DisplayDriver::drawPoint(int16 x, int16 y, bool xorMode) {
	const byte color = _color & colorMask();
	setPixel(x, y, xorMode ? getPixel(x, y) ^ color : color);
	if (_target)
		_target->markAllDirty();
}

void DisplayDriver::setDrawColor(byte color) {
	_color = color;
}

DisplayDriver::Span DisplayDriver::span(int16 left, int16 right) const {
	const int unit = pixelsPerByte();
	const byte full = (byte)((1 << unit) - 1);
	const int leftCount = (unit - (left & (unit - 1))) & (unit - 1);
	const int rightCount = ((right & (unit - 1)) + 1) & (unit - 1);
	Span result;
	result.firstByte = (int16)((uint16)left / unit);
	result.leftMask = (byte)((1 << leftCount) - 1);
	result.rightMask = rightCount ? (byte)((full << (unit - rightCount)) & full) : 0;
	result.middleBytes = (uint16)((uint16)(right - left + 1 - leftCount - rightCount) / unit);
	if ((uint16)left / unit == (uint16)right / unit) {
		result.middleBytes = 0;
		result.leftMask = _cga ? 0 : (byte)(result.leftMask & result.rightMask);
		result.rightMask = 0;
	}
	return result;
}

void DisplayDriver::writeByte(int16 byteX, int y, byte mask, byte color, bool xorMode) {
	const int unit = pixelsPerByte();
	for (int i = 0; i < unit; ++i) {
		if (!(mask & (1 << (unit - 1 - i))))
			continue;
		const int x = byteX * unit + i;
		setPixel(x, y, xorMode ? getPixel(x, y) ^ color : color);
	}
}

uint16 DisplayDriver::captureRectangle(int16 left, int16 top, int16 right, int16 bottom) {
	const int unit = pixelsPerByte();
	Capture capture;
	capture.left = (int16)((uint16)left / unit * unit);
	capture.top = top;
	capture.width = (uint16)(((uint16)right / unit - (uint16)left / unit + 1) * unit);
	capture.height = (uint16)(bottom - top + 1);
	capture.pixels.resize(capture.width * capture.height);
	for (uint y = 0; y < capture.height; ++y) {
		for (uint x = 0; x < capture.width; ++x)
			capture.pixels[y * capture.width + x] = getPixel(capture.left + x, capture.top + y);
	}
	const uint16 handle = _nextCapture++;
	_captures[handle] = capture;
	return handle;
}

void DisplayDriver::drawHorizontalLine(int16 left, int16 y, int16 right, bool xorMode) {
	const Span s = span(left, right);
	const byte color = _color & colorMask();
	const byte full = (byte)((1 << pixelsPerByte()) - 1);
	int16 byteX = s.firstByte;
	if (s.leftMask)
		writeByte(byteX++, y, s.leftMask, color, xorMode && !_cga);
	for (uint16 i = 0; i < s.middleBytes; ++i, ++byteX) {
		if (xorMode && !_cga) {
			for (int bit = 0; bit < 8; ++bit) {
				const int x = byteX * 8 + bit;
				if ((color >> ((7 - bit) & 3)) & 1)
					setPixel(x, y, getPixel(x, y) ^ color);
			}
		} else {
			writeByte(byteX, y, full, color, xorMode);
		}
	}
	if (s.rightMask)
		writeByte(byteX, y, s.rightMask, color, xorMode && !_cga);
	if (_target)
		_target->markAllDirty();
}

void DisplayDriver::drawVerticalLine(int16 x, int16 top, int16 bottom, bool xorMode) {
	const byte color = _color & colorMask();
	const bool useXor = xorMode && !_cga;
	for (int y = top; y <= bottom; ++y)
		setPixel(x, y, useXor ? getPixel(x, y) ^ color : color);
	if (_target)
		_target->markAllDirty();
}

void DisplayDriver::restoreRectangle(uint16 handle) {
	if (!_captures.contains(handle))
		return;
	const Capture &capture = _captures[handle];
	for (uint y = 0; y < capture.height; ++y) {
		for (uint x = 0; x < capture.width; ++x)
			setPixel(capture.left + x, capture.top + y, capture.pixels[y * capture.width + x]);
	}
	_captures.erase(handle);
	if (_target)
		_target->markAllDirty();
}

void DisplayDriver::scrollRectangle(int16 left, int16 top, int16 right, int16 bottom, int16 displacement) {
	const Span s = span(left, right);
	const int unit = pixelsPerByte();
	const byte full = (byte)((1 << unit) - 1);
	const int distance = displacement < 0 ? -displacement : displacement;
	const int rows = bottom - top + 1 - distance;
	for (int i = 0; i < rows; ++i) {
		const int source = displacement >= 0 ? bottom - displacement - i : top + distance + i;
		const int destination = source + displacement;
		if (_cga && destination >= 200)
			continue;
		int16 byteX = s.firstByte;
		auto copyByte = [&](byte mask) {
			for (int p = 0; p < unit; ++p) {
				if (mask & (1 << (unit - 1 - p)))
					setPixel(byteX * unit + p, destination, getPixel(byteX * unit + p, source));
			}
			++byteX;
		};
		if (s.leftMask)
			copyByte(_cga ? s.leftMask : full);
		for (uint16 b = 0; b < s.middleBytes; ++b)
			copyByte(full);
		if (s.rightMask)
			copyByte(_cga ? s.rightMask : full);
	}
	if (_target)
		_target->markAllDirty();
}

void DisplayDriver::copyRectangle(const Graphics::ManagedSurface &source,
		Graphics::ManagedSurface &destination, int16 left, int16 top, int16 right, int16 bottom) const {
	const Span s = span(left, right);
	const int unit = pixelsPerByte();
	const byte full = (byte)((1 << unit) - 1);
	for (int y = top; y <= bottom; ++y) {
		if (y < 0 || y >= source.h || y >= destination.h)
			continue;
		int16 byteX = s.firstByte;
		auto copyByte = [&](byte mask) {
			for (int p = 0; p < unit; ++p) {
				const int x = byteX * unit + p;
				if ((mask & (1 << (unit - 1 - p))) && x < source.w && x < destination.w)
					*(byte *)destination.getBasePtr(x, y) = *(const byte *)source.getBasePtr(x, y);
			}
			++byteX;
		};
		if (s.leftMask)
			copyByte(_cga ? s.leftMask : full);
		for (uint16 b = 0; b < s.middleBytes; ++b)
			copyByte(full);
		if (s.rightMask)
			copyByte(_cga ? s.rightMask : full);
	}
	destination.markAllDirty();
}

void DisplayDriver::writeCgaGlyphByte(uint address, byte bits, byte foreground, byte backgroundPattern) {
	int bank;
	if (address < 0x1f40)
		bank = 0;
	else if (address >= 0x2000 && address < 0x3f40)
		bank = 1;
	else
		return;
	const uint offset = address - bank * 0x2000;
	const int x0 = (int)(offset % 80) * 4, y = (int)(offset / 80) * 2 + bank;
	for (int i = 0; i < 4; ++i) {
		const int x = x0 + i;
		if (bits & (0x08 >> i))
			setPixel(x, y, foreground & 3);
		else if (backgroundPattern != 0xff)
			setPixel(x, y, (backgroundPattern >> (6 - 2 * i)) & 3);
	}
}

void DisplayDriver::writeEgaGlyphByte(uint address, byte bits, byte foreground, byte background, bool xorMode) {
	const int x0 = (int)(address % 40) * 8, y = (int)(address / 40);
	if (y >= 200)
		return;
	for (int i = 0; i < 8; ++i) {
		const int x = x0 + i;
		if (bits & (0x80 >> i)) {
			const byte color = foreground & 15;
			setPixel(x, y, xorMode ? getPixel(x, y) ^ color : color);
		} else if (background != 0xff) {
			const byte color = background & 15;
			setPixel(x, y, xorMode ? getPixel(x, y) ^ color : color);
		}
	}
}

void DisplayDriver::drawGlyph(byte glyph, byte style, byte column, byte row, byte foreground,
		byte background, const byte *font, bool xorMode) {
	if (!font || glyph >= 0x80)
		return;
	byte rows[8];
	memcpy(rows, font + glyph * 8, 8);
	if (style & kTextUnderline)
		rows[7] = 0xff;
	if (style & kTextInverse) {
		for (byte &bits : rows)
			bits = ~bits;
	}
	if (_cga) {
		if (background == 0xff)
			background = 0;
		_cgaGlyphPatterns[4] = style;
		_cgaGlyphPatterns[5] = _cgaGlyphPatterns[foreground & 3];
		_cgaGlyphPatterns[6] = background;
		const byte backgroundPattern = _cgaGlyphPatterns[background];
		for (int k = 0; k < 8; ++k) {
			const uint line = (uint)row * 8 + k;
			if (line >= 200)
				continue;
			const uint address = (line & 1) * 0x2000 + (line >> 1) * 80 + column * 2;
			writeCgaGlyphByte(address, rows[k] >> 4, foreground, backgroundPattern);
			writeCgaGlyphByte(address + 1, rows[k] & 15, foreground, backgroundPattern);
		}
	} else {
		for (int k = 0; k < 8; ++k) {
			const uint line = (uint)row * 8 + k;
			if (line >= 200)
				continue;
			writeEgaGlyphByte(line * 40 + column, rows[k], foreground, background, xorMode);
		}
	}
	if (_target)
		_target->markAllDirty();
}

} // namespace Gfx
} // namespace MM2
} // namespace MM
