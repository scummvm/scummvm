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

#include "common/textconsole.h"
#include "common/util.h"
#include "mm/mm2/gfx/windows.h"

namespace MM {
namespace MM2 {
namespace Gfx {

void Windows::reset() {
	memset(_graphicsWindows, 0, sizeof(_graphicsWindows));
	memset(_textWindows, 0, sizeof(_textWindows));
	for (int i = 0; i < kCachedFileCount; ++i)
		_cachedFiles[i] = nullptr;
	_activeGraphicsWindow = 0;
	_activeTextWindow = 0;
	_cursorAdvance = 1;
}

void Windows::setCachedFile(int16 index, const byte *data) {
	if (index >= 0 && index < kCachedFileCount)
		_cachedFiles[index] = data;
}

GraphicsWindowRecord &Windows::graphicsWindow(uint16 window) {
	const uint index = uint16(window - kGraphicsWindowBase) / kWindowRecordSize;
	if (window < kGraphicsWindowBase || index >= kWindowCount ||
			uint16(window - kGraphicsWindowBase) % kWindowRecordSize)
		error("MM2: Invalid graphics window %04x", window);
	return _graphicsWindows[index];
}

TextWindowRecord &Windows::textWindow(uint16 window) {
	const uint index = uint16(window - kTextWindowBase) / kWindowRecordSize;
	if (window < kTextWindowBase || index >= kWindowCount ||
			uint16(window - kTextWindowBase) % kWindowRecordSize)
		error("MM2: Invalid text window %04x", window);
	return _textWindows[index];
}

const TextWindowRecord &Windows::activeText() const {
	return const_cast<Windows *>(this)->textWindow(_activeTextWindow);
}

const GraphicsWindowRecord &Windows::activeGraphics() const {
	return const_cast<Windows *>(this)->graphicsWindow(_activeGraphicsWindow);
}

bool Windows::graphicsXor() const {
	return activeGraphics().xorRequested != 0;
}

void Windows::clampPixelToScreen(int16 &x, int16 &y) const {
	if (x < 0)
		x = 0;
	else if (_screenWidth <= x)
		x = _screenWidth - 1;
	if (y < 0)
		y = 0;
	else if (_screenHeight <= y)
		y = _screenHeight - 1;
}

void Windows::normalizePixelRectangle(int16 &left, int16 &top, int16 &right, int16 &bottom) const {
	clampPixelToScreen(left, top);
	clampPixelToScreen(right, bottom);
	if (right < left)
		SWAP(left, right);
	if (bottom < top)
		SWAP(top, bottom);
}

uint16 Windows::createGraphicsWindow(int16 left, int16 top, int16 right, int16 bottom) {
	int index = 0;
	while (index < kWindowCount && _graphicsWindows[index].activationPriority)
		++index;
	if (index == kWindowCount)
		return 0;
	normalizePixelRectangle(left, top, right, bottom);
	GraphicsWindowRecord &window = _graphicsWindows[index];
	window.left = left;
	window.top = top;
	window.right = right;
	window.bottom = bottom;
	window.penX = window.penY = 0;
	window.capture = 0;
	window.restoreMode = 0;
	window.xorRequested = 0;
	window.fillColor = 0;
	window.activationPriority = 0x80;
	return kGraphicsWindowBase + index * kWindowRecordSize;
}

void Windows::clampTextCellToScreen(byte &column, byte &row) const {
	const uint columns = uint16(_screenWidth / 8);
	if ((columns & 0xff) - 1 < uint(column))
		column = byte(columns - 1);
	const uint rows = uint16(_screenHeight / 8);
	if ((rows & 0xff) - 1 < uint(row))
		row = byte(rows - 1);
}

void Windows::normalizeTextRectangle(byte &left, byte &top, byte &right, byte &bottom) const {
	clampTextCellToScreen(left, top);
	clampTextCellToScreen(right, bottom);
	if (right < left)
		SWAP(left, right);
	if (bottom < top)
		SWAP(top, bottom);
}

uint16 Windows::createTextWindow(byte left, byte top, byte right, byte bottom) {
	int index = 0;
	while (index < kWindowCount && _textWindows[index].activationPriority)
		++index;
	if (index == kWindowCount)
		return 0;
	normalizeTextRectangle(left, top, right, bottom);
	TextWindowRecord &window = _textWindows[index];
	window.left = left;
	window.top = top;
	window.right = right;
	window.bottom = bottom;
	window.cursorColumn = window.cursorRow = 0;
	window.foreground = 0x0f;
	window.background = 0;
	window.restoreMode = 0;
	window.xorRequested = 0;
	window.flags = 0;
	window.activationPriority = 0x80;
	window.capture = 0;
	window.font = nullptr;
	return kTextWindowBase + index * kWindowRecordSize;
}

void Windows::setActiveWindowDrawColor(byte color) {
	activeGraphics().fillColor = color;
	callDrawColor(color);
}

void Windows::clampPointToWindow(int16 &x, int16 &y) const {
	const GraphicsWindowRecord &window = activeGraphics();
	x += window.left;
	y += window.top;
	if (x < window.left)
		x = window.left;
	else if (window.right < x)
		x = window.right;
	if (y < window.top)
		y = window.top;
	else if (window.bottom < y)
		y = window.bottom;
}

void Windows::fillWindowRectangle(int16 left, int16 top, int16 right, int16 bottom) {
	clampPointToWindow(left, top);
	clampPointToWindow(right, bottom);
	normalizePixelRectangle(left, top, right, bottom);
	const bool xorMode = graphicsXor();
	for (int16 scanline = top; scanline <= bottom; ++scanline)
		_driver.drawHorizontalLine(left, scanline, right, xorMode);
}

void Windows::scrollActiveTextWindow() {
	const TextWindowRecord &window = activeText();
	const int16 left = window.left * 8;
	const int16 right = window.right * 8 + 7;
	const int16 bottom = window.bottom * 8 + 7;
	_driver.scrollRectangle(left, window.top * 8, right, bottom, -8);
	callDrawColor(window.background);
	const bool xorMode = graphicsXor();
	for (int16 scanline = 0; scanline < 8; ++scanline)
		_driver.drawHorizontalLine(left, bottom - scanline, right, xorMode);
	if (_activeGraphicsWindow)
		callDrawColor(activeGraphics().fillColor);
}

void Windows::writeCharacter(uint16 characterCode) {
	TextWindowRecord &window = activeText();
	if (characterCode == 0x100) {
		callDrawColor(window.background);
		fillWindowRectangle(window.left * 8, window.top * 8, window.right * 8 + 7, window.bottom * 8 + 7);
		window.cursorColumn = 0;
		window.cursorRow = 0;
		if (_activeGraphicsWindow)
			callDrawColor(activeGraphics().fillColor);
	} else {
		if (characterCode == 13 || characterCode == 10) {
			window.cursorColumn = 0;
			if (characterCode == 10)
				++window.cursorRow;
		} else {
			_driver.drawGlyph(byte(characterCode), window.flags, byte(window.cursorColumn + window.left),
				byte(window.cursorRow + window.top), window.foreground, window.background, window.font,
				window.xorRequested != 0);
			if (_cursorAdvance && uint(++window.cursorColumn) > uint(window.right) - uint(window.left)) {
				window.cursorColumn = 0;
				++window.cursorRow;
			}
		}
	}
	if (uint(window.bottom) - uint(window.top) < uint(window.cursorRow)) {
		scrollActiveTextWindow();
		--window.cursorRow;
	}
}

uint16 Windows::getGraphicsWindowCapture(uint16 window) {
	const GraphicsWindowRecord &record = graphicsWindow(window);
	return _driver.captureRectangle(record.left, record.top, record.right, record.bottom);
}

void Windows::restoreGraphicsCapture(uint16 window) {
	_driver.restoreRectangle(graphicsWindow(window).capture);
}

uint16 Windows::getTextWindowCapture(uint16 window) {
	const TextWindowRecord &record = textWindow(window);
	return _driver.captureRectangle(record.left * 8, record.top * 8, record.right * 8 + 7,
		record.bottom * 8 + 7);
}

void Windows::restoreTextWindowCapture(uint16 window) {
	_driver.restoreRectangle(textWindow(window).capture);
}

void Windows::activateGraphicsWindow(uint16 window) {
	_activeGraphicsWindow = window;
	GraphicsWindowRecord &record = graphicsWindow(window);
	if ((record.restoreMode & 0x7f) == 1)
		record.capture = getGraphicsWindowCapture(window);
	byte priority = 1;
	for (int i = 0; i < kWindowCount; ++i)
		if (_graphicsWindows[i].activationPriority)
			++priority;
	record.activationPriority = priority;
	if (record.restoreMode < 0x80) {
		callDrawColor(record.fillColor);
		fillWindowRectangle(0, 0, 1000, 1000);
	}
}

void Windows::deactivateGraphicsWindow(uint16 window) {
	GraphicsWindowRecord &record = graphicsWindow(window);
	if ((record.restoreMode & 0x7f) == 1)
		_driver.restoreRectangle(record.capture);
	record.activationPriority = 0;
	int selected = 0;
	byte highest = 0;
	for (int i = 0; i < kWindowCount; ++i) {
		if (highest < _graphicsWindows[i].activationPriority) {
			highest = _graphicsWindows[i].activationPriority;
			selected = i;
		}
	}
	_activeGraphicsWindow = kGraphicsWindowBase + selected * kWindowRecordSize;
}

void Windows::activateTextWindow(uint16 window) {
	_activeTextWindow = window;
	TextWindowRecord &record = textWindow(window);
	if ((record.restoreMode & 0x7f) == 1)
		record.capture = getTextWindowCapture(window);
	byte priority = 1;
	for (int i = 0; i < kWindowCount; ++i)
		if (_textWindows[i].activationPriority)
			++priority;
	record.activationPriority = priority;
	if (record.restoreMode < 0x80)
		writeCharacter(0x100);
}

void Windows::deactivateTextWindow(uint16 window) {
	TextWindowRecord &record = textWindow(window);
	if ((record.restoreMode & 0x7f) == 1)
		_driver.restoreRectangle(record.capture);
	record.activationPriority = 0;
	int selected = 0;
	byte highest = 0;
	for (int i = 0; i < kWindowCount; ++i) {
		if (highest < _textWindows[i].activationPriority) {
			highest = _textWindows[i].activationPriority;
			selected = i;
		}
	}
	_activeTextWindow = kTextWindowBase + selected * kWindowRecordSize;
}

void Windows::setPenPosition(int16 x, int16 y) {
	activeGraphics().penX = x;
	activeGraphics().penY = y;
}

void Windows::drawPoint(int16 x, int16 y) {
	setPenPosition(x, y);
	clampPointToWindow(x, y);
	_driver.drawPoint(x, y, graphicsXor());
}

void Windows::drawHorizontalLine(int16 startX, int16 y, int16 endX) {
	int16 endY = y;
	setPenPosition(endX, y);
	clampPointToWindow(startX, y);
	clampPointToWindow(endX, endY);
	normalizePixelRectangle(startX, y, endX, endY);
	_driver.drawHorizontalLine(startX, y, endX, graphicsXor());
}

void Windows::drawVerticalLine(int16 x, int16 startY, int16 endY) {
	int16 endX = x;
	setPenPosition(x, endY);
	clampPointToWindow(x, startY);
	clampPointToWindow(endX, endY);
	normalizePixelRectangle(x, startY, endX, endY);
	_driver.drawVerticalLine(x, startY, endY, graphicsXor());
}

void Windows::scrollWindowVertically(int16 left, int16 top, int16 right, int16 bottom, int16 displacement) {
	if (!displacement)
		return;
	clampPointToWindow(left, top);
	clampPointToWindow(right, bottom);
	normalizePixelRectangle(left, top, right, bottom);
	_driver.scrollRectangle(left, top, right, bottom, displacement);
	if (displacement < 1)
		fillWindowRectangle(left, int16(bottom + displacement + 1), right, bottom);
	else
		fillWindowRectangle(left, top, right, int16(top + displacement - 1));
}

void Windows::scrollWindowNegated(int16 left, int16 top, int16 right, int16 bottom, int16 displacement) {
	scrollWindowVertically(left, top, right, bottom, int16(-uint16(displacement)));
}

void Windows::setTextWindowCachedFile(int16 index) {
	if (index < kCachedFileCount && index >= 0 && _cachedFiles[index])
		activeText().font = _cachedFiles[index];
}

void Windows::setTextColor(byte color) {
	activeText().foreground = color;
}

void Windows::setTextBackground(byte color) {
	activeText().background = color;
}

void Windows::setTextUnderline(uint16 enabled) {
	if (!enabled)
		activeText().flags = 0;
	else
		activeText().flags |= kTextUnderline;
}

void Windows::setTextHighlight(int16 enabled) {
	if (!enabled)
		activeText().flags = 0;
	else
		activeText().flags |= kTextInverse;
}

void Windows::setTextAlignment(int16 alignment) {
	if (alignment < 3) {
		activeText().flags &= 0xfd;
		activeText().flags |= byte(alignment);
	}
}

void Windows::setTextCursor(byte column, byte row) {
	clampTextCellToScreen(column, row);
	activeText().cursorColumn = column;
	activeText().cursorRow = row;
}

void Windows::writeSpaces(int16 count) {
	const uint16 savedAdvance = _cursorAdvance;
	TextWindowRecord &window = activeText();
	_cursorAdvance = 0;
	for (; count > 0; --count) {
		writeCharacter(' ');
		if (!window.cursorColumn) {
			if (window.cursorRow) {
				window.cursorColumn = window.bottom - window.top;
				--window.cursorRow;
			}
		} else {
			--window.cursorColumn;
		}
	}
	_cursorAdvance = savedAdvance;
}

void Windows::writeWrappedString(const char *text) {
	if (!*text)
		return;
	const uint alignment = activeText().flags & kTextAlignmentMask;
	const int columnDelta = int(activeText().right) - int(activeText().left);
	int source = 0;
	bool reachedTerminator = false, pendingLineBreak = false;
	byte line[40];
	do {
		if (pendingLineBreak)
			writeCharacter(10);
		int outputStart = 0;
		bool skipLeadingSpaces = false;
		pendingLineBreak = false;
		const int remaining = columnDelta - int(textCursorX());
		int scan = source, buffered = 0;
		while (text[scan] != '\n' && text[scan] != '\r' && text[scan] && buffered <= remaining)
			line[buffered++] = byte(text[scan++]);
		source = scan;
		int last = buffered;
		if (!buffered) {
			if (!text[scan])
				reachedTerminator = true;
			else
				writeCharacter(byte(text[source++]));
			continue;
		}
		if (remaining < buffered) {
			while (text[source] != ' ' && last && text[source] != '\n' && text[source] &&
					text[source] != '\r') {
				--source;
				--last;
			}
			if (!last) {
				last = buffered;
				source = scan;
				if (activeText().cursorColumn) {
					writeCharacter(10);
					skipLeadingSpaces = true;
				}
			} else {
				int limit;
				do {
					do {
						limit = last;
						--last;
					} while (line[limit - 1] == ' ');
				} while (line[limit - 1] == '\r' || line[limit - 1] == '\n');
				if (text[source])
					++source;
				if (last < remaining)
					pendingLineBreak = true;
			}
			if (remaining < last)
				--last;
		} else {
			--last;
		}
		if (alignment == 2) {
			if (columnDelta < last)
				writeCharacter(10);
			setTextCursor(byte(byte(remaining) - byte(last)) >> 1, byte(textCursorY()));
		}
		if (skipLeadingSpaces) {
			while (line[outputStart] == ' ')
				++outputStart;
		}
		if (alignment == 1) {
			if (columnDelta < last)
				writeCharacter(10);
			setTextCursor(byte(byte(remaining) - byte(last)), byte(textCursorY()));
		}
		for (int i = outputStart; i <= last; ++i)
			writeCharacter(line[i]);
	} while (!reachedTerminator);
}

void Windows::writePaddedDecimal(uint32 value, uint16 width, uint16 padCharacter) {
	static const uint32 kThresholds[] = {
		10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000, 0x540be400
	};
	static const uint32 kDivisors[] = {
		1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000, 0x540be400
	};
	int16 minimumWidth = int16(width);
	if (minimumWidth > 24)
		minimumWidth = 24;
	int digits = 1;
	for (uint32 threshold : kThresholds)
		if (threshold <= value)
			++digits;
	char buffer[25];
	int index = minimumWidth - digits;
	if (index < 1)
		index = 0;
	for (int i = 0; i < index; ++i)
		buffer[i] = char(padCharacter);
	do {
		const uint32 divisor = kDivisors[digits - 1];
		const uint32 quotient = value / divisor;
		buffer[index++] = char(byte(quotient) + '0');
		value -= divisor * quotient;
	} while (--digits);
	buffer[index] = 0;
	writeWrappedString(buffer);
}

void Windows::drawHorizontalBorder(byte left, byte right, byte row) {
	setTextCursor(left, row);
	writeCharacter(6);
	if (byte(left + 1) < right) {
		for (int remaining = int8(right - (left + 1)); remaining; --remaining)
			writeCharacter(5);
	}
	writeCharacter(7);
}

void Windows::drawVerticalBorder(byte top, byte bottom, byte column) {
	setTextCursor(column, top);
	writeCharacter(9);
	while (++top < bottom) {
		setTextCursor(column, top);
		writeCharacter(0x0b);
	}
	setTextCursor(column, bottom);
	writeCharacter(8);
}

void Windows::drawBorderWithChars(byte topLeft, byte topRight, byte bottomLeft, byte bottomRight,
		byte topFill, byte bottomFill, byte leftFill, byte rightFill) {
	const TextWindowRecord &window = activeText();
	const byte column = window.right - window.left;
	const byte rows = window.bottom - window.top;
	setTextCursor(0, 0);
	writeCharacter(topLeft);
	if (1 < column) {
		for (int remaining = int8(column - 1); remaining; --remaining)
			writeCharacter(topFill);
	}
	writeCharacter(topRight);
	for (byte row = 1; row < rows; ++row) {
		setTextCursor(0, row);
		writeCharacter(leftFill);
		setTextCursor(column, row);
		writeCharacter(rightFill);
	}
	writeCharacter(bottomLeft);
	if (1 < column) {
		for (int remaining = int8(column - 1); remaining; --remaining)
			writeCharacter(bottomFill);
	}
	const uint16 savedAdvance = _cursorAdvance;
	_cursorAdvance = 0;
	writeCharacter(bottomRight);
	_cursorAdvance = savedAdvance;
}

void Windows::clearTextCells(byte left, byte top, byte right, byte bottom, uint16 baseGraphicsWindow) {
	const uint16 savedWindow = _activeGraphicsWindow;
	const byte savedColor = activeGraphics().fillColor;
	_activeGraphicsWindow = baseGraphicsWindow;
	const TextWindowRecord &window = activeText();
	callDrawColor(window.background);
	fillWindowRectangle((left + window.left) * 8, (top + window.top) * 8,
		(right + window.left) * 8 + 7, (bottom + window.top) * 8 + 7);
	activeGraphics().fillColor = savedColor;
	_activeGraphicsWindow = savedWindow;
	callDrawColor(savedColor);
}

} // namespace Gfx
} // namespace MM2
} // namespace MM
