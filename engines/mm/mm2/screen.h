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
 */

#ifndef MM_MM2_SCREEN_H
#define MM_MM2_SCREEN_H

#include "common/array.h"
#include "graphics/screen.h"
#include "mm/mm2/gfx/display_driver.h"
#include "mm/mm2/gfx/windows.h"

namespace Common {
class WriteStream;
}

namespace MM {
namespace MM2 {

namespace Gfx {
struct ImageFrame;
struct TextWindowState;
}

class Resources;

class DisplayPages : public Graphics::Screen {
	const Resources &_resources;
	Gfx::DisplayDriver _displayDriver;
	Gfx::Windows _windows;
	uint16 _mainTextWindow;
	uint16 _mainGraphicsWindow;
	Graphics::ManagedSurface _back;
	byte _selected = 0;

	Graphics::ManagedSurface &page(int index) { return index ? _back : *this; }
	bool canSavePages() const;

public:
	explicit DisplayPages(const Resources &resources);
	uint16 mainTextWindow() const { return _mainTextWindow; }
	uint16 mainGraphicsWindow() const { return _mainGraphicsWindow; }
	void writeDisplayPixels(const byte *pixels, uint sourcePitch, int x, int y, int width, int height);
	bool scrollPlayTextWindow(byte left, byte top, byte right, byte bottom, byte background);
	void copyDisplayPageRect(int16 source, int16 destination, int16 left, int16 top, int16 right,
		int16 bottom);
	Gfx::Windows &windows();
	void drawSurface(const Graphics::ManagedSurface &surface, int x, int y,
		const Graphics::ManagedSurface *mask = nullptr, bool updateScreen = true);
	void drawTextAt(uint textX, uint textY, const Common::String &text, byte color,
		bool updateScreen = true);
	void drawTextAt(uint textX, uint textY, const Common::String &text, byte color,
		byte background, bool updateScreen);
	void drawText(uint col, uint row, const Common::String &text, byte color,
		bool updateScreen = true);
	void drawText(uint col, uint row, const Common::String &text, byte color,
		byte background, bool updateScreen);
	void drawCenteredText(uint row, const Common::String &text, byte color,
		bool updateScreen = true);
	void drawCenteredTextOpaque(uint row, const Common::String &text, byte color);
	void drawImageFrame(const Gfx::ImageFrame &frame, int16 x, int16 y, bool masked = true,
		bool updateScreen = false);
	void fillPixelRectInclusive(int x1, int y1, int x2, int y2, byte color);
	void drawSurfaceClipped(const Graphics::ManagedSurface &surface, int x, int y,
		const Common::Rect &clip, const Graphics::ManagedSurface *mask = nullptr,
		bool updateScreen = true);
	bool drawPlayWrappedText(const char *text, byte left, byte top, byte right, byte bottom,
		byte column, byte row, byte alignment, byte color, byte background,
		Gfx::TextWindowState *result = nullptr);
	void xorPixelRectInclusive(int x1, int y1, int x2, int y2, byte color);
	void clearMenu2Cells(uint x1, uint y1, uint x2, uint y2);
	void drawCharacterFrame(byte color);
	void drawTextHorizontalBorder(uint left, uint right, uint row, byte color);
	void drawTextVerticalBorder(uint top, uint bottom, uint col, byte color);

	bool visibleSelected() const { return _selected == 0; }
	Graphics::ManagedSurface &activeSurface() { return page(_selected); }
	void openBackPage();
	void selectPage(int16 index);
	void copyPage(int16 from, int16 to);
	void swapPages(int16 first, int16 second);
	void copyRegion(int16 from, int16 to, int16 left, int16 top, int16 right, int16 bottom, const Gfx::DisplayDriver &driver);
	bool copyScreenToBack();
	bool captureRegion(const Common::Rect &rect, Common::Array<byte> &pixels, bool visible);
	bool writePages(Common::WriteStream &out);
	void restorePages(const Common::Array<byte> &pixels);
};

} // namespace MM2
} // namespace MM

#endif
