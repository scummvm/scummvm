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
 *
 * This file is dual-licensed.
 * In addition to the GPLv3 license mentioned above, this code is also
 * licensed under LGPL 2.1. See LICENSES/COPYING.LGPL file for the
 * full text of the license.
 *
 */

#include "common/stream.h"

#include "gob/draw.h"

#include "gob/pregob/txtfile.h"

namespace Gob {

TXTFile::TXTFile(Common::SeekableReadStream &txt, Format format) {
	load(txt, format);
}

TXTFile::~TXTFile() {
}

TXTFile::LineArray &TXTFile::getLines() {
	return _lines;
}

void TXTFile::load(Common::SeekableReadStream &txt, Format format) {
	if (format == kFormatStringPositionColorFont) {
		int numLines = getInt(txt);

		_lines.reserve(numLines);
	}

	while (!txt.eos()) {
		Line line;

		line.text  =                                              getStr(txt);
		line.x     = (format >= kFormatStringPosition)          ? getInt(txt) : 0;
		line.y     = (format >= kFormatStringPosition)          ? getInt(txt) : 0;
		line.color = (format >= kFormatStringPositionColor)     ? getInt(txt) : 0;
		line.font  = (format >= kFormatStringPositionColorFont) ? getInt(txt) : 0;

		_lines.push_back(line);
	}

	while (!_lines.empty() && _lines.back().text.empty())
		_lines.pop_back();
}

bool TXTFile::draw(Surface &surface, int16 &left, int16 &top, int16 &right, int16 &bottom,
				   const Font * const *fonts, uint fontCount, int color, Common::String *drawnText) {
	if (drawnText)
		drawnText->clear();

	bool hasLine = false;
	left = top = 0x7FFF;
	right = bottom = 0;

	for (uint i = 0; i < _lines.size(); ++i) {
		const Line &line = _lines[i];
		if (line.font >= fontCount)
			continue;

		const Font &font = *fonts[line.font];
		left   = MIN<int16>(left, line.x);
		top    = MIN<int16>(top, line.y);
		right  = MAX<int16>(right, line.x + line.text.size() * font.getCharWidth() - 1);
		bottom = MAX<int16>(bottom, line.y + font.getCharHeight() - 1);
		hasLine = true;

		Common::String visible;
		font.drawString(line.text, line.x, line.y, (color < 0) ? line.color : color, 0, true, surface, drawnText ? &visible : nullptr);
		if (drawnText && !visible.empty()) {
			if (!drawnText->empty())
				*drawnText += '\n';
			*drawnText += visible;
		}
	}

	return hasLine;
}

bool TXTFile::draw(uint line, Surface &surface, const Font * const *fonts, uint fontCount, int color, Common::String *drawnText) {
	if (drawnText)
		drawnText->clear();

	if (line >= _lines.size() || _lines[line].font >= fontCount)
		return false;

	const Line &l = _lines[line];

	fonts[l.font]->drawString(l.text, l.x, l.y, (color < 0) ? l.color : color, 0, true, surface, drawnText);

	return true;
}

bool TXTFile::draw(Surface &surface, const Font * const *fonts, uint fontCount, int color, Common::String *drawnText) {
	int16 left, top, right, bottom;

	return draw(surface, left, top, right, bottom, fonts, fontCount, color, drawnText);
}

Common::String TXTFile::getStr(Common::SeekableReadStream &txt) {
	// Skip all ' ', '\n' and '\r'
	while (!txt.eos()) {
		char c = txt.readByte();
		if (txt.eos())
			break;

		if ((c != ' ') && (c != '\n') && (c != '\r')) {
			txt.seek(-1, SEEK_CUR);
			break;
		}
	}

	if (txt.eos())
		return "";

	// Read string until ' ', '\n' or '\r'
	Common::String string;
	while (!txt.eos()) {
		char c = txt.readByte();
		if (txt.eos())
			break;
		if ((c == ' ') || (c == '\n') || (c == '\r'))
			break;

		if (c == '#')
			string += ' ';
		else if ((unsigned char)c >= ' ')
			string += c;
	}

	return string;
}

int TXTFile::getInt(Common::SeekableReadStream &txt) {
	// Skip all [^-0-9]
	while (!txt.eos()) {
		char c = txt.readByte();
		if (txt.eos())
			break;

		if ((c == '-') || ((c >= '0') && (c <= '9'))) {
			txt.seek(-1, SEEK_CUR);
			break;
		}
	}

	if (txt.eos())
		return 0;

	// Read until [^-0-9]
	Common::String string;
	while (!txt.eos()) {
		char c = txt.readByte();
		if ((c != '-') && ((c < '0') || (c > '9')))
			break;

		string += c;
	}

	// Convert to integer
	return atoi(string.c_str());
}

} // End of namespace Gob
