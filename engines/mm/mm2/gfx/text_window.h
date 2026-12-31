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

#ifndef MM_MM2_GFX_TEXT_WINDOW_H
#define MM_MM2_GFX_TEXT_WINDOW_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Gfx {

/**
 * Supplies character drawing and scrolling to a text window.
 */
class TextWindowServices {
public:
	/**
	 * Permit destruction through the text window rendering interface.
	 */
	virtual ~TextWindowServices() {}

	/**
	 * Render a glyph at window-relative cell coordinates and report drawing success.
	 */
	virtual bool drawCharacter(byte column, byte row, byte character) = 0;

	/**
	 * Make space for a new bottom row, returning false if the window cannot scroll.
	 */
	virtual bool scrollWindow() = 0;
};

/**
 * Cursor and inclusive cell bounds used by the text writer.
 */
struct TextWindowState {
	byte left;    ///< First screen column.
	byte top;     ///< First screen row.
	byte right;   ///< Last screen column.
	byte bottom;  ///< Last screen row.
	byte column;  ///< Cursor column relative to the left edge.
	byte row;     ///< Cursor row relative to the top edge.
	bool advance; ///< Move the cursor after writing; disabled temporarily when erasing.

	/**
	 * Position the cursor relative to the window origin.
	 */
	void setCursor(byte newColumn, byte newRow);

	/**
	 * Write one glyph and handle wrapping and scrolling. Return false if the display operation fails.
	 */
	bool writeCharacter(byte character, TextWindowServices &services);

	/**
	 * Overwrite count cells with spaces while moving backwards, preserving the advance setting.
	 */
	bool eraseCharacters(uint16 count, TextWindowServices &services);
};

/**
 * Supplies cursor and output operations to the word wrapping routines.
 */
class WrappedTextServices {
public:
	/**
	 * Permit destruction through the wrapped output interface.
	 */
	virtual ~WrappedTextServices() {}

	/**
	 * Return the column from which the wrapper computes the remaining line width.
	 */
	virtual byte cursorColumn() const = 0;

	/**
	 * Return the row on which to position an aligned text fragment.
	 */
	virtual byte cursorRow() const = 0;

	/**
	 * Position the next fragment at a relative text cell and report whether it succeeded.
	 */
	virtual bool setCursor(byte column, byte row) = 0;

	/**
	 * Emit a glyph or line control and report whether the cursor and display were updated successfully.
	 */
	virtual bool writeCharacter(byte character) = 0;
};

/**
 * Scroll inclusive cell bounds up one row in an indexed pixel buffer and fill the last row.
 * Reject invalid pitch or out-of-bounds cells.
 */
bool scrollTextWindow(byte *pixels, uint pitch, uint width, uint height,
		byte left, byte top, byte right, byte bottom, byte background);

/**
 * Wrap text within size bytes using the last relative column and alignment (0 left, 1 right, 2
 * centered). Return false for invalid bounds, missing termination or output failure.
 */
bool writeWrappedText(const char *text, uint size, byte columnDelta, byte alignment,
		WrappedTextServices &services);

} // namespace Gfx
} // namespace MM2
} // namespace MM

#endif
