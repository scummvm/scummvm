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



#include "ngi/adv/anigames/core.h"
#include "ngi/adv/anigames/text.h"

namespace NGI {

namespace AniGames {

TextFont::TextFont(const byte *file) {
	ngiGetFntInfo(file, &_info);
}

// Text_wrap (100221C0): every line, the last one too, ends with the space that follows a word
uint wrapText(const TextFont &font, const char *text, int maxWidth, Common::Array<Common::String> &lines) {
	Common::String line;
	int width = 0;

	for (const char *pos = text; *pos;) {
		// strtok with a space
		while (*pos == ' ')
			pos++;

		if (!*pos)
			break;

		const char *end = pos;

		while (*end && *end != ' ')
			end++;

		Common::String word(pos, end);

		pos = end;

		if (width + ngiGetTextWidth(&font._info, word.c_str()) > maxWidth || word[0] == '\n') {
			lines.push_back(line);

			// a word that starts with a line feed is dropped
			line = word[0] == '\n' ? Common::String() : word;
			line += ' ';
		} else {
			line += word;
			line += ' ';
		}

		width = ngiGetTextWidth(&font._info, line.c_str());
	}

	if (!line.empty())
		lines.push_back(line);

	return lines.size();
}

// Text_drawBox (10022490): the underline starts at x1 + the vertical offset, as in the original
TextPlace placeTextBox(const TextFont &font, const Common::Rect &box, const char *text) {
	const int width = ngiGetTextWidth(&font._info, text);
	const int offset = (box.bottom - font.height() - box.top) / 2;
	TextPlace place;

	place._x = box.left + (font._leftAlign ? 0 : (box.right - box.left - width) / 2);
	place._y = offset + box.top;
	place._underlineY = box.top + font.height() + offset + 2;
	place._underlineX1 = offset + box.left;
	place._underlineX2 = offset + box.left + width;

	return place;
}

void drawTextBox(Core *core, const TextFont &font, const Common::Rect &box, const char *text) {
	const TextPlace place = placeTextBox(font, box, text);

	core->drawText(&font._info, text, place._x, place._y);

	if (font._underline) {
		core->drawLine(font._underlineColor, 0xFFFFFFFF, place._underlineX1, place._underlineY, place._underlineX2, place._underlineY);
		core->drawLine(font._underlineColor, 0xFFFFFFFF, place._underlineX1, place._underlineY + 1, place._underlineX2, place._underlineY + 1);
	}
}

// Text_drawLines (100225A0): a gap of 0 is half the height; the lines and the end make a ring
uint placeTextLines(const TextFont &font, uint lineCount, const Common::Rect &box, uint start, int gap, Common::Array<LineSlot> &slots) {
	const int height = font.height();

	if (!gap)
		gap = height / 2;

	const uint maxLines = static_cast<uint>(box.bottom - box.top - gap) / static_cast<uint>(height + gap);
	uint line = start % (lineCount + 1);
	uint index = start;
	uint drawn = 0;
	int offset = gap;

	if (lineCount) {
		do {
			LineSlot slot;

			slot._line = line;
			slot._box = Common::Rect(box.left, box.top + offset, box.right, box.top + offset + height);
			slots.push_back(slot);

			line = (line + 1) % (lineCount + 1);
			offset += height + gap;
			index++;
			drawn++;
		} while (line != lineCount && drawn < maxLines);
	}

	return line == lineCount ? 0 : index;
}

uint drawTextLines(Core *core, const TextFont &font, const Common::Array<Common::String> &lines, const Common::Rect &box, uint start, int gap) {
	Common::Array<LineSlot> slots;
	const uint result = placeTextLines(font, lines.size(), box, start, gap, slots);

	for (uint i = 0; i < slots.size(); i++)
		drawTextBox(core, font, slots[i]._box, slots[i]._line < lines.size() ? lines[slots[i]._line].c_str() : "");

	return result;
}

} // End of namespace AniGames

} // End of namespace NGI
