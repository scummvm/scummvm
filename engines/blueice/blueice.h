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

#include "common/array.h"

#include "graphics/surface.h"

struct ADGameDescription;

namespace Common {
class SeekableReadStream;
}

namespace BlueIce {

// Original screen: one 8-bit 640x480 buffer (Screen.c)
static const int kScreenWidth = 640;
static const int kScreenHeight = 480;

// Pointers are 32x32 frames in ptrs.img
static const int kPointerSize = 32;
static const int kPointerCount = 108;
static const int16 kPointerInfo = 99;

// Sections of all.rik, in the order of the original g_txtStory[7] pointers
enum TextSection {
	kTextStory = 0,
	kTextRules = 1,
	kTextThoughts = 2,
	kTextBooks = 3,
	kTextMisc = 4,
	kTextInfo = 5,
	kTextCharacters = 6,
	kTextSectionCount = 7
};

static const int kTextBufSize = 4000;

// Game state sizes (original SAVEnn.ICE fields)
static const int kFlagCount = 255;
static const int kVarCount = 100;
static const int kInventoryCount = 50;
static const int kRoomCount = 32;

// Pointer shown while a room loads (original room_load)
static const int16 kPointerWait = 42;

class BlueIceEngine : public Engine {
public:
	BlueIceEngine(OSystem *syst, const ADGameDescription *gameDesc);
	~BlueIceEngine() override;

	Common::Error run() override;
	bool hasFeature(EngineFeature f) const override;

	Common::Language getLanguage() const;
	Common::Platform getPlatform() const;

	// File access
	Common::SeekableReadStream *openEither(const char *name);
	Common::SeekableReadStream *openLang(const char *name);
	Common::SeekableReadStream *openTextInLang(const char *name);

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

	// Text
	static void rikDecrypt(byte *buf, const char *key, int32 len);
	void loadAllText();
	void textGetEntry(TextSection section, int16 n);
	static byte textRemapChar(byte c);
	void fontDrawChar(byte c, int16 x, int16 y);
	void textPrint(const char *text, int16 setX, int16 y, int16 maxChars, int16 shape, int16 xOffset);
	void screenShowPictureText(TextSection section, const char *name, int16 entry, int16 shape, int16 xOffset,
	                           const char *imgName, int16 imgX, int16 imgY);

	// Rooms (original room_load / room_draw / roomState_*)
	void initGameState();
	void roomLoad();
	void roomDraw();
	void flagsApplyCombos();
	void roomTimersReset();
	void roomStateSelect();
	void roomStateOnFlag(byte flag);
	void roomStateFixVars();
	void roomTimerArm(int timer);

	// Pointer (original MOUSE.C)
	void ptrSelectCurrent();

private:
	const ADGameDescription *_gameDescription;

	// Language subfolder: "eng", "fre", "ger", "ita" or "spa"
	const char *_langDir;

	// 640x480 8-bit back buffer
	Graphics::Surface _screen;

	// FI1 global colour table, entries 240..255 are the UI colours
	byte _fi1Palette[256 * 3];
	// blue.pal, 16 RGB entries copied into the UI colours
	byte _bluePal[16 * 3];
	// Set while the intro plays, prevents the blue tint
	bool _inIntro;

	// FI1 decoder output position
	byte *_fi1Dst;
	int16 _fi1Left;
	int16 _fi1Width;
	int16 _fi1X;
	int16 _fi1Y;
	void fi1PutPixel(byte color);

	// Decrypted all.rik, NUL terminated and its sections
	char *_allText;
	const char *_txtSections[kTextSectionCount];
	// Text entry work buffer
	char _textBuf[kTextBufSize];
	// cset2.img: 128 glyphs of 16x16 pixels
	byte *_fontData;
	// Text output position, kept between calls
	int16 _textX;
	int16 _textY;
	// init.let: drop-cap letter (text\letNN.img, NN = value & 0x1F) of the story page of each room
	byte _initLet[35];
	// '"' is drawn alternately as an opening and a closing quote
	bool _quoteToggle;

	// Game state (original SAVEnn.ICE fields)
	int16 _room;                          // g_room
	byte _flags[kFlagCount + 1];          // g_flags; one more byte, the original writes g_flags[255] (see flagsApplyCombos)
	byte _vars[kVarCount];                // g_vars
	int16 _inventory[kInventoryCount];    // g_inventory
	byte _save20B[kRoomCount];            // save_b20B, role unknown yet (room 0 eye sequence sets entry 0)

	// Room timers, 2 slots (original g_timerFrom / g_timerTo / g_timerDelay / g_timerVar)
	int16 _timerFrom[2];
	int16 _timerTo[2];
	int16 _timerDelay[2];
	int16 _timerVar[2];

	// icxNN of the current room, read whole (original dword_4369D0) and its sprite bank (original g_roomSprites)
	byte *_icxData;
	Common::Array<const byte *> _roomSprites;
	// Last room loaded (original word_42D824)
	int16 _loadedRoom;
	// Set when room sprites were drawn (original g_screenDirty)
	bool _screenDirty;

	// ptrs.img: kPointerCount raw 32x32 frames, no header
	byte *_ptrsImg;
	// Pointer held by the player = frame in ptrs.img (starts as the info pointer)
	int16 _curPointer;

	void handleEvents();
};

} // End of namespace BlueIce

#endif // BLUEICE_BLUEICE_H
