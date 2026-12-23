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

#ifndef MM_MM2_GFX_DISPLAY_DRIVER_H
#define MM_MM2_GFX_DISPLAY_DRIVER_H

#include "common/array.h"
#include "common/hashmap.h"
#include "graphics/managed_surface.h"
#include "mm/mm2/gfx/windows.h"

namespace MM {
namespace MM2 {
namespace Gfx {

class DisplayDriver : public GraphicsDriver {
public:
	explicit DisplayDriver(bool cga);

	void copyRectangle(const Graphics::ManagedSurface &source, Graphics::ManagedSurface &destination,
		int16 left, int16 top, int16 right, int16 bottom) const;

	void setTarget(Graphics::ManagedSurface *target) { _target = target; }

	uint16 captureRectangle(int16 left, int16 top, int16 right, int16 bottom) override;

	void drawGlyph(byte glyph, byte style, byte column, byte row, byte foreground,
		byte background, const byte *font, bool xorMode) override;

	void drawHorizontalLine(int16 left, int16 y, int16 right, bool xorMode) override;

	void drawPoint(int16 x, int16 y, bool xorMode) override;

	void drawVerticalLine(int16 x, int16 top, int16 bottom, bool xorMode) override;

	void restoreRectangle(uint16 capture) override;

	void scrollRectangle(int16 left, int16 top, int16 right, int16 bottom, int16 displacement) override;

	void setDrawColor(byte color) override;

private:
	struct Capture {
		int16 left, top;
		uint16 width, height;
		Common::Array<byte> pixels;
	};
	struct Span {
		byte leftMask, rightMask;
		int16 firstByte;
		uint16 middleBytes;
	};

	bool _cga;
	Graphics::ManagedSurface *_target = nullptr;
	byte _color = 0;
	byte _cgaGlyphPatterns[256];
	Common::HashMap<uint16, Capture> _captures;
	uint16 _nextCapture = 1;

	byte colorMask() const { return _cga ? 3 : 15; }

	byte getPixel(int x, int y) const;

	bool inside(int x, int y) const;

	uint pixelsPerByte() const { return _cga ? 4 : 8; }

	void setPixel(int x, int y, byte color);

	Span span(int16 left, int16 right) const;

	void writeByte(int16 byteX, int y, byte mask, byte color, bool xorMode);

	void writeCgaGlyphByte(uint address, byte bits, byte foreground, byte backgroundPattern);

	void writeEgaGlyphByte(uint address, byte bits, byte foreground, byte background, bool xorMode);
};

} // namespace Gfx
} // namespace MM2
} // namespace MM

#endif
