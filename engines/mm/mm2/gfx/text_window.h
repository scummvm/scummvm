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

	void setCursor(byte newColumn, byte newRow);

	bool writeCharacter(byte character, TextWindowServices &services);

	bool eraseCharacters(uint16 count, TextWindowServices &services);
};

class WrappedTextServices {
public:
	virtual ~WrappedTextServices() {}

	virtual byte cursorColumn() const = 0;

	virtual byte cursorRow() const = 0;

	virtual bool setCursor(byte column, byte row) = 0;

	virtual bool writeCharacter(byte character) = 0;
};

bool scrollTextWindow(byte *pixels, uint pitch, uint width, uint height,
		byte left, byte top, byte right, byte bottom, byte background);

bool writeWrappedText(const char *text, uint size, byte columnDelta, byte alignment,
		WrappedTextServices &services);

} // namespace Gfx
} // namespace MM2
} // namespace MM

#endif
