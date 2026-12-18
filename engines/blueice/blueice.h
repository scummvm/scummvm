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

#ifndef BLUEICE_BLUEICE_H
#define BLUEICE_BLUEICE_H

#include "common/language.h"
#include "common/platform.h"

#include "engines/engine.h"

#include "graphics/surface.h"

struct ADGameDescription;

namespace Common {
class SeekableReadStream;
}

namespace BlueIce {

// Original screen: one 8-bit 640x480 buffer (Screen.c)
static const int kScreenWidth = 640;
static const int kScreenHeight = 480;

// Pointers are 32x32 frames in ptrs.img (original g_curPointer, see enum Pointer in the IDB)
static const int kPointerSize = 32;
static const int kPointerCount = 108;
static const int16 kPointerInfo = 99;

class BlueIceEngine : public Engine {
public:
	BlueIceEngine(OSystem *syst, const ADGameDescription *gameDesc);
	~BlueIceEngine() override;

	Common::Error run() override;
	bool hasFeature(EngineFeature f) const override;

	Common::Language getLanguage() const;
	Common::Platform getPlatform() const;

	// File access (original open_either / open_lang)
	Common::SeekableReadStream *openEither(const char *name);
	Common::SeekableReadStream *openLang(const char *name);

	// Screen (original Screen.c)
	void screenUpdateAll();
	void screenSetPalette(const byte *palette, uint16 count);
	void paletteSetBlueTint();
	void fi1LoadScreen(const char *name, uint16 numColors, int16 x, int16 y, bool keepPalette, bool unused);
	void screenUpdateRect(int16 x, int16 y, int16 w, int16 h);
	void blitRect(int16 x0, int16 y0, int16 x1, int16 y1, int16 srcPitch, byte *buf, int mode);
	void spriteDrawSaveBg(const byte *sprite, int16 x, int16 y, int16 w, int16 h, byte *saveBuf);
	void imgDraw(const byte *img, int16 x, int16 y, bool update);
	void imgLoadDraw(const char *name, int16 x, int16 y, bool update);

	// Pointer (original MOUSE.C / ptr_*)
	void ptrSelectCurrent();

private:
	const ADGameDescription *_gameDescription;

	// Language subfolder: "eng", "fre", "ger", "ita" or "spa" (original g_langDir)
	const char *_langDir;

	// 640x480 8-bit back buffer (original g_screenBuf)
	Graphics::Surface _screen;

	// FI1 global colour table, entries 240..255 are the UI colours (original fi1_palette / g_uiPalette)
	byte _fi1Palette[256 * 3];
	// blue.pal, 16 RGB entries copied into the UI colours (original g_bluePal)
	byte _bluePal[16 * 3];
	// Set while the intro plays, prevents the blue tint (original word_428CDC)
	bool _inIntro;

	// FI1 decoder output position (original fi1_putPixel state)
	byte *_fi1Dst;
	int16 _fi1Left;
	int16 _fi1Width;
	int16 _fi1X;
	int16 _fi1Y;
	void fi1PutPixel(byte color);

	// ptrs.img: kPointerCount raw 32x32 frames, no header (original g_ptrsImg)
	byte *_ptrsImg;
	// Pointer held by the player = frame in ptrs.img (original g_curPointer, starts as the info pointer)
	int16 _curPointer;

	void handleEvents();
};

} // End of namespace BlueIce

#endif // BLUEICE_BLUEICE_H
