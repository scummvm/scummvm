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
 */

#ifndef MM_MM2_FORMATS_TEXT_WINDOW_H
#define MM_MM2_FORMATS_TEXT_WINDOW_H

#include "common/scummsys.h"
#include "common/util.h"

namespace MM {
namespace MM2 {
namespace Formats {

class TextWindowServices {
public:
	virtual ~TextWindowServices() {}
	virtual bool drawCharacter(byte column, byte row, byte character) = 0;
	virtual bool scrollWindow() = 0;
};

struct TextWindowState {
	byte left, top, right, bottom;
	byte column, row;
	bool advance;

	void setCursor(byte newColumn, byte newRow) {
		column = MIN<byte>(newColumn, 39);
		row = MIN<byte>(newRow, 24);
	}

	bool writeCharacter(byte character, TextWindowServices &services) {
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

	bool eraseCharacters(uint16 count, TextWindowServices &services) {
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
};

} // namespace Formats
} // namespace MM2
} // namespace MM

#endif
