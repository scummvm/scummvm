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

/**
 * Draws into the selected page using the pixel packing of the CGA or EGA mode.
 */
class DisplayDriver : public GraphicsDriver {
public:
	/**
	 * Select CGA or EGA pixel packing and initialize the CGA glyph patterns.
	 */
	explicit DisplayDriver(bool cga);

	/**
	 * Copy inclusive pixel bounds between surfaces at matching coordinates, masking partially
	 * covered edge bytes.
	 */
	void copyRectangle(const Graphics::ManagedSurface &source, Graphics::ManagedSurface &destination,
		int16 left, int16 top, int16 right, int16 bottom) const;

	/**
	 * Borrow the surface for subsequent drawing and screen captures.
	 */
	void setTarget(Graphics::ManagedSurface *target) { _target = target; }

	/**
	 * Save the inclusive pixel rectangle and return a handle for a single restoration.
	 */
	uint16 captureRectangle(int16 left, int16 top, int16 right, int16 bottom) override;

	/**
	 * Apply underline and inverse styles to an eight-row glyph and draw at the given text cell
	 * using CGA or EGA addressing.
	 */
	void drawGlyph(byte glyph, byte style, byte column, byte row, byte foreground,
		byte background, const byte *font, bool xorMode) override;

	/**
	 * Draw an inclusive pixel span using the current color and the selected mode's edge masks and
	 * XOR rules.
	 */
	void drawHorizontalLine(int16 left, int16 y, int16 right, bool xorMode) override;

	/**
	 * Write or XOR a single mode-masked pixel and mark the target dirty.
	 */
	void drawPoint(int16 x, int16 y, bool xorMode) override;

	/**
	 * Write or XOR the current color down an inclusive range of scan lines.
	 */
	void drawVerticalLine(int16 x, int16 top, int16 bottom, bool xorMode) override;

	/**
	 * Restore saved pixels at their original coordinates and release the capture. Ignore stale handles.
	 */
	void restoreRectangle(uint16 capture) override;

	/**
	 * Shift rows within the rectangle, copying from the bottom for positive displacement. Leave
	 * exposed rows unchanged.
	 */
	void scrollRectangle(int16 left, int16 top, int16 right, int16 bottom, int16 displacement) override;

	/**
	 * Remember the drawing color for subsequent point and line operations.
	 */
	void setDrawColor(byte color) override;

private:
	/**
	 * A rectangle saved by the display driver until its window is restored.
	 */
	struct Capture {
		int16 left;                 ///< Left edge in pixels.
		int16 top;                  ///< Top edge in pixels.
		uint16 width;               ///< Pixels in each saved row.
		uint16 height;              ///< Number of saved rows.
		Common::Array<byte> pixels; ///< Color indices stored consecutively in row order.
	};

	/**
	 * Byte coverage of one horizontal run in the selected display mode.
	 */
	struct Span {
		byte leftMask;      ///< Pixels affected in the first byte.
		byte rightMask;     ///< Pixels affected in the last byte.
		int16 firstByte;    ///< Horizontal byte position of the first pixel.
		uint16 middleBytes; ///< Whole bytes between the edge masks.
	};

	bool _cga;                                   ///< Use four-color pixel packing instead of EGA.
	Graphics::ManagedSurface *_target = nullptr; ///< Borrowed page surface selected by DisplayPages.
	byte _color = 0;                             ///< Current drawing color index.
	byte _cgaGlyphPatterns[256];                 ///< Lookup table for CGA glyph patterns.
	Common::HashMap<uint16, Capture> _captures;  ///< Saved window backgrounds indexed by capture handle.
	uint16 _nextCapture = 1;                     ///< Handle to assign to the next saved rectangle.

	/**
	 * Return the bit mask for a two-bit CGA or four-bit EGA color index.
	 */
	byte colorMask() const { return _cga ? 3 : 15; }

	/**
	 * Read a target pixel, returning zero outside the surface or without a target.
	 */
	byte getPixel(int x, int y) const;

	/**
	 * Check that a target is bound and contains the pixel coordinates.
	 */
	bool inside(int x, int y) const;

	/**
	 * Return four pixels per CGA byte or eight per EGA plane byte.
	 */
	uint pixelsPerByte() const { return _cga ? 4 : 8; }

	/**
	 * Store a color index only when the target contains the pixel.
	 */
	void setPixel(int x, int y, byte color);

	/**
	 * Split inclusive horizontal bounds into packed byte positions, partial edge masks and a
	 * whole-byte count.
	 */
	Span span(int16 left, int16 right) const;

	/**
	 * Replace or XOR the pixels selected by a mask in one packed display byte.
	 */
	void writeByte(int16 byteX, int y, byte mask, byte color, bool xorMode);

	/**
	 * Resolve a CGA bank address to four pixels and apply the foreground bits and background pattern.
	 */
	void writeCgaGlyphByte(uint address, byte bits, byte foreground, byte backgroundPattern);

	/**
	 * Expand an EGA plane byte into eight pixels, preserving background pixels for color 0xff.
	 */
	void writeEgaGlyphByte(uint address, byte bits, byte foreground, byte background, bool xorMode);
};

} // namespace Gfx
} // namespace MM2
} // namespace MM

#endif
