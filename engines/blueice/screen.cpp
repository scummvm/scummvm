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
#include "common/rect.h"
#include "common/stream.h"
#include "common/system.h"

#include "graphics/paletteman.h"

#include "blueice/blueice.h"

namespace BlueIce {

// Original screen_updateAll: invalidates the whole window and repaints it.
void BlueIceEngine::screenUpdateAll() {
	_system->copyRectToScreen(_screen.getPixels(), _screen.pitch, 0, 0, kScreenWidth, kScreenHeight);
	if (!_batchScreenUpdates)
		_system->updateScreen();
}

// Original screen_putColors and the screen_setPalette that follows it, at each pass of the main
// loop: when a range is set (room 21), its colours move down by one entry, the first one going
// to the end. The original has no fixed speed: it steps as fast as the CPU allows. Here one step is
// taken at most every kPalCycleStepMs, so room 21's 32 colours loop in about 2 seconds.
void BlueIceEngine::paletteCycle() {
	if (_palCycleFrom == _palCycleTo)
		return;
	uint32 now = _system->getMillis();
	if (now - _palCycleLastStep < kPalCycleStepMs)
		return;
	_palCycleLastStep = now;

	byte first[3];
	memcpy(first, _fi1Palette + _palCycleFrom * 3, 3);
	memmove(_fi1Palette + _palCycleFrom * 3, _fi1Palette + (_palCycleFrom + 1) * 3, (_palCycleTo - _palCycleFrom) * 3);
	memcpy(_fi1Palette + _palCycleTo * 3, first, 3);
	screenSetPalette(_fi1Palette, 256);
}

// Original screen_setPalette: sets the first 'count' entries (8-bit RGB).
// A null palette re-applies the previous one in the original: no caller needs it here.
void BlueIceEngine::screenSetPalette(const byte *palette, uint16 count) {
	_system->getPaletteManager()->setPalette(palette, 0, count);
}

// Original palette_fadeStep: every component of the palette scaled by level / 0x10000
void BlueIceEngine::paletteFadeStep(const byte *palette, byte *out, int32 level) {
	for (int i = 0; i < 256 * 3; i++)
		out[i] = (byte)((palette[i] * level) >> 16);
}

// Original palette_fadeWait: repaints the window and services the sound, with no delay of its
// own, so the fade speed depended on the machine. One timer interval (55 ms) is waited here.
void BlueIceEngine::paletteFadeWait() {
	waitTimerTick();
}

// Original palette_fade: fades the palette from level 'from' to level 'to' (0 = black,
// 0x10000 = the palette itself) in steps / 2 steps, then sets level 'to'.
// The original only fades in full screen mode (always the case here), in a window it clears
// the screen when fading out and sets the palette at once when fading in.
void BlueIceEngine::paletteFade(int32 from, int32 to, int16 steps, const byte *palette) {
	byte faded[256 * 3];

	steps /= 2;
	if (steps == 0)
		steps = 1;
	int32 delta = (to - from) / steps;

	// The original draws straight into the window, the back buffer is shown before fading
	_system->copyRectToScreen(_screen.getPixels(), _screen.pitch, 0, 0, kScreenWidth, kScreenHeight);

	for (int16 i = 0; i < steps && !shouldQuit(); i++) {
		paletteFadeStep(palette, faded, from);
		screenSetPalette(faded, 256);
		paletteFadeWait();
		from += delta;
	}
	paletteFadeStep(palette, faded, to);
	screenSetPalette(faded, 256);
	paletteFadeWait();
}

// Original palette_setBlueTint: copies blue.pal into the UI colours 240..255.
void BlueIceEngine::paletteSetBlueTint() {
	memcpy(_fi1Palette + 240 * 3, _bluePal, sizeof(_bluePal));
}

// Original palette_setRedTint: the UI colours of the 'wrong action' flash
void BlueIceEngine::paletteSetRedTint() {
	memcpy(_fi1Palette + 240 * 3, _redPal, sizeof(_redPal));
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

	// Logical screen descriptor. The original sets a flag for images up to 320x225,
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

// Original screen_updateRect: invalidates one rectangle of the window and repaints it.
void BlueIceEngine::screenUpdateRect(int16 x, int16 y, int16 w, int16 h) {
	Common::Rect r(x, y, x + w, y + h);
	r.clip(Common::Rect(kScreenWidth, kScreenHeight));
	if (r.isEmpty())
		return;

	_system->copyRectToScreen(_screen.getBasePtr(r.left, r.top), _screen.pitch, r.left, r.top, r.width(), r.height());
	if (!_batchScreenUpdates)
		_system->updateScreen();
}

// Original blitRect: rectangle (x0, y0) - (x1, y1) of the screen, clipped at the right and bottom
// screen edges. Mode 0 saves the screen into buf, mode 1 draws buf with colour 0 transparent,
// mode 2 copies buf back opaque, other modes do nothing.
// The original uses the clipped width as the pitch of buf, which skews sprites cut by the right
// edge. srcPitch is the real width of buf here.
void BlueIceEngine::blitRect(int16 x0, int16 y0, int16 x1, int16 y1, int16 srcPitch, byte *buf, int mode) {
	int16 h = MIN<int16>(y1, kScreenHeight) - y0;
	int16 w = MIN<int16>(x1, kScreenWidth) - x0;
	// Negative positions are not checked by the original
	if (w <= 0 || h <= 0 || x0 < 0 || y0 < 0)
		return;

	for (int16 row = 0; row < h; row++) {
		byte *scr = (byte *)_screen.getBasePtr(x0, y0 + row);
		byte *src = buf + row * srcPitch;
		switch (mode) {
		case 0:
			memcpy(src, scr, w);
			break;
		case 1:
			for (int16 col = 0; col < w; col++) {
				if (src[col])
					scr[col] = src[col];
			}
			break;
		case 2:
			memcpy(scr, src, w);
			break;
		default:
			break;
		}
	}
}

// Original sprite_drawSaveBg: saves the background into saveBuf (if any), then draws the sprite
// with colour 0 transparent.
void BlueIceEngine::spriteDrawSaveBg(const byte *sprite, int16 x, int16 y, int16 w, int16 h, byte *saveBuf) {
	if (saveBuf)
		blitRect(x, y, x + w, y + h, w, saveBuf, 0);
	blitRect(x, y, x + w, y + h, w, const_cast<byte *>(sprite), 1);
}

// Original img_draw: an IMG is u16 width, u16 height, u16 0, then width * height pixels.
void BlueIceEngine::imgDraw(const byte *img, int16 x, int16 y, bool update) {
	int16 w = READ_LE_INT16(img);
	int16 h = READ_LE_INT16(img + 2);
	spriteDrawSaveBg(img + 6, x, y, w, h, nullptr);
	if (update)
		screenUpdateRect(x, y, w, h);
}

// Original img_loadDraw: reads an IMG file (open_either) and draws it.
void BlueIceEngine::imgLoadDraw(const char *name, int16 x, int16 y, bool update) {
	// Not in the original: text\ sprites (drop-cap letters) are looked for in the language folder first
	Common::SeekableReadStream *file = openTextInLang(name);
	if (!file)
		file = openEither(name);
	if (!file)
		error("Can't open file %s", name);

	int16 w = file->readSint16LE();
	int16 h = file->readSint16LE();
	file->readSint16LE(); // always 0

	byte *pixels = new byte[w * h];
	file->read(pixels, w * h);
	delete file;

	spriteDrawSaveBg(pixels, x, y, w, h, nullptr);
	if (update)
		screenUpdateRect(x, y, w, h);

	delete[] pixels;
}

} // End of namespace BlueIce
