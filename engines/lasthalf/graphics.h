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

#ifndef LASTHALF_GRAPHICS_H
#define LASTHALF_GRAPHICS_H

#include "common/scummsys.h"
#include "common/rect.h"
#include "common/str.h"
#include "graphics/surface.h"

#include "lasthalf/pix.h"
#include "lasthalf/font.h"
#include "lasthalf/rooms.h"

namespace Lasthalf {

class LasthalfEngine;

// Screen layout constants (from VRAM analysis of EGA mode 0x10)
static const int kRoomPicX      = 1;
static const int kRoomPicY      = 20;
static const int kRoomPicW      = 289;
static const int kRoomPicH      = 167;

static const int kCommandX      = 472;
static const int kCommandY      = 30;
static const int kCommandRowH   = 14;

static const int kDescX         = 10;
static const int kDescY         = 240;
static const int kDescW         = 620;

// Border image positions
static const struct { const char *file; int x; int y; } kBorders[] = {
	{ "lasthaf1.pix",   0,   0 },
	{ "lasthaf2.pix", 249,   0 },
	{ "lasthaf3.pix", 451,   0 },
	{ "lasthaf4.pix",   0, 320 },
	{ "lasthaf5.pix",   0, 187 },
};
static const int kNumBorders = 5;

// Command list entries (defined in graphics.cpp)
extern const char *kCommandNames[];
extern const int kNumCommands;

/**
 * GraphicsManager — owns the screen framebuffer and renders all screens.
 *
 * The framebuffer is a 640x350 8bpp indexed surface using the EGA palette.
 * All drawing happens here; flushToScreen() copies to the system surface.
 */
class GraphicsManager : public RoomGraphics {
public:
	GraphicsManager(LasthalfEngine *engine);
	~GraphicsManager();

	bool init();
	void clear(byte color = 0);

	// Low-level drawing
	void blitPix(const PixImage *pix, int x, int y, bool transparent = false);
	void drawChar(int x, int y, byte ch, byte color);
	void drawText(int x, int y, const Common::String &text, byte color);
	void drawTextWrap(int x, int y, int w, const Common::String &text, byte color);
	void fillRect(int x, int y, int w, int h, byte color);
	void drawRect(int x, int y, int w, int h, byte color);

	// Screen rendering
	void renderTitle();
	void renderGameFrame();          // borders + empty panels
	void renderRoomName(const Common::String &name);
	void renderRoomPicture(const PixImage *pix);
	void renderCommands(int armedCmd = -1);
	void renderDescription(const Common::String &text);
	// RoomGraphics interface: draw one exit marker box. The rect is both
	// the visual box and the go() click area (contains()), so the drawn
	// outline matches the clickable pixels exactly.
	void drawExitMarker(const Common::Rect &r) override;
	// RoomGraphics interface: draw one state-dependent room sprite
	// (Room::drawSprites) at absolute screen coordinates.
	void drawSprite(const char *file, int x, int y) override;
	void renderCursor(const PixImage *cursorPix, int x, int y);

	// Present framebuffer to screen
	void flushToScreen();

	// Accessors
	byte *getPixels() { return _framebuffer; }
	int   getPitch()  { return _pitch; }

private:
	LasthalfEngine *_engine;
	byte *_framebuffer;
	int   _pitch;
	LasthalfFont _font;

	void blitPixInternal(const PixImage *pix, int x, int y, bool transparent);
};

} // End of namespace Lasthalf

#endif // LASTHALF_GRAPHICS_H
