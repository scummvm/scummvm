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

#include "common/stream.h"
#include "common/system.h"

#include "graphics/paletteman.h"

#include "blueice/blueice.h"

namespace BlueIce {

// Original screen_updateAll: invalidates the whole window and repaints it.
void BlueIceEngine::screenUpdateAll() {
	_system->copyRectToScreen(_screen.getPixels(), _screen.pitch, 0, 0, kScreenWidth, kScreenHeight);
	_system->updateScreen();
}

// Original screen_setPalette: sets the first 'count' entries (8-bit RGB).
// TODO: a null palette re-applies the previous one in the original, add it when a caller needs it.
void BlueIceEngine::screenSetPalette(const byte *palette, uint16 count) {
	_system->getPaletteManager()->setPalette(palette, 0, count);
}

// Original palette_setBlueTint: copies blue.pal into the UI colours 240..255.
void BlueIceEngine::paletteSetBlueTint() {
	memcpy(_fi1Palette + 240 * 3, _bluePal, sizeof(_bluePal));
}

// Original fi1_putPixel: writes one pixel and wraps to the next row at the end of the image width.
// The row index is clamped to the last screen line.
void BlueIceEngine::fi1PutPixel(byte color) {
	*_fi1Dst++ = color;
	_fi1X++;
	if (_fi1X == _fi1Left + _fi1Width) {
		_fi1Dst += kScreenWidth - _fi1Width;
		_fi1X = _fi1Left;
		_fi1Y++;
		if (_fi1Y > kScreenHeight - 1) {
			_fi1Y = kScreenHeight - 1;
			_fi1Dst -= kScreenWidth;
		}
	}
}

// Original fi1_loadScreen. An FI1 file is a GIF without its 6-byte signature: logical screen
// descriptor, global colour table, then directly the image descriptor and its LZW data.
// The image is drawn at (x, y), its own position is ignored. The palette is only loaded into
// _fi1Palette, the caller applies it.
void BlueIceEngine::fi1LoadScreen(const char *name, uint16 numColors, int16 x, int16 y, bool keepPalette, bool unused) {
	// The original passes this flag but opens the file the same way in both cases
	(void)unused;

	if (!keepPalette) {
		// Black palette before drawing
		byte black[256 * 3];
		memset(black, 0, sizeof(black));
		screenSetPalette(black, 240);
		// Original palette_fadeWait: blit and pump messages
		_system->updateScreen();
	}

	_screen.fillRect(Common::Rect(kScreenWidth, kScreenHeight), 0);
	screenUpdateAll();

	Common::SeekableReadStream *file = openLang(name);
	if (!file)
		file = openEither(name);
	if (!file)
		error("Can't open file %s", name);

	// Logical screen descriptor. The original sets word_425F0C for images up to 320x225,
	// but never reads it.
	file->readUint16LE(); // width
	file->readUint16LE(); // height
	byte lsdFlags = file->readByte();
	file->readByte(); // background colour
	file->readByte(); // aspect ratio

	numColors = 1 << ((lsdFlags & 7) + 1);
	file->read(_fi1Palette, numColors * 3);

	// Image descriptor: only the width is used
	byte separator = file->readByte();
	file->readUint16LE(); // left
	file->readUint16LE(); // top
	_fi1Width = file->readUint16LE();
	file->readUint16LE(); // height
	file->readByte(); // flags (interlace is not supported by the original)

	if (separator != ',')
		error("Error in FI1 File %s!", name);

	// Colour 0 is always black
	_fi1Palette[0] = _fi1Palette[1] = _fi1Palette[2] = 0;
	if (!_inIntro)
		paletteSetBlueTint();

	_fi1Left = _fi1X = x;
	_fi1Y = y;
	_fi1Dst = (byte *)_screen.getBasePtr(x, y);

	// LZW decoder. The clear code is the number of colours of the global colour table,
	// not 1 << minimum code size as in the GIF specification.
	static const uint16 kMaxCodes = 4096;
	uint16 *prefix = new uint16[kMaxCodes];
	byte *suffix = new byte[kMaxCodes];
	byte *stack = new byte[kMaxCodes + 1];

	const uint16 clearCode = numColors;
	const uint16 endCode = numColors + 1;
	const byte colorMask = numColors - 1;
	const byte initCodeSize = file->readByte() + 1;

	byte codeSize = initCodeSize;
	uint16 codeLimit = 1 << codeSize;
	uint16 nextCode = numColors + 2;
	uint16 oldCode = 0xFFFF;
	byte firstChar = 0;
	uint32 bitBuffer = 0;
	int bitCount = 0;
	bool done = false;

	byte block[255];
	byte blockLen = file->readByte();
	while (blockLen > 0 && !done) {
		file->read(block, blockLen);
		// The original pumps WM_PAINT messages here (pumpPaintMessages)

		for (int i = 0; i < blockLen && !done; i++) {
			bitBuffer += block[i] << bitCount;
			bitCount += 8;

			while (bitCount >= codeSize) {
				uint16 code = bitBuffer & ((1 << codeSize) - 1);
				bitBuffer >>= codeSize;
				bitCount -= codeSize;

				if (code == clearCode) {
					nextCode = numColors + 2;
					oldCode = 0xFFFF;
					codeSize = initCodeSize;
					codeLimit = 1 << codeSize;
					continue;
				}

				if (code == endCode) {
					done = true;
					break;
				}

				if (oldCode == 0xFFFF) {
					// First code after a clear
					oldCode = code;
					firstChar = code & colorMask;
					fi1PutPixel(firstChar);
					continue;
				}

				uint16 inCode = code;
				uint16 cur = code;
				int sp = 0;

				if (code >= nextCode) {
					// Code not in the table yet
					cur = oldCode;
					stack[sp++] = firstChar;
				}

				while (cur > colorMask) {
					stack[sp++] = suffix[cur];
					cur = prefix[cur];
				}
				firstChar = cur & colorMask;
				stack[sp++] = firstChar;

				while (sp > 0)
					fi1PutPixel(stack[--sp]);

				// Not checked by the original, the table would overflow on a corrupt file
				if (nextCode < kMaxCodes) {
					prefix[nextCode] = oldCode;
					suffix[nextCode] = firstChar;
					nextCode++;
				}
				oldCode = inCode;

				if (nextCode >= codeLimit && codeSize < 12) {
					codeSize++;
					codeLimit <<= 1;
				}
			}
		}

		if (!done)
			blockLen = file->readByte();
	}

	delete[] stack;
	delete[] suffix;
	delete[] prefix;
	delete file;
}

} // End of namespace BlueIce
