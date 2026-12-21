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


#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/screen.h"
#include "ngi/adv/anigames/ui/text.h"

namespace NGI {

namespace AniGames {

// String_split (45ADF0)
Common::String formatGrouped(int value) {
	Common::String digits = Common::String::format("%u", (uint)(value < 0 ? -(int64)value : value));
	Common::String result;

	for (uint i = 0; i < digits.size(); i++) {
		if (i && (digits.size() - i) % 3 == 0)
			result += ' ';

		result += digits[i];
	}

	return value < 0 ? "-" + result : result;
}

uint splitText(const Common::String &text, const char *delimiters, TextLines &parts) {
	uint pos = 0;
	uint count = 0;

	while (pos < text.size()) {
		while (pos < text.size() && strchr(delimiters, text[pos]))
			pos++;

		if (pos >= text.size())
			break;

		const uint start = pos;

		while (pos < text.size() && !strchr(delimiters, text[pos]))
			pos++;

		parts.push_back(text.substr(start, pos - start));
		count++;
	}

	return count;
}

// Text_wrap (414F80)
uint wrapWords(const Screen &screen, const FontData *font, const Common::String &text, int width, TextLines &lines) {
	TextLines paragraphs;

	splitText(text, "\n", paragraphs);

	for (uint i = 0; i < paragraphs.size(); i++) {
		TextLines words;
		Common::String line;
		int lineWidth = 0;

		splitText(paragraphs[i], " ", words);

		for (uint j = 0; j < words.size(); j++) {
			if (lineWidth + screen.textWidth(font, words[j].c_str()) <= width) {
				line += words[j];
			} else {
				lines.push_back(line);
				line = words[j];
			}

			line += " ";
			lineWidth = screen.textWidth(font, line.c_str());
		}

		if (!line.empty())
			lines.push_back(line);
	}

	return lines.size();
}

// Text_drawLines (4151F0)
void drawLines(Screen &screen, const FontData *font, int x, int width, int y, int step, const TextLines &lines) {
	for (uint i = 0; i < lines.size(); i++) {
		int left = x;

		if (width)
			left = (x + width - screen.textWidth(font, lines[i].c_str())) / 2;

		screen.text(font, lines[i].c_str(), left, y);
		y += step;
	}
}

} // End of namespace AniGames

} // End of namespace NGI
