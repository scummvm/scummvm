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

#include "director/director.h"
#include "director/flash/edittext.h"

namespace Director {

namespace Flash {

TextField::TextField(const Movie &movie, const EditText &style) : _movie(movie), _style(style), _newFormat(style.format), _bounds(style.bounds) {
	if (_style.isHTML)
		setHTML(_style.text);
	else
		setText(_style.text);
}

void TextField::setText(const Common::U32String &text) {
	_text.clear();
	_formats.clear();
	replace(0, 0, text);
}

void TextField::replace(uint start, uint end, const Common::U32String &text) {
	start = MIN<uint>(start, _text.size());
	end = CLIP<uint>(end, start, _text.size());
	const TextFormat format = _formats.empty() ? _newFormat : _formats[MIN<uint>(start, _formats.size() - 1)];
	Common::U32String result = start ? _text.substr(0, start) : Common::U32String();
	Common::Array<TextFormat> formats(_formats.begin(), start);
	for (uint i = 0; i < text.size(); i++) {
		if (text[i] == '\n' && i && text[i - 1] == '\r')
			continue;

		result += text[i] == '\n' ? (Common::u32char_type_t)'\r' : text[i];
		formats.push_back(format);
	}

	for (uint i = end; i < _text.size(); i++) {
		result += _text[i];
		formats.push_back(_formats[i]);
	}

	_text = result;
	SWAP(_formats, formats);
	_isChanged = true;
}

static Common::String getAttribute(const Common::String &tag, const char *name) {
	Common::String lower = tag;
	lower.toLowercase();
	const Common::String word = Common::String(" ") + name + "=";
	uint32 pos = lower.find(word);
	if (pos == Common::String::npos)
		return "";

	pos += word.size();
	char quote = ' ';
	if (pos < tag.size() && (tag[pos] == '"' || tag[pos] == '\''))
		quote = tag[pos++];
	const uint32 end = tag.findFirstOf(quote, pos);

	return tag.substr(pos, end == Common::String::npos ? end : end - pos);
}

static void takeNumber(const Common::String &text, int &value) {
	if (!text.empty())
		value = atoi(text.c_str()) * 20;
}

static void takeAlignment(const Common::String &text, int &align) {
	static const char *const names[] = { "left", "right", "center", "justify" };
	for (int i = 0; i < 4; i++)
		if (text.equalsIgnoreCase(names[i]))
			align = i;
}

static Common::u32char_type_t readEntity(const Common::U32String &html, uint &pos) {
	const uint32 end = html.find(';', pos);
	if (end == Common::U32String::npos || end - pos > 8 || end == pos + 1)
		return '&';

	const Common::String name = html.substr(pos + 1, end - pos - 1).encode();
	const struct {
		const char *name;
		char letter;
	} entities[] = { { "lt", '<' }, { "gt", '>' }, { "amp", '&' }, { "quot", '"' }, { "apos", '\'' }, { "nbsp", '\xa0' } };
	Common::u32char_type_t letter = 0;
	for (auto &entity : entities)
		if (name.equalsIgnoreCase(entity.name))
			letter = (byte)entity.letter;
	if (name[0] == '#')
		letter = name.size() > 1 && (name[1] | 0x20) == 'x' ? strtol(name.c_str() + 2, nullptr, 16) : atoi(name.c_str() + 1);
	if (!letter)
		return '&';

	pos = end;

	return letter;
}

void TextField::setHTML(const Common::U32String &html) {
	_text.clear();
	_formats.clear();
	Common::Array<TextFormat> outer;	// Of the tags which are open
	Common::StringArray names;
	TextFormat format = _newFormat;
	bool needsLine = false;

	for (uint i = 0; i < html.size(); i++) {
		Common::u32char_type_t letter = html[i];
		if (letter == '<') {
			const uint32 end = html.find('>', i);
			if (end == Common::U32String::npos)
				break;

			const Common::String tag = html.substr(i + 1, end - i - 1).encode();
			i = end;
			const bool isEnd = tag.hasPrefix("/");
			Common::String name = tag.substr(isEnd, tag.findFirstOf(" /\t\r\n", isEnd) == Common::String::npos ? Common::String::npos : tag.findFirstOf(" /\t\r\n", isEnd) - isEnd);
			name.toLowercase();

			if (name == "br" || name == "sbr") {
				if (!_style.isMultiline && _movie._version >= 7)
					continue;

				_text += '\r';
				_formats.push_back(format);
				continue;
			}

			if (isEnd) {
				if (name == "p" || name == "li")
					needsLine = true;

				for (uint j = names.size(); j > 0; j--) {
					if (names[j - 1] != name)
						continue;

					format = outer[j - 1];
					names.resize(j - 1);
					outer.resize(j - 1);
					break;
				}

				continue;
			}

			names.push_back(name);
			outer.push_back(format);

			if (name == "p" || name == "li") {
				// Only a field with several lines has paragraphs
				if (needsLine && _style.isMultiline) {
					_text += '\r';
					_formats.push_back(format);
				}

				needsLine = false;
				takeAlignment(getAttribute(tag, "align"), format.align);
			} else if (name == "b") {
				format.isBold = true;
			} else if (name == "i") {
				format.isItalic = true;
			} else if (name == "u") {
				format.isUnderlined = true;
			} else if (name == "a") {
				format.url = getAttribute(tag, "href");
			} else if (name == "font") {
				const Common::String face = getAttribute(tag, "face"), size = getAttribute(tag, "size"), color = getAttribute(tag, "color");
				if (!face.empty())
					format.fontName = face;
				if (size.hasPrefix("+") || size.hasPrefix("-"))
					format.height += atoi(size.c_str()) * 20;
				else
					takeNumber(size, format.height);
				if (color.hasPrefix("#"))
					format.color = (format.color & 0xff000000) | (strtoul(color.c_str() + 1, nullptr, 16) & 0xffffff);

				const Common::String spacing = getAttribute(tag, "letterspacing");
				if (!spacing.empty())
					format.letterSpacing = (int)round(atof(spacing.c_str()) * 20);
			} else if (name == "textformat") {
				takeNumber(getAttribute(tag, "leftmargin"), format.leftMargin);
				takeNumber(getAttribute(tag, "rightmargin"), format.rightMargin);
				takeNumber(getAttribute(tag, "indent"), format.indent);
				takeNumber(getAttribute(tag, "leading"), format.leading);
			} else if (name != "span") {
				debugC(1, kDebugText, "TextField::setHTML(): No effect: <%s>", tag.c_str());
			}

			continue;
		}

		if (letter == '&')
			letter = readEntity(html, i);
		if (letter == '\n' && i && html[i - 1] == '\r')
			continue;

		if (needsLine && _style.isMultiline) {
			_text += '\r';
			_formats.push_back(format);
		}

		needsLine = false;
		_text += letter == '\n' ? (Common::u32char_type_t)'\r' : letter;
		_formats.push_back(format);
	}

	_isChanged = true;
}

static bool hasSameFont(const TextFormat &a, const TextFormat &b) {
	return a.fontName == b.fontName && a.height == b.height && a.color == b.color && a.letterSpacing == b.letterSpacing;
}

Common::U32String TextField::getHTML() const {
	static const char *const alignments[] = { "LEFT", "RIGHT", "CENTER", "JUSTIFY" };
	Common::U32String html;
	for (uint start = 0; start < _text.size();) {
		uint end = start;
		while (end < _text.size() && _text[end] != '\r')
			end++;

		const TextFormat &paragraph = getFormat(start);
		const bool hasFormat = paragraph.leading || paragraph.leftMargin || paragraph.rightMargin || paragraph.indent;
		if (hasFormat)
			html += Common::String::format("<TEXTFORMAT INDENT=\"%d\" LEFTMARGIN=\"%d\" RIGHTMARGIN=\"%d\" LEADING=\"%d\">", paragraph.indent / 20, paragraph.leftMargin / 20, paragraph.rightMargin / 20, paragraph.leading / 20);
		html += Common::String::format("<P ALIGN=\"%s\">", alignments[paragraph.align & 3]);

		for (uint i = start; i < end;) {
			const TextFormat &format = _formats[i];
			if (i == start || !hasSameFont(_formats[i - 1], format)) {
				html += Common::String(i == start ? "" : "</FONT>") + Common::String::format("<FONT FACE=\"%s\" SIZE=\"%d\" COLOR=\"#%06X\"", format.fontName.c_str(), format.height / 20, format.color & 0xffffff);
				html += _movie._version >= 8 ? Common::String::format(" LETTERSPACING=\"%d\" KERNING=\"0\">", format.letterSpacing / 20) : Common::String(">");
			}

			html += Common::String(format.isBold ? "<B>" : "") + (format.isItalic ? "<I>" : "") + (format.isUnderlined ? "<U>" : "");

			for (; i < end && _formats[i] == format; i++) {
				if (_text[i] == '<')
					html += Common::String("&lt;");
				else if (_text[i] == '>')
					html += Common::String("&gt;");
				else if (_text[i] == '&')
					html += Common::String("&amp;");
				else if (_text[i] == '"')
					html += Common::String("&quot;");
				else
					html += _text[i];
			}

			html += Common::String(format.isUnderlined ? "</U>" : "") + (format.isItalic ? "</I>" : "") + (format.isBold ? "</B>" : "");
		}

		html += Common::String(start < end ? "</FONT>" : "") + (hasFormat ? "</P></TEXTFORMAT>" : "</P>");
		start = end + 1;
	}

	return html;
}

void TextField::setSize(int width, int height) {
	if (width >= 0)
		_style.bounds.right = _style.bounds.left + width;
	if (height >= 0)
		_style.bounds.bottom = _style.bounds.top + height;
	_isChanged = true;
}

// shortcut: tabs are spaces, no justified lines, bullets, pictures and kerning
void TextField::layout() {
	if (!_isChanged && _isMade)
		return;

	_isChanged = false;
	_isMade = true;
	_runs.clear();
	_lines.clear();
	_textWidth = _textHeight = 0;
	_bounds = _style.bounds;
	const bool canWrap = _style.isWrapped && _bounds.width() > 0;
	const int fieldWidth = _bounds.width() - 2 * kMargin;

	struct Letter {
		const Character *font;
		int glyph, width;
	};

	Common::Array<Letter> letters;
	for (uint i = 0; i < _text.size(); i++) {
		const TextFormat &format = _formats[i];
		Letter letter;
		letter.font = _movie.findFont(format, _style.hasOutlines);
		letter.glyph = letter.font ? letter.font->findGlyph(_style.isPassword ? '*' : _text[i] == '\t' ? ' ' : _text[i]) : -1;
		letter.width = letter.glyph >= 0 ? (int)round((double)letter.font->getAdvance(letter.glyph) * format.height / letter.font->glyphHeight) + format.letterSpacing : 0;
		if (_text[i] == '\r')
			letter.width = 0;

		letters.push_back(letter);
	}

	struct Row {
		uint start, end;
		int width, indent;
	};

	Common::Array<Row> rows;
	uint start = 0;
	bool isFirst = true;	// Of a paragraph
	while (start < _text.size() || (rows.empty() && !_text.empty()) || (start == _text.size() && start && _text[start - 1] == '\r' && (rows.empty() || rows.back().start != start))) {
		const TextFormat &format = getFormat(MIN<uint>(start, _formats.size() - 1));
		Row row;
		row.start = start;
		row.indent = format.leftMargin + (isFirst ? format.indent : 0);

		const int room = fieldWidth - row.indent - format.rightMargin;
		int width = 0, lastWidth = 0;
		uint lastSpace = 0, end = start;
		for (; end < _text.size() && _text[end] != '\r'; end++) {
			if (_text[end] == ' ') {
				lastSpace = end + 1;
				lastWidth = width;
			} else if (canWrap && width + letters[end].width > room && end > start) {
				break;
			}

			width += letters[end].width;
		}

		const bool isBroken = end < _text.size() && _text[end] != '\r';
		if (isBroken && lastSpace) {
			end = lastSpace;
			width = lastWidth;
		}

		row.end = end;
		row.width = width;
		rows.push_back(row);
		isFirst = !isBroken;
		start = isBroken ? end : end + 1;
		if (!isBroken && end >= _text.size())
			break;
	}

	for (auto &row : rows)
		_textWidth = MAX(_textWidth, row.width + row.indent + getFormat(row.start).rightMargin);

	if (_style.autoSize && !canWrap) {
		const int grow = _textWidth + 2 * kMargin - _bounds.width();
		if (_style.autoSize == EditText::kAutoRight)
			_bounds.left -= grow;
		else if (_style.autoSize == EditText::kAutoCenter)
			_bounds.left -= grow / 2;

		_bounds.right = _bounds.left + _textWidth + 2 * kMargin;
	}

	int y = kMargin;
	for (auto &row : rows) {
		Line line;
		line.top = y - kMargin;

		int ascent = 0, descent = 0;
		for (uint i = row.start; i < MAX(row.end, row.start + 1); i++) {
			const TextFormat &format = getFormat(MIN<uint>(i, _formats.size() - 1));
			const Character *font = i < letters.size() ? letters[i].font : _movie.findFont(format, _style.hasOutlines);
			if (!font)
				continue;

			ascent = MAX(ascent, (int)round((double)font->ascent * format.height / font->glyphHeight));
			descent = MAX(descent, (int)round((double)font->descent * format.height / font->glyphHeight));
		}

		line.ascent = ascent;
		line.height = ascent + descent + getFormat(MIN<uint>(row.start, _formats.size() - 1)).leading;
		_lines.push_back(line);

		const TextFormat &format = getFormat(MIN<uint>(row.start, _formats.size() - 1));
		const int rest = _bounds.width() - 2 * kMargin - row.indent - format.rightMargin - row.width;
		int x = kMargin + row.indent + (format.align == TextFormat::kRight ? rest : format.align == TextFormat::kCenter ? rest / 2 : 0);
		x = MAX(x, kMargin + row.indent);

		for (uint i = row.start; i < row.end;) {
			TextRun run;
			run.font = letters[i].font;
			run.hasNewColor = true;
			run.color = _formats[i].color;
			run.height = _formats[i].height;
			run.place = Common::Point32(x, y + ascent);
			run.line = _lines.size();

			const uint first = i;
			for (; i < row.end && _formats[i] == _formats[first]; i++) {
				TextRun::Glyph glyph;
				glyph.index = letters[i].glyph >= 0 ? letters[i].glyph : 0xffffffff;
				glyph.width = letters[i].width;
				x += glyph.width;
				run.glyphs.push_back(glyph);
			}

			_runs.push_back(run);
		}

		y += line.height;
		_textHeight = y - kMargin;
	}

	if (!rows.empty())
		_textHeight -= getFormat(MIN<uint>(rows.back().start, _formats.size() - 1)).leading;
	if (_style.autoSize)
		_bounds.bottom = _bounds.top + _textHeight + 2 * kMargin;
	_scroll = CLIP(_scroll, 1, getMaxScroll());
}

Common::Point32 TextField::getOffset() {
	layout();
	return Common::Point32(_bounds.left - _sideScroll, _bounds.top - (_lines.empty() ? 0 : _lines[_scroll - 1].top));
}

int TextField::getBottomLine() {
	layout();
	int line = _scroll;
	while (line < (int)_lines.size() && _lines[line].top + _lines[line].height - _lines[_scroll - 1].top <= _bounds.height() - 2 * kMargin)
		line++;
	return line;
}

int TextField::getMaxScroll() {
	int line = _lines.size();
	while (line > 1 && _lines.back().top + _lines.back().height - _lines[line - 2].top <= _bounds.height() - 2 * kMargin)
		line--;
	return MAX(line, 1);
}

} // End of namespace Flash

} // End of namespace Director
