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

#ifndef LASTHALF_PIX_H
#define LASTHALF_PIX_H

#include "common/scummsys.h"
#include "common/stream.h"
#include "common/str.h"

namespace Common {
class SeekableReadStream;
}

namespace Lasthalf {

/**
 * PIX image — decoded from QB BSAVE format.
 *
 * File layout:
 *   [0]    0xFD signature
 *   [1..2] segment (stale, ignored)
 *   [3..4] offset  (stale, ignored)
 *   [5..6] length L (LE16) = bytes of payload before 0x1A trailer
 *   [7..]  L bytes payload, then 0x1A EOF trailer
 *
 * Payload layout:
 *   [0..1] width  (LE16)
 *   [2..3] height (LE16)
 *   [4..]  image data: 1bpp, 4 planes, ROW-MAJOR
 *          plane stride ps = ceil(w/8) bytes
 *          bytes-per-row bpr = 4 * ps
 *          row y, plane p, byte x>>3 at offset 4 + y*bpr + p*ps + (x>>3)
 *          bit = 7-(x&7) (msb left)
 *          color = OR of 4 plane bits (0..15, EGA palette index)
 */
class PixImage {
public:
	PixImage() : _w(0), _h(0), _pixels(nullptr) {}
	~PixImage() { free(); }

	bool load(Common::SeekableReadStream *stream);
	bool loadFromFile(const Common::String &filename);
	void free();

	uint16 getWidth()  const { return _w; }
	uint16 getHeight() const { return _h; }

	/** Get EGA palette index (0-15) at pixel (x, y) */
	byte getPixel(int x, int y) const {
		if (x < 0 || y < 0 || x >= _w || y >= _h || !_pixels)
			return 0;
		return _pixels[y * _w + x];
	}

	/** Get raw pixel buffer (row-major, 1 byte per pixel, EGA index) */
	const byte *getPixels() const { return _pixels; }

	/**
	 * Blit this image onto a destination buffer at (destX, destY).
	 * Color 0 is transparent if transparent is true.
	 */
	void blit(byte *dest, int destPitch, int destX, int destY,
	          bool transparent = false) const;

	/**
	 * Blit a sub-rectangle of this image.
	 */
	void blitRect(byte *dest, int destPitch, int destX, int destY,
	              int srcX, int srcY, int srcW, int srcH,
	              bool transparent = false) const;

private:
	uint16 _w, _h;
	byte *_pixels;  // decoded: 1 byte per pixel, EGA palette index 0-15
};

} // End of namespace Lasthalf

#endif // LASTHALF_PIX_H
