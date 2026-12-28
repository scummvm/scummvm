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

#include "common/file.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "magicturn/gfx.h"
#include "magicturn/serializer.h"
#include "magicturn/textmanager.h"

namespace MagicTurn {

TextManager::TextManager() : _lastLength(0) {
	const uint kTextCount = 2500;
	const byte kXorKey = 0x49;
	const byte kEndOfLine = 0;
	const byte kEndOfText = 1;
	Common::File file;
	if (!file.open("bee_t.mbc"))
		error("Could not open bee_t.mbc");

	// The file starts with the offsets of the texts. The unused ones are the same as the first one.
	_texts.resize(kTextCount);
	for (uint i = 0; i < kTextCount; i++) {
		file.seek(i * 4);
		const uint32 offset = file.readUint32LE();
		file.seek(kTextCount * 4 + offset);
		Text &text = _texts[i];
		text.speaker = file.readByte() ^ kXorKey;
		text.color = file.readUint32LE() ^ (kXorKey * 0x01010101);
		text.sound = file.readByte() ^ kXorKey;
		Common::String line;
		for (byte c = file.readByte() ^ kXorKey; c != kEndOfText; c = file.readByte() ^ kXorKey) {
			if (file.eos())
				error("Text %d is not terminated", i);
			if (c == kEndOfLine) {
				text.lines.push_back(line);
				line.clear();
			} else {
				line += (char)c;
			}
		}
	}
}

static void syncLabelLine(Common::Serializer &s, TextManager::Label::Line &line) {
	s.syncString(line.text);
	s.syncAsSint32LE(line.x);
	s.syncAsSint32LE(line.y);
}

static void syncLabel(Common::Serializer &s, TextManager::Label &label) {
	syncArray(s, label.lines, syncLabelLine);
	s.syncAsUint32LE(label.color);
	s.syncAsByte(label.isTitle);
}

void TextManager::syncGame(Common::Serializer &s) {
	syncArray(s, _labels, syncLabel);
	s.syncAsSint32LE(_lastLength);
}

const TextManager::Text &TextManager::getText(int number) const {
	if (number < 0 || (uint)number >= _texts.size() || _texts[number].lines.empty())
		error("Invalid text %d", number);
	return _texts[number];
}

TextManager::Label &TextManager::getLabel(int number) {
	if (number < 0 || (uint)number >= _labels.size() || _labels[number].lines.empty())
		error("Invalid label %d", number);
	return _labels[number];
}

int TextManager::getMaxWidth(const Common::StringArray &lines) const {
	const int kMargin = 4;
	int width = 0;
	for (const Common::String &line : lines)
		width = MAX(width, _font.getStringWidth(line));
	return width + kMargin;
}

// Join the lines, then split them again at the last space that makes both halves fit into the screen.
// Returns true if the text is too long for a single line.
bool TextManager::wrapText(Common::StringArray &lines) const {
	const int kMaxWidth = Renderer::kOriginalWidth - 8;
	Common::String text;
	for (uint i = 0; i < lines.size(); i++)
		text += (i ? " " : "") + lines[i];
	lines.clear();
	lines.push_back(text);
	if (getMaxWidth(lines) <= kMaxWidth)
		return false;

	for (int i = (int)text.size() - 1; i > 0; i--) {
		if (text[i] != ' ')
			continue;
		Common::StringArray halves;
		halves.push_back(text.substr(0, i));
		halves.push_back(text.substr(i + 1));
		if (getMaxWidth(halves) <= kMaxWidth) {
			lines = halves;
			break;
		}
	}
	return true;
}

int TextManager::createLabel(const Common::StringArray &text, uint32 color, int x, int y, Mode mode) {
	const int kLineHeight = 25;
	const int kMargin = 5;
	Common::StringArray lines = text;
	_lastLength = 0;
	for (const Common::String &line : lines)
		_lastLength += line.size() + 1;
	if (mode == kModeWrapped && wrapText(lines))
		_lastLength = -_lastLength;

	const int width = getMaxWidth(lines);
	const int height = lines.size() * kLineHeight + kMargin;
	if (mode == kModeCentered || mode == kModeCenteredTitle) {
		x -= width / 2;
		y -= height / 2;
	}
	x = MAX(MIN(x, Renderer::kOriginalWidth - width), 0);
	y = MAX(MIN(y, Renderer::kOriginalHeight - height), 0);

	uint number = 0;
	while (number < _labels.size() && !_labels[number].lines.empty())
		number++;
	if (number == _labels.size())
		_labels.push_back(Label());
	Label &label = _labels[number];
	label.color = color;
	label.isTitle = mode == kModeCenteredTitle;
	for (uint i = 0; i < lines.size(); i++) {
		Label::Line line;
		line.text = lines[i];
		line.x = mode == kModeWrapped ? x : x + (width - _font.getStringWidth(lines[i])) / 2;
		line.y = y + i * kLineHeight;
		label.lines.push_back(line);
	}
	return number;
}

void TextManager::deleteLabel(int number) {
	getLabel(number).lines.clear();
}

} // End of namespace MagicTurn
