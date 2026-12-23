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

#include "common/util.h"
#include "mm/mm2/gfx/text_window.h"

namespace MM {
namespace MM2 {
namespace Gfx {

void TextWindowState::setCursor(byte newColumn, byte newRow) {
	column = MIN<byte>(newColumn, 39);
	row = MIN<byte>(newRow, 24);
}

bool TextWindowState::writeCharacter(byte character, TextWindowServices &services) {
	if (character == 10 || character == 13) {
		column = 0;
		if (character == 10)
			++row;
	} else {
		if (!services.drawCharacter(column, row, character))
			return false;
		if (advance && ++column > right - left) {
			column = 0;
			++row;
		}
	}
	if (row > bottom - top) {
		if (!services.scrollWindow())
			return false;
		--row;
	}
	return true;
}

bool TextWindowState::eraseCharacters(uint16 count, TextWindowServices &services) {
	const bool savedAdvance = advance;
	advance = false;
	while (count--) {
		if (!writeCharacter(' ', services)) {
			advance = savedAdvance;
			return false;
		}
		if (column)
			--column;
		else if (row) {
			column = bottom - top;
			--row;
		}
	}
	advance = savedAdvance;
	return true;
}

bool scrollTextWindow(byte *pixels, uint pitch, uint width, uint height,
		byte left, byte top, byte right, byte bottom, byte background) {
	if (!pixels || right < left || bottom < top || pitch < width)
		return false;
	const uint x = (uint)left * 8, y = (uint)top * 8;
	const uint windowWidth = (uint)(right - left + 1) * 8;
	const uint windowHeight = (uint)(bottom - top + 1) * 8;
	if (x + windowWidth > width || y + windowHeight > height)
		return false;
	for (uint row = 0; row + 8 < windowHeight; ++row) {
		byte *destination = pixels + (y + row) * pitch + x;
		const byte *source = pixels + (y + row + 8) * pitch + x;
		for (uint column = 0; column < windowWidth; ++column)
			destination[column] = source[column];
	}
	for (uint row = windowHeight - 8; row < windowHeight; ++row) {
		byte *destination = pixels + (y + row) * pitch + x;
		for (uint column = 0; column < windowWidth; ++column)
			destination[column] = background;
	}
	return true;
}

bool writeWrappedText(const char *text, uint size, byte columnDelta, byte alignment,
		WrappedTextServices &services) {
	if (!text || !size || columnDelta >= 40)
		return false;
	uint source = 0;
	bool pendingLineBreak = false;
	while (source < size && text[source]) {
		if (pendingLineBreak && !services.writeCharacter(10))
			return false;
		pendingLineBreak = false;
		const int remaining = (int)columnDelta - services.cursorColumn();
		if (remaining < 0)
			return false;
		char line[40];
		int buffered = 0;
		uint scan = source;
		while (scan < size && text[scan] && text[scan] != '\n' && text[scan] != '\r' && buffered <= remaining) {
			line[buffered++] = text[scan++];
		}
		if (scan >= size)
			return false;
		source = scan;
		int last = buffered;
		if (!buffered) {
			if (!text[source])
				break;
			if (!services.writeCharacter((byte)text[source++]))
				return false;
			continue;
		}
		bool skipLeadingSpaces = false;
		if (remaining < buffered) {
			while (last && text[source] != ' ' && text[source] != '\n' && text[source] != '\r' && text[source]) {
				--source;
				--last;
			}
			if (!last) {
				last = buffered;
				source = scan;
				if (services.cursorColumn()) {
					if (!services.writeCharacter(10))
						return false;
					skipLeadingSpaces = true;
				}
			} else {
				do {
					do {
						if (last <= 0)
							return false;
						--last;
					} while (line[last] == ' ');
				} while (line[last] == '\r' || line[last] == '\n');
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
		if (alignment == 2 || alignment == 1) {
			if (columnDelta < last && !services.writeCharacter(10))
				return false;
			const byte offset = (byte)(remaining - last);
			if (!services.setCursor(alignment == 2 ? offset >> 1 : offset, services.cursorRow()))
				return false;
		}
		int first = 0;
		if (skipLeadingSpaces) {
			while (first <= last && line[first] == ' ')
				++first;
		}
		for (int i = first; i <= last; ++i) {
			if (!services.writeCharacter((byte)line[i]))
				return false;
		}
	}
	return source < size;
}

} // namespace Gfx
} // namespace MM2
} // namespace MM
