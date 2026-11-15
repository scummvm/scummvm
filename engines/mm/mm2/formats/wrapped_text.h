/* ScummVM - Graphic Adventure Engine
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#ifndef MM_MM2_FORMATS_WRAPPED_TEXT_H
#define MM_MM2_FORMATS_WRAPPED_TEXT_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Formats {

class WrappedTextServices {
public:
	virtual ~WrappedTextServices() {}
	virtual byte cursorColumn() const = 0;
	virtual byte cursorRow() const = 0;
	virtual bool setCursor(byte column, byte row) = 0;
	virtual bool writeCharacter(byte character) = 0;
};

inline bool scrollTextWindow(byte *pixels, uint pitch, uint width, uint height,
		byte left, byte top, byte right, byte bottom, byte background) {
	if (!pixels || right < left || bottom < top || pitch < width)
		return false;
	const uint x = uint(left) * 8, y = uint(top) * 8;
	const uint windowWidth = uint(right - left + 1) * 8;
	const uint windowHeight = uint(bottom - top + 1) * 8;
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

inline bool writeWrappedText(const char *text, uint size, byte columnDelta, byte alignment,
		WrappedTextServices &services) {
	if (!text || !size || columnDelta >= 40)
		return false;
	uint source = 0;
	bool pendingLineBreak = false;
	while (source < size && text[source]) {
		if (pendingLineBreak && !services.writeCharacter(10))
			return false;
		pendingLineBreak = false;
		const int remaining = int(columnDelta) - services.cursorColumn();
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
			if (!services.writeCharacter(byte(text[source++])))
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
			const byte offset = byte(remaining - last);
			if (!services.setCursor(alignment == 2 ? offset >> 1 : offset, services.cursorRow()))
				return false;
		}
		int first = 0;
		if (skipLeadingSpaces) {
			while (first <= last && line[first] == ' ')
				++first;
		}
		for (int i = first; i <= last; ++i) {
			if (!services.writeCharacter(byte(line[i])))
				return false;
		}
	}
	return source < size;
}

} // namespace Formats
} // namespace MM2
} // namespace MM

#endif
