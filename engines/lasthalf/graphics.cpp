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

#include "lasthalf/graphics.h"
#include "lasthalf/lasthalf.h"

#include "common/system.h"
#include "graphics/pixelformat.h"

namespace Lasthalf {

const char *kCommandNames[] = {
	"Examine", "Go", "Open", "Close", "Hit", "Take", "Speak", "Operate",
	// Save (F9) / Load (F10): original menu entries 9/10 (lasthalf.exe
	// DS:0x289a/0x28b0, menu draw lm0x3ce7/0x3cff at LOCATE rows 11/12 —
	// engine y=142/156 via kCommandY + 14*i). They open ScummVM's
	// save/load dialogs instead of the original's name-prompt flow.
	"Save", "Load",
	// Quit: original menu entry 11 (DS:0x28c6, menu draw at LOCATE
	// row 13 — engine y=170 via kCommandY + 14*i), no F-key in the
	// original. Opens ScummVM's main menu dialog instead of the
	// original's quit flow.
	"Quit"
};
const int kNumCommands = 11;

// Rows 0..kNumHotkeyCommands-1 carry the F1..F10 labels; the Quit row
// has no hotkey (the original's menu entry 11 has no F-key either).
static const int kNumHotkeyCommands = 10;

GraphicsManager::GraphicsManager(LasthalfEngine *engine)
	: _engine(engine),
	  _framebuffer(nullptr),
	  _pitch(0) {
}

GraphicsManager::~GraphicsManager() {
	if (_framebuffer) {
		free(_framebuffer);
		_framebuffer = nullptr;
	}
}

bool GraphicsManager::init() {
	_pitch = kScreenWidth;
	_framebuffer = (byte *)calloc(_pitch * kScreenHeight, 1);
	return _framebuffer != nullptr;
}

void GraphicsManager::clear(byte color) {
	memset(_framebuffer, color, _pitch * kScreenHeight);
}

void GraphicsManager::blitPix(const PixImage *pix, int x, int y, bool transparent) {
	blitPixInternal(pix, x, y, transparent);
}

void GraphicsManager::blitPixInternal(const PixImage *pix, int x, int y, bool transparent) {
	if (!pix || !pix->getPixels())
		return;

	int w = pix->getWidth();
	int h = pix->getHeight();
	const byte *src = pix->getPixels();

	for (int row = 0; row < h; row++) {
		int dy = y + row;
		if (dy < 0 || dy >= kScreenHeight)
			continue;

		byte *dst = _framebuffer + dy * _pitch;

		for (int col = 0; col < w; col++) {
			int dx = x + col;
			if (dx < 0 || dx >= kScreenWidth)
				continue;

			byte c = src[row * w + col];
			if (transparent && c == 0)
				continue;
			dst[dx] = c;
		}
	}
}

void GraphicsManager::drawChar(int x, int y, byte ch, byte color) {
	// Use the LasthalfFont's drawChar via a temporary Surface wrapper
	Graphics::Surface surf;
	surf.w = kScreenWidth;
	surf.h = kScreenHeight;
	surf.pitch = _pitch;
	surf.format = Graphics::PixelFormat::createFormatCLUT8();
	surf.setPixels(_framebuffer);

	_font.drawChar(&surf, ch, x, y, color);
}

void GraphicsManager::drawText(int x, int y, const Common::String &text, byte color) {
	int cx = x;
	for (uint32 i = 0; i < text.size(); i++) {
		drawChar(cx, y, text[i], color);
		cx += kFontWidth;
	}
}

void GraphicsManager::drawTextWrap(int x, int y, int w, const Common::String &text, byte color) {
	int cx = x;
	int cy = y;
	int maxX = x + w;
	int wordStart = 0;

	for (uint32 i = 0; i <= text.size(); i++) {
		char c = (i < text.size()) ? text[i] : ' ';

		if (c == ' ' || c == '\n' || i == text.size()) {
			// Draw the word
			int wordLen = i - wordStart;
			if (wordLen > 0) {
				int wordW = wordLen * kFontWidth;
				if (cx + wordW > maxX && cx > x) {
					cx = x;
					cy += kLineHeight;
				}
				for (int j = wordStart; j < (int)i; j++) {
					drawChar(cx, cy, text[j], color);
					cx += kFontWidth;
				}
			}
			if (c == '\n') {
				cx = x;
				cy += kLineHeight;
			} else if (i < text.size()) {
				drawChar(cx, cy, ' ', color);
				cx += kFontWidth;
			}
			wordStart = i + 1;
		}
	}
}

void GraphicsManager::fillRect(int x, int y, int w, int h, byte color) {
	for (int row = 0; row < h; row++) {
		int dy = y + row;
		if (dy < 0 || dy >= kScreenHeight)
			continue;
		byte *dst = _framebuffer + dy * _pitch;
		for (int col = 0; col < w; col++) {
			int dx = x + col;
			if (dx < 0 || dx >= kScreenWidth)
				continue;
			dst[dx] = color;
		}
	}
}

void GraphicsManager::drawRect(int x, int y, int w, int h, byte color) {
	// Top and bottom
	for (int col = 0; col < w; col++) {
		if (x + col >= 0 && x + col < kScreenWidth) {
			if (y >= 0 && y < kScreenHeight)
				_framebuffer[y * _pitch + x + col] = color;
			if (y + h - 1 >= 0 && y + h - 1 < kScreenHeight)
				_framebuffer[(y + h - 1) * _pitch + x + col] = color;
		}
	}
	// Left and right
	for (int row = 0; row < h; row++) {
		if (y + row >= 0 && y + row < kScreenHeight) {
			if (x >= 0 && x < kScreenWidth)
				_framebuffer[(y + row) * _pitch + x] = color;
			if (x + w - 1 >= 0 && x + w - 1 < kScreenWidth)
				_framebuffer[(y + row) * _pitch + x + w - 1] = color;
		}
	}
}

void GraphicsManager::renderTitle() {
	clear(0);

	// Load and center title.pix
	PixImage *title = _engine->getPix("title.pix");
	if (title) {
		int x = (kScreenWidth - title->getWidth()) / 2;
		int y = (kScreenHeight - title->getHeight()) / 2 - 20;
		blitPix(title, x, y, false);
	}

	// "Press any key" prompt
	drawText(220, 300, "Press Any Key To Begin.", 15);
	drawText(32, 320, "SoftLab Software Laboratories. Copyrighted 1990. All Rights Reserved.", 15);
}

void GraphicsManager::renderGameFrame() {
	clear(0);

	// Draw borders
	for (int i = 0; i < kNumBorders; i++) {
		PixImage *border = _engine->getPix(kBorders[i].file);
		if (border)
			blitPix(border, kBorders[i].x, kBorders[i].y, false);
	}

	// Panel window frames and labels. The original draws the frames once at
	// startup (LINE boxes, persisting in VRAM) and prints the labels in the
	// hub / command-menu sub. This engine redraws the whole screen every
	// pass, so both are drawn here every frame — after the borders, before
	// the room picture, sprites and inventory items, matching the original
	// z-order (startup frames, then composer draws).
	drawRect(kInvFrameX, kInvFrameY, kInvFrameW, kInvFrameH, 15);
	drawRect(kExitsFrameX, kExitsFrameY, kExitsFrameW, kExitsFrameH, 15);
	drawText(kInventoryLabelX, kInventoryLabelY, "Inventory", 15);
	// The original's text output clears the cell background to black
	// (BIOS attribute write): behind "Exits" (LOCATE 9/38 — 5 cells,
	// x296..335, row 9 = y112..125) the border art's noise band is
	// erased. Verified against a VRAM dump of the original.
	fillRect(kExitsLabelX, kExitsLabelY - kFontCellTop, 5 * kFontWidth, kFontHeight, 0);
	drawText(kExitsLabelX, kExitsLabelY, "Exits", 15);
	drawText(kCommandsLabelX, kCommandsLabelY, "Commands", 15);
}

void GraphicsManager::renderRoomName(const Common::String &name) {
	// Original: hub LOCATE 1/1 (lm0x09ca) — cell origin (0,0), so the
	// capital-top line (engine text y) is y=2 and the text starts at x=0.
	drawText(0, 2, name, 15);
}

void GraphicsManager::renderRoomPicture(const PixImage *pix) {
	if (pix)
		blitPix(pix, kRoomPicX, kRoomPicY, false);
}

void GraphicsManager::drawExitMarker(const Common::Rect &r) {
	// Hollow white outline (color 15) of the marker rect. The rect comes
	// from the room class kExitGlyphN constants in absolute screen space
	// (original RT3E_137 draw positions) — no room-picture offset.
	drawRect(r.left, r.top, r.width(), r.height(), 15);
}

void GraphicsManager::drawSprite(const char *file, int x, int y) {
	// State-dependent room sprite (Room::drawSprites). Positions are
	// absolute screen coordinates from the original composer; the PIX goes
	// through the engine's cache (uppercase table name, lowercase disk
	// file). The original blits these with PUT mode 0xff03, which is
	// OPAQUE: the sprite files are rectangular patches whose color-0
	// areas are intentional (dark doorways, shadows — e.g. D14AOPEN.PIX
	// is a solid black box that blacks out the closed door). Only the
	// cursor and panel glyphs use the transparent mode 0xff04.
	PixImage *pix = _engine->getPix(file);
	if (pix)
		blitPix(pix, x, y, false);
}

void GraphicsManager::renderCommands(int armedCmd) {
	for (int i = 0; i < kNumCommands; i++) {
		int y = kCommandY + i * kCommandRowH;
		byte color = (i == armedCmd) ? 9 : 15;  // highlight armed in light blue

		// Command name
		drawText(kCommandX, y, kCommandNames[i], color);

		// F-key label (right-aligned at kCommandFKeyRightX); the Quit
		// row has no hotkey.
		if (i < kNumHotkeyCommands) {
			Common::String fkey = Common::String::format("F%d", i + 1);
			int fx = kCommandFKeyRightX - (int)fkey.size() * kFontWidth;
			drawText(fx, y, fkey, color);
		}
	}
}

void GraphicsManager::renderDescription(const Common::String &text) {
	drawTextWrap(kDescX, kDescY, kDescW, text, 15);
}

void GraphicsManager::renderCursor(const PixImage *cursorPix, int x, int y) {
	if (cursorPix && cursorPix->getPixels()) {
		// Draw cursor PIX with hotspot at top-left
		blitPix(cursorPix, x, y, true);
	} else {
		// Fallback: simple crosshair cursor
		for (int i = -3; i <= 3; i++) {
			if (x + i >= 0 && x + i < kScreenWidth && y >= 0 && y < kScreenHeight)
				_framebuffer[y * _pitch + x + i] = 15;
			if (y + i >= 0 && y + i < kScreenHeight && x >= 0 && x < kScreenWidth)
				_framebuffer[(y + i) * _pitch + x] = 15;
		}
	}
}

void GraphicsManager::flushToScreen() {
	Graphics::Surface *screen = _engine->getSystem()->lockScreen();
	if (screen) {
		byte *dst = (byte *)screen->getPixels();
		int dstPitch = screen->pitch;

		for (int y = 0; y < kScreenHeight; y++) {
			memcpy(dst + y * dstPitch, _framebuffer + y * _pitch, kScreenWidth);
		}

		_engine->getSystem()->unlockScreen();
	}
	_engine->getSystem()->updateScreen();
}

} // End of namespace Lasthalf
