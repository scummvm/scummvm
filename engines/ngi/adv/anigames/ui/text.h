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


#ifndef NGI_ANIGAMES_UI_TEXT_H
#define NGI_ANIGAMES_UI_TEXT_H

#include "common/array.h"
#include "common/str.h"

namespace NGI {

namespace AniGames {

class Screen;
struct FontData;

typedef Common::Array<Common::String> TextLines;

// String_split (45ADF0): the parts between the delimiters, strtok drops empty ones
uint splitText(const Common::String &text, const char *delimiters, TextLines &parts);
// Format_intGrouped (4152E0): the number with a blank before every three digits
Common::String formatGrouped(int value);
// Text_wrap (414F80): the paragraphs broken into lines of at most the width,
// every line ends with the blank that follows its last word
uint wrapWords(const Screen &screen, const FontData *font, const Common::String &text, int width, TextLines &lines);
// Text_drawLines (4151F0): the lines from y down, centred in x .. width when a width is given
void drawLines(Screen &screen, const FontData *font, int x, int width, int y, int step, const TextLines &lines);

} // End of namespace AniGames

} // End of namespace NGI

#endif
