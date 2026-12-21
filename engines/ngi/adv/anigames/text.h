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



#ifndef NGI_ANIGAMES_TEXT_H
#define NGI_ANIGAMES_TEXT_H

#include "common/array.h"
#include "common/rect.h"
#include "common/str.h"

#include "ngi/ngi32.h"

namespace NGI {

namespace AniGames {

class Core;

/** The font object of the client (0x2C bytes): the info of the EFT file and the drawing state */
struct TextFont {
	/** The info is read from the file (ngiGetFntInfo), the server keeps the file */
	explicit TextFont(const byte *file);

	int height() const { return _info._height; }

	FontInfo _info;
	/** +32: two lines under the text */
	bool _underline = false;
	/** +36: the text starts at the left of the box, it is centred otherwise */
	bool _leftAlign = true;
	/** +40: the colour of the underline, 0x00RRGGBB */
	uint32 _underlineColor = 0;
};

/** Where Text_drawBox puts the text of a box and its underline */
struct TextPlace {
	int _x;
	int _y;
	int _underlineX1;
	int _underlineX2;
	int _underlineY;
};

/** One line of Text_drawLines: the index of the text and its box */
struct LineSlot {
	uint _line;
	Common::Rect _box;
};

/** Text_wrap (100221C0): the words go into lines that fit the width; the result is the list size */
uint wrapText(const TextFont &font, const char *text, int maxWidth, Common::Array<Common::String> &lines);

/** The place of Text_drawBox (10022490) */
TextPlace placeTextBox(const TextFont &font, const Common::Rect &box, const char *text);

/** Text_drawBox (10022490): the text in the box, centred vertically */
void drawTextBox(Core *core, const TextFont &font, const Common::Rect &box, const char *text);

/** The lines Text_drawLines (100225A0) draws; the result is its return value */
uint placeTextLines(const TextFont &font, uint lineCount, const Common::Rect &box, uint start, int gap, Common::Array<LineSlot> &slots);

/** Text_drawLines (100225A0): the lines one under the other; 0 when all are drawn, else the next */
uint drawTextLines(Core *core, const TextFont &font, const Common::Array<Common::String> &lines, const Common::Rect &box, uint start, int gap);

} // End of namespace AniGames

} // End of namespace NGI

#endif
