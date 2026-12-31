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

#ifndef MM_MM2_GFX_WINDOWS_H
#define MM_MM2_GFX_WINDOWS_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Gfx {

/**
 * Pixel, glyph and background operations needed by the window manager.
 */
class GraphicsDriver {
public:
	/**
	 * Allow a drawing backend to release its resources through the driver interface.
	 */
	virtual ~GraphicsDriver() {}

	/**
	 * Save an inclusive screen rectangle and return a handle for restoring the pixels.
	 */
	virtual uint16 captureRectangle(int16 left, int16 top, int16 right, int16 bottom) = 0;

	/**
	 * Render one font glyph at a text cell using the supplied style, palette indices and write mode.
	 */
	virtual void drawGlyph(byte glyph, byte style, byte column, byte row, byte foreground,
		byte background, const byte *font, bool xorMode) = 0;

	/**
	 * Draw between inclusive X coordinates on a scan line, optionally combining pixels by XOR.
	 */
	virtual void drawHorizontalLine(int16 left, int16 y, int16 right, bool xorMode) = 0;

	/**
	 * Apply the current drawing color to a pixel, replacing or XORing its previous value.
	 */
	virtual void drawPoint(int16 x, int16 y, bool xorMode) = 0;

	/**
	 * Draw between inclusive scan lines at a fixed X coordinate in the requested write mode.
	 */
	virtual void drawVerticalLine(int16 x, int16 top, int16 bottom, bool xorMode) = 0;

	/**
	 * Restore the saved rectangle identified by a capture handle.
	 */
	virtual void restoreRectangle(uint16 capture) = 0;

	/**
	 * Move pixels vertically inside inclusive bounds. Positive displacement moves them down; the
	 * caller fills exposed rows.
	 */
	virtual void scrollRectangle(int16 left, int16 top, int16 right, int16 bottom,
		int16 displacement) = 0;

	/**
	 * Select the palette index for subsequent line and point operations.
	 */
	virtual void setDrawColor(byte color) = 0;
};

/**
 * One slot in the graphics window stack, including the state restored on activation.
 */
struct GraphicsWindowRecord {
	int16 left;              ///< Leftmost pixel column.
	int16 top;               ///< Top pixel row.
	int16 right;             ///< Rightmost pixel column, inclusive.
	int16 bottom;            ///< Bottom pixel row, inclusive.
	int16 penX;              ///< Horizontal pen coordinate in pixels.
	int16 penY;              ///< Vertical pen coordinate in pixels.
	uint16 capture;          ///< Handle of the background saved for restoration.
	byte restoreMode;        ///< Low seven bits select restoration (1 saves the background); bit 7 suppresses clearing.
	byte xorRequested;       ///< Request XOR drawing instead of replacing pixels.
	byte fillColor;          ///< Fill color index.
	byte activationPriority; ///< Zero for a free slot, 0x80 when allocated, otherwise the activation order.
};

/**
 * One slot in the text window stack, including the state restored on activation.
 */
struct TextWindowRecord {
	byte left;               ///< Leftmost character cell column.
	byte top;                ///< Top character cell row.
	byte right;              ///< Rightmost character cell column, inclusive.
	byte bottom;             ///< Bottom character cell row, inclusive.
	byte cursorColumn;       ///< Column relative to the left edge.
	byte cursorRow;          ///< Row relative to the top edge.
	byte foreground;         ///< Glyph color index.
	byte background;         ///< Background color index.
	byte restoreMode;        ///< Low seven bits select restoration (1 saves the background); bit 7 suppresses clearing.
	byte xorRequested;       ///< Request XOR drawing instead of replacing pixels.
	byte flags;              ///< Text alignment and glyph attributes such as inverse and underline.
	byte activationPriority; ///< Zero for a free slot, 0x80 when allocated, otherwise the activation order.
	const byte *font;        ///< Borrowed glyph data for this window.
	uint16 capture;          ///< Handle of the background saved for restoration.
};

/**
 * Original window table sizes, resident offsets and file cache capacity.
 */
enum {
	kWindowCount = 3,             ///< Slots in each window stack.
	kWindowRecordSize = 20,       ///< Bytes per original window record.
	kGraphicsWindowBase = 0x9ff6, ///< Resident offset of the graphics window table.
	kTextWindowBase = 0xa032,     ///< Resident offset of the text window table.
	kCachedFileCount = 2          ///< Number of cached resource pointers.
};

/**
 * Alignment and glyph style bits stored in a text window.
 */
enum TextWindowFlags {
	kTextAlignmentMask = 0x03, ///< Bits selecting the text alignment.
	kTextUnderline = 0x04,     ///< Draw a line beneath each glyph.
	kTextInverse = 0x08        ///< Reverse foreground and background.
};

/**
 * Manages overlapping text and graphics windows and their saved backgrounds.
 */
class Windows {
public:
	/**
	 * Borrow the drawing backend and initialize empty text and graphics window tables.
	 */
	explicit Windows(GraphicsDriver &driver) : _driver(driver) { reset(); }

	/**
	 * Forget all window records and cached pointers, clear both selections and enable cursor advance.
	 */
	void reset();

	/**
	 * Associate borrowed data with a valid file slot for later font selection.
	 */
	void setCachedFile(int16 index, const byte *data);

	/**
	 * Set the pixel dimensions used for clipping and computing the text grid.
	 */
	void setScreenSize(int16 width, int16 height);

	/**
	 * Select and prioritize a graphics window, saving and clearing its contents according to its
	 * restore mode.
	 */
	void activateGraphicsWindow(uint16 window);

	/**
	 * Select and prioritize a text window, optionally saving its pixels and clearing its cells.
	 */
	void activateTextWindow(uint16 window);

	/**
	 * Clamp a screen pixel in place to the last addressable row and column.
	 */
	void clampPixelToScreen(int16 &x, int16 &y) const;

	/**
	 * Translate a window-relative point into screen pixels and clamp it to the active graphics bounds.
	 */
	void clampPointToWindow(int16 &x, int16 &y) const;

	/**
	 * Limit the cell coordinates to the screen's complete eight-pixel columns and rows.
	 */
	void clampTextCellToScreen(byte &column, byte &row) const;

	/**
	 * Fill a text-relative cell range with the active background using the supplied base graphics
	 * window. Restore the previous graphics selection and driver color.
	 */
	void clearTextCells(byte left, byte top, byte right, byte bottom, uint16 baseGraphicsWindow);

	/**
	 * Reserve an inactive graphics slot for normalized pixel bounds. Return its handle, or zero
	 * when no slot is free.
	 */
	uint16 createGraphicsWindow(int16 left, int16 top, int16 right, int16 bottom);

	/**
	 * Reserve a text slot for normalized cell bounds with a home cursor and no font. Return zero
	 * if no slot is free.
	 */
	uint16 createTextWindow(byte left, byte top, byte right, byte bottom);

	/**
	 * Restore any requested capture, release the graphics slot and select the highest-priority
	 * remaining slot.
	 */
	void deactivateGraphicsWindow(uint16 window);

	/**
	 * Restore any requested capture, release the text slot and select the highest-priority
	 * remaining slot.
	 */
	void deactivateTextWindow(uint16 window);

	/**
	 * Frame the active text area using separate corner and edge glyphs.
	 */
	void drawBorderWithChars(byte topLeft, byte topRight, byte bottomLeft, byte bottomRight,
		byte topFill, byte bottomFill, byte leftFill, byte rightFill);

	/**
	 * Draw the character screen border with matching top and bottom edge glyphs.
	 */
	void drawCharacterFrame();

	/**
	 * Write a horizontal text divider with end caps on the given row.
	 */
	void drawHorizontalBorder(byte left, byte right, byte row);

	/**
	 * Move the pen to the requested endpoint and draw a clamped, window-relative horizontal line.
	 */
	void drawHorizontalLine(int16 startX, int16 y, int16 endX);

	/**
	 * Record the relative pen position and plot the corresponding clamped screen pixel.
	 */
	void drawPoint(int16 x, int16 y);

	/**
	 * Draw the standard dialog frame with distinct glyphs for each edge.
	 */
	void drawStandardDialogBorder();

	/**
	 * Write a vertical text divider with end caps in the given column.
	 */
	void drawVerticalBorder(byte top, byte bottom, byte column);

	/**
	 * Move the pen to the requested endpoint and draw a clamped, window-relative vertical line.
	 */
	void drawVerticalLine(int16 x, int16 startY, int16 endY);

	/**
	 * Fill inclusive window-relative bounds one scan line at a time using the active XOR setting.
	 */
	void fillWindowRectangle(int16 left, int16 top, int16 right, int16 bottom);

	/**
	 * Capture the graphics window's screen bounds and return the driver's handle.
	 */
	uint16 getGraphicsWindowCapture(uint16 window);

	/**
	 * Convert inclusive text cells to pixel bounds and return a capture of the whole window.
	 */
	uint16 getTextWindowCapture(uint16 window);

	/**
	 * Clamp both corners to the display and reorder the coordinates in place.
	 */
	void normalizePixelRectangle(int16 &left, int16 &top, int16 &right, int16 &bottom) const;

	/**
	 * Clamp both corners to the text grid and order them from top left to bottom right.
	 */
	void normalizeTextRectangle(byte &left, byte &top, byte &right, byte &bottom) const;

	/**
	 * Ask the driver to restore the pixel capture recorded for the graphics window.
	 */
	void restoreGraphicsCapture(uint16 window);

	/**
	 * Restore the pixels saved when the text window was activated.
	 */
	void restoreTextWindowCapture(uint16 window);

	/**
	 * Shift the text area up eight pixels and paint the exposed row in the text background color.
	 */
	void scrollActiveTextWindow();

	/**
	 * Scroll a pixel region using the opposite sign convention: positive displacement moves up.
	 */
	void scrollWindowNegated(int16 left, int16 top, int16 right, int16 bottom, int16 displacement);

	/**
	 * Shift the window-relative region down for positive pixel counts or up for negative counts
	 * and fill the exposed strip.
	 */
	void scrollWindowVertically(int16 left, int16 top, int16 right, int16 bottom, int16 displacement);

	/**
	 * Set both the graphics window's stored fill color and the driver's drawing color.
	 */
	void setActiveWindowDrawColor(byte color);

	/**
	 * Store relative pen coordinates without drawing or clipping them.
	 */
	void setPenPosition(int16 x, int16 y);

	/**
	 * Update the active text flags for wrapped output: 0 left, 1 right or 2 centered.
	 */
	void setTextAlignment(int16 alignment);

	/**
	 * Set the background used for glyphs and clearing the active text window.
	 */
	void setTextBackground(byte color);

	/**
	 * Set the foreground palette index for subsequent text in this window.
	 */
	void setTextColor(byte color);

	/**
	 * Clamp a cursor position to the screen grid and store it relative to the text window.
	 */
	void setTextCursor(byte column, byte row);

	/**
	 * Enable inverse glyphs. Disabling highlight clears the entire text flags byte.
	 */
	void setTextHighlight(int16 enabled);

	/**
	 * Enable the bottom glyph stroke. Disabling underline clears the entire text flags byte.
	 */
	void setTextUnderline(uint16 enabled);

	/**
	 * Bind the active text window's font to an occupied cache slot, ignoring missing entries.
	 */
	void setTextWindowCachedFile(int16 index);

	/**
	 * Return the cursor column relative to the active text window.
	 */
	byte textCursorX() const { return activeText().cursorColumn; }

	/**
	 * Return the cursor row relative to the active text window.
	 */
	byte textCursorY() const { return activeText().cursorRow; }

	/**
	 * Write a glyph with optional cursor advance, handling carriage return, line feed and
	 * scrolling. Code 0x100 clears the window and homes the cursor.
	 */
	void writeCharacter(uint16 characterCode);

	/**
	 * Format a 32-bit value with leading padding and write it through the word wrapper.
	 */
	void writePaddedDecimal(uint32 value, uint16 width, uint16 padCharacter);

	/**
	 * Write a 16-bit value using the same minimum width and padding rules as a long decimal.
	 */
	void writePaddedNumber(uint16 value, uint16 width, uint16 padCharacter) {
		writePaddedDecimal(value, width, padCharacter);
	}

	/**
	 * Erase cells starting at the cursor and moving backward, preserving the cursor advance setting.
	 */
	void writeSpaces(int16 count);

	/**
	 * Write a null-terminated string with word breaks and the active window's alignment.
	 */
	void writeWrappedString(const char *text);

	/**
	 * Return the selected graphics handle without looking up its record.
	 */
	uint16 activeGraphicsWindowId() const { return _activeGraphicsWindow; }

	/**
	 * Access the selected text window's mutable cursor, font and style state.
	 */
	TextWindowRecord &activeText() { return textWindow(_activeTextWindow); }

	/**
	 * Inspect the selected text record without changing the window selection.
	 */
	const TextWindowRecord &activeText() const;

	/**
	 * Return the selected text handle without looking up its record.
	 */
	uint16 activeTextWindowId() const { return _activeTextWindow; }

	/**
	 * Return the shared cursor advance setting used after ordinary glyphs.
	 */
	uint16 cursorAdvance() const { return _cursorAdvance; }

	/**
	 * Resolve a graphics handle to its record. Misaligned or out-of-range handles are fatal.
	 */
	GraphicsWindowRecord &graphicsWindow(uint16 window);

	/**
	 * Switch the graphics handle without capturing, clearing or reprioritizing the window.
	 */
	void setActiveGraphicsWindow(uint16 window) { _activeGraphicsWindow = window; }

	/**
	 * Switch the text handle without clearing the cursor or changing activation priority.
	 */
	void setActiveTextWindow(uint16 window) { _activeTextWindow = window; }

	/**
	 * Enable automatic advance for nonzero values or leave the cursor in place for overwriting.
	 */
	void setCursorAdvance(uint16 advance) { _cursorAdvance = advance; }

	/**
	 * Resolve a text handle to its record. Misaligned or out-of-range handles are fatal.
	 */
	TextWindowRecord &textWindow(uint16 window);

private:
	/**
	 * Access the selected graphics record to update the pen or fill color.
	 */
	GraphicsWindowRecord &activeGraphics() { return graphicsWindow(_activeGraphicsWindow); }

	/**
	 * Inspect the selected graphics record for clipping and drawing flags.
	 */
	const GraphicsWindowRecord &activeGraphics() const;

	/**
	 * Change the backend color without changing the window's stored fill color.
	 */
	void callDrawColor(byte color) { _driver.setDrawColor(color); }

	/**
	 * Return whether drawing in this graphics window combines pixels by XOR.
	 */
	bool graphicsXor() const;

	GraphicsDriver &_driver;                             ///< Borrowed drawing backend for both window stacks.
	GraphicsWindowRecord _graphicsWindows[kWindowCount]; ///< Graphics window slots, including inactive entries.
	TextWindowRecord _textWindows[kWindowCount];         ///< Text window slots with independent cursor and font state.
	const byte *_cachedFiles[kCachedFileCount];          ///< Borrowed resource pointers available to the font selector.
	uint16 _activeGraphicsWindow = 0;                    ///< Slot used for pixel drawing and clipping.
	uint16 _activeTextWindow = 0;                        ///< Slot receiving character output.
	uint16 _cursorAdvance = 1;                           ///< Nonzero to advance after writing a glyph; cleared during overwrites.
	int16 _screenWidth = 320;                            ///< Horizontal display extent in pixels.
	int16 _screenHeight = 200;                           ///< Vertical display extent in pixels.
};

} // namespace Gfx
} // namespace MM2
} // namespace MM

#endif
