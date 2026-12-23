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

class GraphicsDriver {
public:
	virtual ~GraphicsDriver() {}

	virtual uint16 captureRectangle(int16 left, int16 top, int16 right, int16 bottom) = 0;

	virtual void drawGlyph(byte glyph, byte style, byte column, byte row, byte foreground,
		byte background, const byte *font, bool xorMode) = 0;

	virtual void drawHorizontalLine(int16 left, int16 y, int16 right, bool xorMode) = 0;

	virtual void drawPoint(int16 x, int16 y, bool xorMode) = 0;

	virtual void drawVerticalLine(int16 x, int16 top, int16 bottom, bool xorMode) = 0;

	virtual void restoreRectangle(uint16 capture) = 0;

	virtual void scrollRectangle(int16 left, int16 top, int16 right, int16 bottom,
		int16 displacement) = 0;

	virtual void setDrawColor(byte color) = 0;
};

struct GraphicsWindowRecord {
	int16 left, top, right, bottom;
	int16 penX, penY;
	uint16 capture;
	byte restoreMode;
	byte xorRequested;
	byte fillColor;
	byte activationPriority;
};

struct TextWindowRecord {
	byte left, top, right, bottom;
	byte cursorColumn, cursorRow;
	byte foreground, background;
	byte restoreMode;
	byte xorRequested;
	byte flags;
	byte activationPriority;
	const byte *font;
	uint16 capture;
};

enum {
	kWindowCount = 3,
	kWindowRecordSize = 20,
	kGraphicsWindowBase = 0x9ff6,
	kTextWindowBase = 0xa032,
	kCachedFileCount = 2
};

enum TextWindowFlags {
	kTextAlignmentMask = 0x03,
	kTextUnderline = 0x04,
	kTextInverse = 0x08
};

class Windows {
public:
	explicit Windows(GraphicsDriver &driver) : _driver(driver) { reset(); }

	void reset();

	void setCachedFile(int16 index, const byte *data);

	void setScreenSize(int16 width, int16 height);

	void activateGraphicsWindow(uint16 window);

	void activateTextWindow(uint16 window);

	void clampPixelToScreen(int16 &x, int16 &y) const;

	void clampPointToWindow(int16 &x, int16 &y) const;

	void clampTextCellToScreen(byte &column, byte &row) const;

	void clearTextCells(byte left, byte top, byte right, byte bottom, uint16 baseGraphicsWindow);

	uint16 createGraphicsWindow(int16 left, int16 top, int16 right, int16 bottom);

	uint16 createTextWindow(byte left, byte top, byte right, byte bottom);

	void deactivateGraphicsWindow(uint16 window);

	void deactivateTextWindow(uint16 window);

	void drawBorderWithChars(byte topLeft, byte topRight, byte bottomLeft, byte bottomRight,
		byte topFill, byte bottomFill, byte leftFill, byte rightFill);

	void drawCharacterFrame();

	void drawHorizontalBorder(byte left, byte right, byte row);

	void drawHorizontalLine(int16 startX, int16 y, int16 endX);

	void drawPoint(int16 x, int16 y);

	void drawStandardDialogBorder();

	void drawVerticalBorder(byte top, byte bottom, byte column);

	void drawVerticalLine(int16 x, int16 startY, int16 endY);

	void fillWindowRectangle(int16 left, int16 top, int16 right, int16 bottom);

	uint16 getGraphicsWindowCapture(uint16 window);

	uint16 getTextWindowCapture(uint16 window);

	void normalizePixelRectangle(int16 &left, int16 &top, int16 &right, int16 &bottom) const;

	void normalizeTextRectangle(byte &left, byte &top, byte &right, byte &bottom) const;

	void restoreGraphicsCapture(uint16 window);

	void restoreTextWindowCapture(uint16 window);

	void scrollActiveTextWindow();

	void scrollWindowNegated(int16 left, int16 top, int16 right, int16 bottom, int16 displacement);

	void scrollWindowVertically(int16 left, int16 top, int16 right, int16 bottom, int16 displacement);

	void setActiveWindowDrawColor(byte color);

	void setPenPosition(int16 x, int16 y);

	void setTextAlignment(int16 alignment);

	void setTextBackground(byte color);

	void setTextColor(byte color);

	void setTextCursor(byte column, byte row);

	void setTextHighlight(int16 enabled);

	void setTextUnderline(uint16 enabled);

	void setTextWindowCachedFile(int16 index);

	byte textCursorX() const { return activeText().cursorColumn; }

	byte textCursorY() const { return activeText().cursorRow; }

	void writeCharacter(uint16 characterCode);

	void writePaddedDecimal(uint32 value, uint16 width, uint16 padCharacter);

	void writePaddedNumber(uint16 value, uint16 width, uint16 padCharacter) {
		writePaddedDecimal(value, width, padCharacter);
	}

	void writeSpaces(int16 count);

	void writeWrappedString(const char *text);

	uint16 activeGraphicsWindowId() const { return _activeGraphicsWindow; }

	TextWindowRecord &activeText() { return textWindow(_activeTextWindow); }

	const TextWindowRecord &activeText() const;

	uint16 activeTextWindowId() const { return _activeTextWindow; }

	uint16 cursorAdvance() const { return _cursorAdvance; }

	GraphicsWindowRecord &graphicsWindow(uint16 window);

	void setActiveGraphicsWindow(uint16 window) { _activeGraphicsWindow = window; }

	void setActiveTextWindow(uint16 window) { _activeTextWindow = window; }

	void setCursorAdvance(uint16 advance) { _cursorAdvance = advance; }

	TextWindowRecord &textWindow(uint16 window);

private:
	GraphicsWindowRecord &activeGraphics() { return graphicsWindow(_activeGraphicsWindow); }

	const GraphicsWindowRecord &activeGraphics() const;

	void callDrawColor(byte color) { _driver.setDrawColor(color); }

	bool graphicsXor() const;

	GraphicsDriver &_driver;
	GraphicsWindowRecord _graphicsWindows[kWindowCount];
	TextWindowRecord _textWindows[kWindowCount];
	const byte *_cachedFiles[kCachedFileCount];
	uint16 _activeGraphicsWindow = 0;
	uint16 _activeTextWindow = 0;
	uint16 _cursorAdvance = 1;
	int16 _screenWidth = 320;
	int16 _screenHeight = 200;
};

} // namespace Gfx
} // namespace MM2
} // namespace MM

#endif
