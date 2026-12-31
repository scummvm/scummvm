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

#ifndef MM_MM2_SCREEN_H
#define MM_MM2_SCREEN_H

#include "common/array.h"
#include "graphics/screen.h"
#include "mm/mm2/gfx/display_driver.h"
#include "mm/mm2/gfx/windows.h"

namespace Common {

class WriteStream;

} // namespace Common

namespace MM {
namespace MM2 {

namespace Gfx {

struct ImageFrame;
struct TextWindowState;

} // namespace Gfx

class Resources;

/**
 * Owns the play screen pages and routes drawing through the window and display drivers.
 */
class DisplayPages : public Graphics::Screen {
public:
	/**
	 * Bind the resource font and graphics driver and activate the main text and graphics windows.
	 */
	explicit DisplayPages(const Resources &resources);

	/**
	 * Clear the menu's inclusive cell rectangle through the main graphics window.
	 */
	void clearMenu2Cells(uint x1, uint y1, uint x2, uint y2);

	/**
	 * Clamp and order pixel corners for the active graphics window before copying between distinct pages.
	 */
	void copyDisplayPageRect(int16 source, int16 destination, int16 left, int16 top, int16 right,
		int16 bottom);

	/**
	 * Center text on a 40-column row, starting at column zero for longer strings. Optionally
	 * refresh the visible page.
	 */
	void drawCenteredText(uint row, const Common::String &text, byte color,
		bool updateScreen = true);

	/**
	 * Clear the centered text cells to black before drawing, leaving screen presentation to the caller.
	 */
	void drawCenteredTextOpaque(uint row, const Common::String &text, byte color);

	/**
	 * Draw the character frame in the requested color and restore the previous text foreground.
	 */
	void drawCharacterFrame(byte color);

	/**
	 * Clamp the frame origin and align X down to a four-pixel CGA or eight-pixel EGA boundary.
	 * Optionally apply the frame mask and present the result.
	 */
	void drawImageFrame(const Gfx::ImageFrame &frame, int16 x, int16 y, bool masked = true,
		bool updateScreen = false);

	/**
	 * Wrap text in inclusive cell bounds from the given relative cursor. Optionally return the
	 * resulting window state on success.
	 */
	bool drawPlayWrappedText(const char *text, byte left, byte top, byte right, byte bottom,
		byte column, byte row, byte alignment, byte color, byte background,
		Gfx::TextWindowState *result = nullptr);

	/**
	 * Draw the surface at a pixel origin, clipping to the screen and copying only zero-valued mask
	 * pixels when a mask is supplied.
	 */
	void drawSurface(const Graphics::ManagedSurface &surface, int x, int y,
		const Graphics::ManagedSurface *mask = nullptr, bool updateScreen = true);

	/**
	 * Intersect the clip rectangle with the display, copy unmasked runs to the selected page and
	 * update only if requested and visible.
	 */
	void drawSurfaceClipped(const Graphics::ManagedSurface &surface, int x, int y,
		const Common::Rect &clip, const Graphics::ManagedSurface *mask = nullptr,
		bool updateScreen = true);

	/**
	 * Draw at character coordinates on a black background, optionally presenting the visible page.
	 */
	void drawText(uint col, uint row, const Common::String &text, byte color,
		bool updateScreen = true);

	/**
	 * Draw at character coordinates using the given foreground and background colors.
	 */
	void drawText(uint col, uint row, const Common::String &text, byte color,
		byte background, bool updateScreen);

	/**
	 * Draw at a pixel origin on black, wrapping at the screen edge.
	 */
	void drawTextAt(uint textX, uint textY, const Common::String &text, byte color,
		bool updateScreen = true);

	/**
	 * Rasterize text at a pixel origin, honoring newlines and wrapping at the screen edge.
	 * Background 0xff is transparent in EGA but black in CGA.
	 */
	void drawTextAt(uint textX, uint textY, const Common::String &text, byte color,
		byte background, bool updateScreen);

	/**
	 * Draw a horizontal border between text columns without changing the saved foreground.
	 */
	void drawTextHorizontalBorder(uint left, uint right, uint row, byte color);

	/**
	 * Draw a vertical border between text rows without changing the saved foreground.
	 */
	void drawTextVerticalBorder(uint top, uint bottom, uint col, byte color);

	/**
	 * Fill the selected page through the last pixel of both axes.
	 */
	void fillPixelRectInclusive(int x1, int y1, int x2, int y2, byte color);

	/**
	 * Return the handle of the full 320 by 200 graphics window.
	 */
	uint16 mainGraphicsWindow() const { return _mainGraphicsWindow; }

	/**
	 * Return the handle of the initial 40-column, 24-row text window.
	 */
	uint16 mainTextWindow() const { return _mainTextWindow; }

	/**
	 * Scroll the selected text area up one character row and clear the bottom with the mode-masked
	 * background. Return false for an invalid surface or region.
	 */
	bool scrollPlayTextWindow(byte left, byte top, byte right, byte bottom, byte background);

	/**
	 * Retarget the window driver to the selected page and return the shared window manager.
	 */
	Gfx::Windows &windows();

	/**
	 * Copy an indexed pixel rectangle to the selected page using sourcePitch bytes between rows.
	 */
	void writeDisplayPixels(const byte *pixels, uint sourcePitch, int x, int y, int width, int height);

	/**
	 * XOR the color into the inclusive rectangle after clamping each corner to the selected surface.
	 */
	void xorPixelRectInclusive(int x1, int y1, int x2, int y2, byte color);

	/**
	 * Return the current drawing surface, which need not be the visible page.
	 */
	Graphics::ManagedSurface &activeSurface() { return page(_selected); }

	/**
	 * Copy a nonempty in-bounds rectangle into tightly packed rows. Read the selected page unless
	 * visible forces the front page.
	 */
	bool captureRegion(const Common::Rect &rect, Common::Array<byte> &pixels, bool visible);

	/**
	 * Copy an entire page to the other without changing the drawing selection. Ignore invalid or
	 * identical page indices.
	 */
	void copyPage(int16 from, int16 to);

	/**
	 * Copy an inclusive pixel rectangle between distinct valid pages using the supplied driver's
	 * pixel packing rules.
	 */
	void copyRegion(int16 from, int16 to, int16 left, int16 top, int16 right, int16 bottom, const Gfx::DisplayDriver &driver);

	/**
	 * Copy the front 320 by 200 pixels to the back page if both pages are large enough and the
	 * front is indexed.
	 */
	bool copyScreenToBack();

	/**
	 * Allocate a screen-sized indexed back page and clear it to black.
	 */
	void openBackPage();

	/**
	 * Restore front then back pixels from a save, ignoring mismatched page dimensions or payload sizes.
	 */
	void restorePages(const Common::Array<byte> &pixels);

	/**
	 * Select the visible page (0) or back page (1) for drawing. Ignore any other index.
	 */
	void selectPage(int16 index);

	/**
	 * Exchange the contents of the two distinct valid pages without changing the selected index.
	 */
	void swapPages(int16 first, int16 second);

	/**
	 * Return whether drawing currently targets the visible page.
	 */
	bool visibleSelected() const { return _selected == 0; }

	/**
	 * Write both indexed pages in front-to-back order without row padding. Return false on
	 * incompatible surfaces or stream failure.
	 */
	bool writePages(Common::WriteStream &out);

private:
	const Resources &_resources;       ///< Engine resources supplying images and font data.
	Gfx::DisplayDriver _displayDriver; ///< Draws into the selected display page.
	Gfx::Windows _windows;             ///< Window stack sharing the display driver.
	uint16 _mainTextWindow;            ///< Main text window handle, in character coordinates.
	uint16 _mainGraphicsWindow;        ///< Main drawing window handle, in pixel coordinates.
	Graphics::ManagedSurface _back;    ///< Off-screen surface for page one.
	byte _selected = 0;                ///< Drawing destination: zero for the screen, one for the back page.

	/**
	 * Check that both pages have the dimensions and one-byte pixels required by the save format.
	 */
	bool canSavePages() const;

	/**
	 * Resolve page zero to the visible surface and page one to the back buffer.
	 */
	Graphics::ManagedSurface &page(int index) { return index ? _back : *this; }
};

} // namespace MM2
} // namespace MM

#endif
