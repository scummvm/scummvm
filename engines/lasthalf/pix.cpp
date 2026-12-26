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

#include "lasthalf/pix.h"

#include "common/file.h"
#include "common/memstream.h"
#include "common/path.h"
#include "common/textconsole.h"

namespace Lasthalf {

bool PixImage::load(Common::SeekableReadStream *stream) {
	free();

	// Read BSAVE header
	byte sig = stream->readByte();
	if (sig != 0xFD) {
		warning("PIX: bad signature 0x%02x (expected 0xFD)", sig);
		return false;
	}

	stream->readUint16LE();  // segment (stale, ignored)
	stream->readUint16LE();  // offset  (stale, ignored)
	uint16 len = stream->readUint16LE();

	// Read payload
	Common::Array<byte> payload;
	payload.resize(len);
	if (stream->read(payload.data(), len) != len) {
		warning("PIX: failed to read %u bytes of payload", len);
		return false;
	}

	// Parse payload header
	if (len < 4) {
		warning("PIX: payload too small (%u bytes)", len);
		return false;
	}

	_w = payload[0] | (payload[1] << 8);
	_h = payload[2] | (payload[3] << 8);

	if (_w == 0 || _h == 0 || _w > 640 || _h > 480) {
		warning("PIX: invalid dimensions %ux%u", _w, _h);
		return false;
	}

	// Decode 4-plane EGA data
	const byte *img = payload.data() + 4;
	int imgLen = len - 4;
	int ps = (_w + 7) / 8;       // plane stride in bytes
	int bpr = ps * 4;             // bytes per row (4 planes)

	_pixels = (byte *)calloc(_w * _h, 1);
	if (!_pixels) {
		warning("PIX: out of memory for %ux%u", _w, _h);
		return false;
	}

	for (int y = 0; y < _h; y++) {
		int rowBase = y * bpr;
		if (rowBase >= imgLen)
			break;  // stale/trailing data — stop at last full row

		for (int x = 0; x < _w; x++) {
			int byteOff = rowBase + (x >> 3);
			if (byteOff >= imgLen)
				break;

			byte bit = 7 - (x & 7);
			byte color = 0;
			for (int plane = 0; plane < 4; plane++) {
				int planeOff = byteOff + plane * ps;
				if (planeOff < imgLen)
					color |= ((img[planeOff] >> bit) & 1) << plane;
			}
			_pixels[y * _w + x] = color;
		}
	}

	return true;
}

bool PixImage::loadFromFile(const Common::String &filename) {
	Common::File f;
	if (!f.open(Common::Path(filename, '/')))
		return false;
	return load(&f);
}

void PixImage::free() {
	if (_pixels) {
		::free(_pixels);
		_pixels = nullptr;
	}
	_w = _h = 0;
}

void PixImage::blit(byte *dest, int destPitch, int destX, int destY,
                    bool transparent) const {
	blitRect(dest, destPitch, destX, destY, 0, 0, _w, _h, transparent);
}

void PixImage::blitRect(byte *dest, int destPitch, int destX, int destY,
                        int srcX, int srcY, int srcW, int srcH,
                        bool transparent) const {
	if (!_pixels)
		return;

	for (int y = 0; y < srcH; y++) {
		int sy = srcY + y;
		if (sy < 0 || sy >= _h)
			continue;
		int dy = destY + y;
		byte *row = dest + dy * destPitch;

		for (int x = 0; x < srcW; x++) {
			int sx = srcX + x;
			if (sx < 0 || sx >= _w)
				continue;
			byte c = _pixels[sy * _w + sx];
			if (transparent && c == 0)
				continue;
			row[destX + x] = c;
		}
	}
}

} // End of namespace Lasthalf
