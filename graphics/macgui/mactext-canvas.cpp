/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.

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

#include "common/debug.h"
#include "common/tokenizer.h"
#include "common/unicode-bidi.h"

#include "graphics/fonts/winfont.h"
#include "graphics/macgui/mactext.h"

namespace Graphics {

#define DEBUG 0

#if DEBUG
#define D(...)  debug(__VA_ARGS__)
#define DN(...)  debugN(__VA_ARGS__)
#else
#define D(...)  ((void)0)
#define DN(...) ((void)0)
#endif

MacTextCanvas::~MacTextCanvas() {
	delete _surface;
	delete _glyphMask;
	delete _charBoxMask;

	for (auto &t : _text) {
		delete t.table;
		delete t.tableSurface;
	}
}

// Windows adds it to the width of each run when it looks for the end of a line or centers it
static int getOverhang(MacFontRun &run) {
	const WinFont *font = run.text.empty() ? nullptr : dynamic_cast<const WinFont *>(run.getFont());
	return font ? font->getOverhang() : 0;
}

// Adds the lines to the ones which are there already
static void wrapRun(MacFontRun &run, const Common::U32String &str, int maxWidth, Common::Array<Common::U32String> &lines, Common::Array<bool> &lineContinuations, int initWidth, uint32 mode) {
	// The fonts are indexed by the bytes of the encoded text
	Common::String encoded;
	if (run.plainByteMode())
		encoded = Common::convertFromU32String(str, run.getEncoding());

	if (!encoded.empty() && encoded.size() == str.size() && Common::convertToU32String(encoded.c_str(), run.getEncoding()) == str) {
		Common::Array<Common::String> encodedLines;
		run.getFont()->wordWrapText(encoded, maxWidth, encodedLines, lineContinuations, initWidth, mode);
		for (auto &line : encodedLines)
			lines.push_back(Common::convertToU32String(line.c_str(), run.getEncoding()));
	} else {
		run.getFont()->wordWrapText(str, maxWidth, lines, lineContinuations, initWidth, mode);
	}
}

// Adds the given string to the end of the last line/chunk
// while observing the _canvas._maxWidth and keeping this chunk's
// formatting
void MacTextCanvas::chopChunk(const Common::U32String &str, int *curLinePtr, int indent, int maxWidth) {
	int curLine = *curLinePtr;
	int curChunk;
	MacFontRun *chunk;

	curChunk = _text[curLine].chunks.size() - 1;
	chunk = &_text[curLine].chunks[curChunk];

	// Check if there is nothing to add, then remove the last chunk
	// This happens when the previous run is finished only with
	// empty formatting, or when we were adding text for the first time
	if (chunk->text.empty() && str.empty() && (_text[curLine].chunks.size() > 1)) {
		D(9, "** chopChunk, replaced formatting, line %d", curLine);

		_text[curLine].chunks.pop_back();

		return;
	}

	if (str.empty()) {
		// Nothing to add
		return;
	}

	// If maxWidth is not restricted (-1 means possibly invalid width), just append and return
	if (maxWidth == -1) {
		chunk->text += str;

		return;
	}

	Common::Array<Common::U32String> text;
	Common::Array<bool> lineContinuations;

	int w = getLineWidth(curLine, true);
	for (int i = 0; i < curChunk; i++)
		w += getOverhang(_text[curLine].chunks[i]);
	MacFontRun added = *chunk;
	added.text = str;
	const int runWidth = maxWidth - getOverhang(added);
	D(9, "** chopChunk before wrap \"%s\"", Common::toPrintable(str.encode()).c_str());

	wrapRun(*chunk, str, runWidth, text, lineContinuations, w, _wm->_wordWrapMode);

	// All blanks at a line break belong to the upper line, so the rest is wrapped again without them
	for (uint i = 1; i < text.size(); i++) {
		if (text[i].empty() || text[i][0] != ' ')
			continue;

		Common::U32String rest = text[i];
		for (uint j = i + 1; j < text.size(); j++) {
			if (!lineContinuations[j - 1])
				rest += ' ';
			rest += text[j];
		}

		while (!rest.empty() && rest[0] == ' ') {
			text[i - 1] += ' ';
			rest.deleteChar(0);
		}

		text.resize(i);
		lineContinuations.resize(i);

		if (rest.empty()) {
			text.push_back(rest);
			lineContinuations.push_back(false);
		} else {
			wrapRun(*chunk, rest, runWidth, text, lineContinuations, 0, _wm->_wordWrapMode);
		}
	}

	// A final blank which does not fit is dropped by the wrapping, but the next chunk needs it
	if (!str.empty() && str.lastChar() == ' ' && !text.empty()) {
		Common::U32String &lastLine = text.back();
		if (lastLine.empty() ? text.size() == 1 : lastLine.lastChar() != ' ')
			lastLine += ' ';
	}

	for (int i = 0; i < (int)text.size(); i++) {
		D(9, "Line Continuations [%d] : %d", i, lineContinuations[i]);
	}

	if (text.empty()) {
		D(5, "chopChunk: too narrow width, >%d", maxWidth);

		if (w < maxWidth) {
			chunk->text += str;	// Only append if within bounds
		}

		getLineCharWidth(curLine, true);

		return;
	}

	// A word may begin in a previous chunk, then all of it goes to the next line
	if (text.size() > 1 && text[0].empty() && !Common::isSpace(str[0])) {
		Common::Array<MacFontRun> &chunks = _text[curLine].chunks;
		Common::Array<MacFontRun> word;
		uint wordLength = 0;
		uint32 next = str[0];

		for (int i = (int)chunks.size() - 1; i >= 0; i--) {
			int start = chunks[i].text.size();
			while (start > 0 && !Common::isSpace(chunks[i].text[start - 1]) && !canBreakLine(chunks[i].text[start - 1], next, _wm->_wordWrapMode))
				next = chunks[i].text[--start];

			word.insert_at(0, chunks[i]);
			word[0].text = chunks[i].text.substr(start);
			wordLength += word[0].text.size();

			if (start == 0)
				continue;
			if (wordLength == 0)
				break;

			if (Common::isSpace(chunks[i].text[start - 1]))
				chunks[i].text = chunks[i].text.substr(0, start - 1);
			else {
				chunks[i].text = chunks[i].text.substr(0, start);
				_text[curLine].wordContinuation = true;
			}

			chunks.resize(i + 1);
			getLineWidth(curLine, true);

			curLine++;
			_text.insert_at(curLine, MacTextLine());
			_text[curLine].chunks = word;
			_text[curLine].indent = indent;

			*curLinePtr = curLine;
			chopChunk(str, curLinePtr, indent, maxWidth);
			return;
		}

		// The whole line is a single word, so it is broken at the last character which fits
		uint fitting = 0;
		for (added.text = str.substr(0, 1); fitting < str.size() && w + getStringWidth(*chunk, added.text) < runWidth; added.text = str.substr(0, fitting + 1))
			fitting++;

		if (wordLength > 0 && fitting > 0) {
			text.clear();
			lineContinuations.clear();
			text.push_back(str.substr(0, fitting));
			lineContinuations.push_back(true);
			wrapRun(*chunk, str.substr(fitting), runWidth, text, lineContinuations, 0, _wm->_wordWrapMode);
		}
	}

	for (int i = 0; i < (int)text.size(); i++) {
		D(9, "** chopChunk result %d \"%s\"", i, toPrintable(text[i].encode()).c_str());
	}

	chunk->text += text[0];

	// Ensure line continuations is valid before accesing index 0
	if (!lineContinuations.empty()) {
		_text[curLine].wordContinuation = lineContinuations[0];
	}

	// The space before a wrapped word stays in our text when it belongs to the previous chunk
	if (text.size() > 1 && text[0].empty() && !Common::isSpace(str[0])) {
		const Common::Array<MacFontRun> &chunks = _text[curLine].chunks;
		int last = (int)chunks.size() - 1;
		while (last > 0 && chunks[last].text.empty())
			last--;
		if (last >= 0 && !chunks[last].text.empty() && (Common::isSpace(chunks[last].text.lastChar()) || canBreakLine(chunks[last].text.lastChar(), str[0], _wm->_wordWrapMode)))
			_text[curLine].wordContinuation = true;
	}

	// Recalc dims
	getLineWidth(curLine, true);

	D(9, "** chopChunk, subchunk: \"%s\" (%d lines, maxW: %d)", toPrintable(text[0].encode()).c_str(), text.size(), maxWidth);

	// We do not overlap, so we're done
	if (text.size() == 1)
		return;

	// Now add rest of the chunks
	MacFontRun newchunk = *chunk;
	for (uint i = 1; i < text.size(); i++) {
		newchunk.text = text[i];

		curLine++;
		_text.insert_at(curLine, MacTextLine());
		_text[curLine].chunks.push_back(newchunk);
		_text[curLine].indent = indent;
		_text[curLine].firstLineIndent = 0;
		_text[curLine].wordContinuation = lineContinuations[i];

		D(9, "** chopChunk, added line (firstIndent: %d): \"%s\"", _text[curLine].firstLineIndent, toPrintable(text[i].encode()).c_str());
	}

	*curLinePtr = curLine;
}

void MacTextCanvas::splitString(const Common::U32String &str, int curLine, MacFontRun &defaultFormatting) {
	D(9, "** splitString(\"%s\", %d)", toPrintable(str.encode()).c_str(), curLine);

	if (str.empty()) {
		D(9, "** splitString, empty line");
		return;
	}

	(void)splitString(str.c_str(), curLine, defaultFormatting);
}

Common::String preprocessImageExt(const char *ptr) {
	// w[idth]=WWWw  -- width in units 'w'
	// h[eight]=HHHh -- height in units 'h'
	// maxw[idth]=MMMm -- max-width in units 'maxw'
	//
	// units:
	//   % for percents of the text width  -> %
	//   em for font height as a unit      -> e
	//   px for actual pixels              -> p
	//
	// Translated into fixed format:
	// WWWWwHHHHhMMMMm -- 4 fixed hex numbers followed by units

	int w = 0, h = 0, maxw = 0;
	char wu = ' ', hu = ' ', maxwu = ' ';

	enum {
		kStateNone,
		kStateW,
		kStateH,
		kStateMaxW,
	};

	int state = kStateNone;

	while (*ptr) {
		if (*ptr == ' ' || *ptr == '\t' || *ptr == ',') {
			ptr++;
			continue;
		}

		if (*ptr == '=') {
			ptr++;
			continue;
		}

		if (Common::isAlpha(*ptr)) {
			if (*ptr == 'w') {
				state = kStateW;
			} else if (*ptr == 'h') {
				state = kStateH;
			} else if (scumm_strnicmp(ptr, "maxw", 4) == 0) {
				state = kStateMaxW;
			} else if (*ptr == '=') {
				ptr++;
				continue;
			} else {
				warning("MacTextCanvas: Malformatted image extension: unknown key at '%s'", ptr);
				return "";
			}

			while (*ptr && *ptr != '=')
				ptr++;

			if (*ptr != '=') {
				warning("MacTextCanvas: Malformatted image extension: '=' expected at '%s'", ptr);
				return "";
			}
		} else if (Common::isDigit(*ptr)) {
			int num = 0;

			if (state == kStateNone) {
				warning("MacTextCanvas: Malformatted image extension: unexpected digit at '%s'", ptr);
				return "";
			}

			while (*ptr && Common::isDigit(*ptr)) {
				num *= 10;
				num += *ptr - '0';

				ptr++;
			}

			if (*ptr == 'e' || *ptr == '%' || *ptr == 'p') {
				char unit = *ptr == 'e' ? 'm' : *ptr;
				if (state == kStateW) {
					w = num;
					wu = unit;
				} else if (state == kStateH) {
					h = num;
					hu = unit;
				} else {
					maxw = num;
					maxwu = unit;
				}

				state = kStateNone;

				while (*ptr && *ptr != ' ' && *ptr != '\t' && *ptr != ',')
					ptr++;
			} else {
				warning("MacTextCanvas: Malformatted image extension: %% or e[m] or p[x] expected at '%s'", ptr);
				return "";
			}
		} else {
			warning("MacTextCanvas: Malformatted image extension: w[idth], h[eight] or maxw[idth] expected at '%s'", ptr);
			return "";
		}
	}

	return Common::String::format("%04x%c%04x%c%04x%c", w, wu, h, hu, maxw, maxwu);
}

const Common::U32String::value_type *MacTextCanvas::splitString(const Common::U32String::value_type *s, int curLine, MacFontRun &defaultFormatting) {
	if (_text.empty()) {
		_text.resize(1);
		_text[0].chunks.push_back(defaultFormatting);
		D(9, "** splitString, added default formatting");
	} else {
		D(9, "** splitString, continuing, %d lines", _text.size());
	}

	_defaultFormatting = defaultFormatting;

	Common::U32String tmp;

	if (curLine == -1 || curLine >= (int)_text.size())
		curLine = _text.size() - 1;

	if (_text[curLine].chunks.empty())
		_text[curLine].chunks.push_back(_defaultFormatting);

	int curChunk = _text[curLine].chunks.size() - 1;
	MacFontRun chunk = _text[curLine].chunks[curChunk];
	int indentSize = 0;
	int firstLineIndent = 0;
	bool inTable = false;

	bool lineBreakOnLineEnd = false;

	while (*s) {
		firstLineIndent = 0;

		tmp.clear();

		MacTextLine *curTextLine = &_text[curLine];

		while (*s) {
			bool endOfLine = false;

			// Scan till next font change or end of line
			while (*s) {
				if (*s == '\r') {
					s++;

					endOfLine = true;

					if (*s == '\n') // Skip whole '\r\n'
						s++;

					if (!*s)
						lineBreakOnLineEnd = true;

					break;
				}

				// deal with single \n
				if (*s == '\n') {
					s++;

					endOfLine = true;

					if (!*s)
						lineBreakOnLineEnd = true;

					break;
				}

				if (*s == '\001') {
					if (*(s+1) != '\001') {
						break;
					}
					// \001\001 -> \001
					s++;
				}

				tmp += *s;

				s++;
			}

			D(9, "\n** splitString, chunk: \"%s\"", Common::toPrintable(tmp.encode()).c_str());

			// Okay, now we are either at the end of the line, or in the next
			// chunk definition. That means, that we have to store the previous chunk

			// While inside table everything is surrounded by styling anchors, so there is nothing to chop
			if (!inTable) {
				// Windows text can fill the whole width
				const int extraWidth = _wm->_fontMan->isWindowsFont(_text[curLine].lastChunk().fontId) ? 1 : 0;
				int wrapWidth = _maxWidth > 0 ? _maxWidth - indentSize + extraWidth : _maxWidth;
				if (!_wordWrap)
					wrapWidth = -1;
				chopChunk(tmp, &curLine, indentSize, wrapWidth);

				curTextLine = &_text[curLine];

				firstLineIndent = curTextLine->firstLineIndent;
			} else {
				if (!tmp.empty()) {
					warning("Ignoring unanchored text while in table mode: \"%s\"", Common::toPrintable(tmp.encode()).c_str());
				}
			}

			tmp.clear();

			// If it is end of the line, we're done
			if (!*s || endOfLine) {
				D(9, "** splitString, end of line");

				break;
			}

			assert(*s == '\001');
			s++;

			// get format (sync with stripFormat() )
			if (*s == '\016') {	// human-readable format
				s++;

				// First two digits is slant, third digit is Header number
				switch (*s) {
				case '+': { // \016+XXYZ  -- opening textSlant, H<Y>, indent<+Z>
					uint16 textSlant, headSize, indent;
					s++;

					s = readHex(&textSlant, s, 2);

					chunk.textSlant |= textSlant; // Setting the specified bit

					s = readHex(&headSize, s, 1);
					if (headSize >= 1 && headSize <= 6) { // set
						const float sizes[] = { 1, 2.0f, 1.41f, 1.155f, 1.0f, .894f, .816f };
						chunk.fontSize = defaultFormatting.fontSize * sizes[headSize];
					}

					s = readHex(&indent, s, 1);

					if (indent) {
						indentSize += indent * chunk.fontSize * 2;
						firstLineIndent = 0;
					}

					D(9, "** splitString+: fontId: %d, textSlant: %d, fontSize: %d, indent: %d",
							chunk.fontId, chunk.textSlant, chunk.fontSize,
							indent);

					break;
					}
				case '-': { // \016-XXYZ  -- closing textSlant, H<Y>, indent<+Z>
					uint16 textSlant, headSize, indent;
					s++;

					s = readHex(&textSlant, s, 2);

					chunk.textSlant &= ~textSlant; // Clearing the specified bit

					s = readHex(&headSize, s, 1);
					if (headSize == 0xf) // reset
						chunk.fontSize = _defaultFormatting.fontSize;

					s = readHex(&indent, s, 1);

					if (indent) {
						indentSize -= indent * chunk.fontSize * 2;
						firstLineIndent = 0;
					}

					D(9, "** splitString-: fontId: %d, textSlant: %d, fontSize: %d, indent: %d",
							chunk.fontId, chunk.textSlant, chunk.fontSize,
							indent);
					break;
					}

				case '[': { // \016[RRGGBB  -- setting color
					uint16 palinfo1, palinfo2, palinfo3;
					s++;

					s = readHex(&palinfo1, s, 4);
					s = readHex(&palinfo2, s, 4);
					s = readHex(&palinfo3, s, 4);

					chunk.palinfo1 = palinfo1;
					chunk.palinfo2 = palinfo2;
					chunk.palinfo3 = palinfo3;
					chunk.fgcolor  = _wm->findBestColor(palinfo1 & 0xff, palinfo2 & 0xff, palinfo3 & 0xff);

					D(9, "** splitString[: %08x", chunk.fgcolor);
					break;
					}

				case ']': { // \016]  -- setting default color
					s++;

					chunk.palinfo1 = _defaultFormatting.palinfo1;
					chunk.palinfo2 = _defaultFormatting.palinfo2;
					chunk.palinfo3 = _defaultFormatting.palinfo3;
					chunk.fgcolor  = _defaultFormatting.fgcolor;

					D(9, "** splitString]: %08x", chunk.fgcolor);
					break;
					}

				case '*': { // \016*XXsssssss  -- negative indent, XX size, sssss is the string
					s++;

					uint16 len;

					s = readHex(&len, s, 2);

					Common::U32String bullet = Common::U32String(s, len);

					s += len;

					firstLineIndent = -chunk.getFont()->getStringWidth(bullet);

					D(9, "** splitString*: %02x '%s' (%d)", len, bullet.encode().c_str(), firstLineIndent);
					break;
					}

				case 'i': { // \016iXXNNnnnnAAaaaaTTttt -- image, XX% width,
										//          NN, nnnn -- filename len and text
										//          AA, aaaa -- alt len and text
										//          TT, tttt -- text (tooltip) len and text
					s++;

					uint16 len;

					s = readHex(&_text[curLine].picpercent, s, 2);
					s = readHex(&len, s, 2);
					_text[curLine].picfname = Common::U32String(s, len).encode();
					s += len;

					s = readHex(&len, s, 2);
					_text[curLine].picalt = Common::U32String(s, len);
					s += len;

					s = readHex(&len, s, 2);
					_text[curLine].pictitle = Common::U32String(s, len);
					s += len;

					s = readHex(&len, s, 2);
					_text[curLine].picext = preprocessImageExt(Common::U32String(s, len).encode().c_str());
					s += len;

					D(9, "** splitString[i]: %d%% fname: '%s'  alt: '%s'  title: '%s'  ext: '%s'",
						_text[curLine].picpercent,
						_text[curLine].picfname.toString().c_str(), _text[curLine].picalt.encode().c_str(),
						_text[curLine].pictitle.encode().c_str(), _text[curLine].picext.encode().c_str());
					break;
					}

				case 't': { // \016tXXXX -- switch to the requested font id
					s++;

					uint16 fontId;

					s = readHex(&fontId, s, 4);

					chunk.fontId = fontId == 0xffff ? _defaultFormatting.fontId : fontId;

					D(9, "** splitString[t]: fontId: %d", fontId);
					break;
					}

				case 'l': { // \016lLLllll -- link len and text
					s++;

					uint16 len;

					s = readHex(&len, s, 2);
					chunk.link = Common::U32String(s, len);
					s += len;

					D(9, "** splitString[l]: link: %s", chunk.link.c_str());
					break;
					}

				case 'T': { // \016T -- table
					s++;

					char cmd = *s++;

					if (cmd == 'h') { // Header, beginning of the table
						curTextLine->table = new Common::Array<MacTextTableRow>();
						inTable = true;

						D(9, "** splitString[table header]");
					} else if (cmd == 'b') { // Body start
						D(9, "** splitString[body start]");
					} else if (cmd == 'B') { // Body end
						inTable = false;

						D(9, "** splitString[body end]");
						processTable(curLine, _maxWidth);

						continue;
					} else if (cmd == 'r') { // Row
						curTextLine->table->push_back(MacTextTableRow());
						D(9, "** splitString[row]");
					} else if (cmd == 'c') { // Cell start
						uint16 align;
						s = readHex(&align, s, 2);

						curTextLine->table->back().cells.push_back(MacTextCanvas());

						MacTextCanvas *cellCanvas = &curTextLine->table->back().cells.back();
						cellCanvas->_textAlignment = (TextAlign)align;
						cellCanvas->_wm = _wm;
						cellCanvas->_macText = _macText;
						cellCanvas->_maxWidth = -1;
						cellCanvas->_macFontMode = _macFontMode;
						cellCanvas->_tfgcolor = _tfgcolor;
						cellCanvas->_tbgcolor = _tbgcolor;

						D(9, "** splitString[cell start]: align: %d", align);

						D(9, "** splitString[RECURSION start]");

						s = cellCanvas->splitString(s, curLine, _defaultFormatting);

						D(9, "** splitString[RECURSION end]");
					} else if (cmd == 'C') { // Cell end
						D(9, "** splitString[cell end]");

						return s;
					} else {
						error("MacText: Unknown table subcommand (%c)", cmd);
					}
					break;
					}

				default: {
					uint16 fontId, textSlant, fontSize, palinfo1, palinfo2, palinfo3;

					s = readHex(&fontId, s, 4);
					s = readHex(&textSlant, s, 2);
					s = readHex(&fontSize, s, 4);
					s = readHex(&palinfo1, s, 4);
					s = readHex(&palinfo2, s, 4);
					s = readHex(&palinfo3, s, 4);

					chunk.setValues(_wm, fontId, textSlant, fontSize, palinfo1, palinfo2, palinfo3);

					D(9, "** splitString: fontId: %d, textSlant: %d, fontSize: %d, fg: %04x (from %04x %04x %04x)",
							fontId, textSlant, fontSize, chunk.fgcolor, palinfo1, palinfo2, palinfo3);

					// So far, we enforce single font here, though in the future, font size could be altered
					if (!_macFontMode)
						chunk.font = _defaultFormatting.font;
					}
				}
			}

			D(9, "*** splitString: text[%d] indent: %d, fi: %d", curLine, indentSize, firstLineIndent);

			curTextLine->indent = indentSize;
			curTextLine->firstLineIndent = firstLineIndent;

			// Push new formatting
			curTextLine->chunks.push_back(chunk);
		}

		// We avoid adding new lines while in table. Recursive cell rendering
		// has this flag as false (obviously)
		if (inTable)
			continue;

		curTextLine->paragraphEnd = true;
		// if the chunks is empty, which means the line will not be rendered properly
		// so we add a empty string here
		if (curTextLine->chunks.empty()) {
			curTextLine->chunks.push_back(_defaultFormatting);
		}

		if (*s || lineBreakOnLineEnd) {
			// Windows wraps the line after a blank which does not fit, the end of the paragraph is on the next line then
			uint lastChunk = curTextLine->chunks.size() - 1;
			while (lastChunk > 0 && curTextLine->chunks[lastChunk].text.empty())
				lastChunk--;

			const MacFontRun last = curTextLine->chunks[lastChunk];
			if (_wordWrap && _maxWidth > 0 && !last.text.empty() && last.text.lastChar() == ' ' && _wm->_fontMan->isWindowsFont(last.fontId) &&
					getLineWidth(curLine, true) > _maxWidth) {
				MacTextLine emptyLine;
				emptyLine.chunks.push_back(last);
				emptyLine.chunks[0].text.clear();
				emptyLine.indent = indentSize;
				emptyLine.paragraphEnd = true;
				curTextLine->paragraphEnd = false;

				_text.insert_at(++curLine, emptyLine);
				curTextLine = &_text[curLine];
			}

			// Add new line
			D(9, "** splitString: new line");

			curLine++;

			_text.insert_at(curLine, MacTextLine());
			_text[curLine].chunks.push_back(chunk);

			curTextLine = &_text[curLine];

			curTextLine->indent = indentSize;
			curTextLine->firstLineIndent = firstLineIndent;
		}
	}

#if DEBUG
	debugPrint("** splitString");
#endif

	return s;
}


// shortcut: lines below this height aren't drawn, as coordinates have 16 bits. For more, draw only the visible lines
static const int kMaxTextHeight = 32000;

void MacTextCanvas::reallocSurface() {
	// round to closest 10
	//TODO: work out why this rounding doesn't correctly fill the entire width
	//int requiredH = (_text.size() + (_text.size() * 10 + 9) / 10) * lineH

	const int width = MAX<int>(_maxWidth, 0);	// Negative: the text isn't wrapped

	if (!_surface) {
		_surface = new ManagedSurface(width, _textMaxHeight, _wm->_pixelformat);
		_charBoxMask = new ManagedSurface(width, _textMaxHeight, Graphics::PixelFormat::createFormatCLUT8());
		_glyphMask = new ManagedSurface(width, _textMaxHeight, Graphics::PixelFormat::createFormatCLUT8());

		_charBoxMask->clear(0);
		_glyphMask->clear(0);

		return;
	}

	if (_surface->w < width || _surface->h < _textMaxHeight) {
		// realloc surface and copy old content
		ManagedSurface *n = new ManagedSurface(width, _textMaxHeight, _wm->_pixelformat);
		n->clear(_tbgcolor);
		n->blitFrom(*_surface, Common::Point(0, 0));

		delete _surface;
		_surface = n;

		for (ManagedSurface **mask : { &_charBoxMask, &_glyphMask }) {
			n = new ManagedSurface(width, _textMaxHeight, Graphics::PixelFormat::createFormatCLUT8());
			n->clear(0);
			n->simpleBlitFrom(**mask);
			delete *mask;
			*mask = n;
		}
	}
}

void MacTextCanvas::render(int from, int to, ManagedSurface *target, uint32 fillColor, bool bboxesOnly) {
	int w = MIN(_maxWidth, _textMaxWidth);
	ManagedSurface *surface = target ? target : _surface;

	int myFrom = from, myTo = to + 1, delta = 1;

	if (_wm->_language == Common::HE_ISR) {
		myFrom = to;
		myTo = from - 1;
		delta = -1;
	}

	for (int i = myFrom; i != myTo; i += delta) {
		if (!_text[i].picfname.empty()) {
			_imageArchive.setFiltering(false);
			const Surface *image = _imageArchive.getImageSurface(_text[i].picfname, _text[i].charwidth, _text[i].height);
			_imageArchive.setFiltering(true);

			if (image) {
				int xOffset = (_text[i].width - _text[i].charwidth) / 2;
				surface->blitFrom(*image, Common::Point(xOffset, _text[i].y));

				Common::Rect bbox(xOffset, _text[i].y, xOffset + image->w, _text[i].y + image->h);

				D(9, "MacTextCanvas::render: Image %d x %d bbox: %d, %d, %d, %d", image->w, image->h, bbox.left, bbox.top,
						bbox.right, bbox.bottom);
			}

			continue;
		}

		if (_text[i].tableSurface) {
			surface->blitFrom(*_text[i].tableSurface, Common::Point(0, _text[i].y));

			D(9, "MacTextCanvas::render: Table %d x %d at: %d, %d", _text[i].tableSurface->w, _text[i].tableSurface->h, 0, _text[i].y);

			continue;
		}

		int xOffset = getAlignOffset(i) + _text[i].indent + _text[i].firstLineIndent;
		if (!isWindowsLine(i))
			xOffset++;

		int start = 0, end = _text[i].chunks.size();
		if (_wm->_language == Common::HE_ISR) {
			start = _text[i].chunks.size() - 1;
			end = -1;
		}

		int maxAscentForRow = 0;
		for (int j = start; j != end; j += delta) {
			// The style does not count in lines of a fixed height
			const int ascent = _interLinear > 1 ? _text[i].chunks[j].font->getFontAscent() : _text[i].chunks[j].getAscent();
			maxAscentForRow = MAX(maxAscentForRow, ascent);
		}

		// TODO: _canvas._textMaxWidth, when -1, was not rendering ANY text.
		for (int j = start; j != end; j += delta) {
			D(9, "MacTextCanvas::render: line %d[%d] h:%d at %d,%d (%s) fontid: %d fontsize: %d on %dx%d, fgcolor: %08x bgcolor: %08x",
				  i, j, _text[i].height, xOffset, _text[i].y, _text[i].chunks[j].text.encode().c_str(),
				  _text[i].chunks[j].fontId, _text[i].chunks[j].fontSize, _surface->w, _surface->h, _text[i].chunks[j].fgcolor, _tbgcolor);

			if (_text[i].chunks[j].text.empty())
				continue;

			int yOffset = 0;
			if (_text[i].chunks[j].font->getFontAscent() < maxAscentForRow) {
				yOffset = maxAscentForRow - _text[i].chunks[j].font->getFontAscent();
			}

			int x1 = xOffset;

			if (_text[i].chunks[j].plainByteMode()) {
				Common::String str = _text[i].chunks[j].getEncodedText();

				if (!bboxesOnly)
					_text[i].chunks[j].getFont()->drawString(surface, str, xOffset, _text[i].y + yOffset, w, target ? fillColor : _text[i].chunks[j].fgcolor);

				xOffset += _text[i].chunks[j].getFont()->getStringWidth(str);
			} else {
				if (!bboxesOnly) {
					if (_wm->_language == Common::HE_ISR)
						_text[i].chunks[j].getFont()->drawString(surface, convertBiDiU32String(_text[i].chunks[j].text, Common::BIDI_PAR_RTL), xOffset, _text[i].y + yOffset, w, target ? fillColor : _text[i].chunks[j].fgcolor);
					else
						_text[i].chunks[j].getFont()->drawString(surface, convertBiDiU32String(_text[i].chunks[j].text), xOffset, _text[i].y + yOffset, w, target ? fillColor : _text[i].chunks[j].fgcolor);
				}
				xOffset += _text[i].chunks[j].getFont()->getStringWidth(_text[i].chunks[j].text);
			}

			if (!bboxesOnly && (_text[i].chunks[j].textSlant & kMacFontUnderline) && _wm->_fontMan->isWindowsFont(_text[i].chunks[j].fontId)) {
				int offset, thickness;
				_text[i].chunks[j].getFont()->getUnderline(offset, thickness);

				const int top = _text[i].y + maxAscentForRow + offset;
				surface->fillRect(Common::Rect(x1, top, xOffset, top + thickness), target ? fillColor : _text[i].chunks[j].fgcolor);
			}

			if (bboxesOnly) {
				Common::Rect bbox(x1, _text[i].y + yOffset, xOffset, _text[i].y + yOffset + _text[i].chunks[j].font->getFontHeight());
				surface->fillRect(bbox, 0xff);
			}
		}
	}
}

void MacTextCanvas::render(int from, int to) {
	if (_text.empty())
		return;

	reallocSurface();

	from = MAX<int>(0, from);
	to = MIN<int>(to, _text.size() - 1);

	while (to >= from && _text[to].y + getLineHeight(to) > kMaxTextHeight)
		to--;
	if (to < from)
		return;

	// Clear the screen
	_surface->fillRect(Common::Rect(0, _text[from].y, _surface->w, _text[to].y + getLineHeight(to)), _tbgcolor);

	render(from, to, _glyphMask, 0xff);
	render(from, to, _charBoxMask, 0xff, true);
	render(from, to, nullptr);

	debugPrint("MacTextCanvas::render");
}

int getStringMaxWordWidth(MacFontRun &format, const Common::U32String &str) {
	if (str.empty())
		return 0;

	if (format.plainByteMode()) {
		Common::StringTokenizer tok(Common::convertFromU32String(str, format.getEncoding()));
		int maxW = 0;

		while (!tok.empty()) {
			int w = format.getFont()->getStringWidth(tok.nextToken());

			maxW = MAX(maxW, w);
		}

		return maxW;
	} else {
		Common::U32StringTokenizer tok(str);
		int maxW = 0;

		while (!tok.empty()) {
			int w = format.getFont()->getStringWidth(tok.nextToken());

			maxW = MAX(maxW, w);
		}

		return maxW;
	}
}

void MacTextCanvas::parsePicExt(const Common::U32String &ext, uint16 &wOut, uint16 &hOut, int defpercent) {
	const Common::U32String::value_type *s = ext.c_str();

	D(9, "P: %s", ext.encode().c_str());

	// wwwwWhhhhHmmmmM
	// 0123456789

	bool useDefault = false;

	if (ext.size() == 15 && s[4] != ' ' && s[9] != ' ' && s[4] != s[9])  {
		warning("MacTextCanvas: Non-matching dimension unitss in image extension: '%s'", ext.encode().c_str());

		useDefault = true;
	}

	// if it is empty or without dimensions, use default width percrent
	if (useDefault || ext.size() < 15 || (s[4] == ' ' && s[9] == ' ' && s[14] == ' ')) {
		float ratio = _maxWidth * defpercent / 100.0 / (float)wOut;

		wOut = wOut * ratio;
		hOut = hOut * ratio;

		return;
	}

	uint16 w;
	uint16 h;
	uint16 maxw;
	char maxwu;

	(void)readHex(&w, s, 4);
	(void)readHex(&h, &s[5], 4);
	(void)readHex(&maxw, &s[10], 4);
	maxwu = s[14];

	D(9, "w: %d%c h: %d%c maxw: %d%c", w, s[4], h, s[9], maxw, s[14]);

	if (s[9] == '%') {
		warning("MacTextCanvas: image height in %% is not supported");
		h = 0;
	}

	float ratio = 1.0;

	// Percent of the total width
	if (s[4] == '%' || s[5] == '%') {
		ratio = _maxWidth * w / 100.0 / (float)wOut;
		wOut = wOut * ratio;
    	hOut = hOut * ratio;

	// Size in em (font height) units
	} else if (s[4] == 'm' || s[5] == 'm') {
		int em = _defaultFormatting.fontSize;
		D(9, "em: %d", em);
		if (w != 0 && h != 0) {
			wOut = em * w;
			hOut = em * h;

		} else if (w != 0) {
			ratio = em * w / (float)wOut;
			wOut = wOut * ratio;
			hOut = hOut * ratio;

		} else {
			ratio = em * h / (float)hOut;
			wOut = wOut * ratio;
			hOut = hOut * ratio;
		}

	// Size in pixels
	} else if (s[4] == 'p' || s[5] == 'p') {
		if (w != 0 && h != 0) {
			wOut = w;
			hOut = h;

		} else if (w != 0) {
			ratio = w / (float)wOut;
			wOut = wOut * ratio;
			hOut = hOut * ratio;

		} else {
			ratio = h / (float)hOut;
			wOut = wOut * ratio;
			hOut = hOut * ratio;
		}

	} else {
		error("MacTextCanvas: malformed image extension '%s", ext.encode().c_str());
	}

	D(9, "ratio is %f", ratio);

	if (maxw > 0 && maxwu != ' ') {
		int maxWidthPixels = 0;

		if (maxwu == '%') {
			maxWidthPixels = _maxWidth * maxw / 100;

		} else if (maxwu == 'm') {
			int em = _defaultFormatting.fontSize;
			maxWidthPixels = em * maxw;

		} else if (maxwu == 'p') {
			maxWidthPixels = maxw;

		} else {
			warning("MacTextCanvas: unknown max width unit '%c' in image extension '%s'", maxwu, ext.encode().c_str());
		}

		if (maxWidthPixels > 0 && wOut > maxWidthPixels) {
			float clampRatio = maxWidthPixels / (float)wOut;

			D(9, "Clamping image width from %d to %d (ratio %f)", wOut, maxWidthPixels, clampRatio);

			wOut = maxWidthPixels;
			hOut = hOut * clampRatio;
		}
	}

	D(9, "Final dimensions: %d x %d", wOut, hOut);
}

int MacTextCanvas::getLineWidth(int lineNum, bool enforce, int col) {
	if ((uint)lineNum >= _text.size())
		return 0;

	MacTextLine *line = &_text[lineNum];

	if (line->width != -1 && !enforce && col == -1)
		return line->width;

	if (!line->picfname.empty()) {
		const Surface *image = _imageArchive.getImageSurface(line->picfname);

		if (image) {
			line->width = _maxWidth;

			uint16 w = image->w, h = image->h;

			parsePicExt(line->picext, w, h, line->picpercent);
			line->charwidth = w;
			line->height = h;
		} else {
			line->width = _maxWidth;
			line->height = 1;
			line->charwidth = 1;
		}

		return line->width;
	}

	if (line->table) {
		line->width = _maxWidth;
		line->height = line->tableSurface->h;
		line->charwidth = _maxWidth;

		return line->width;
	}

	int width = line->indent + line->firstLineIndent;
	int height = 0;
	int charwidth = 0;
	int minWidth = 0;
	bool firstWord = true;

	for (uint i = 0; i < line->chunks.size(); i++) {
		if (enforce && _macFontMode)
			line->chunks[i].font = nullptr;

		if (col >= 0) {
			if (col >= (int)line->chunks[i].text.size()) {
				col -= line->chunks[i].text.size();
			} else {
				Common::U32String tmp = line->chunks[i].text.substr(0, col);

				width += getStringWidth(line->chunks[i], tmp);

				return width;
			}
		}

		if (!line->chunks[i].text.empty()) {
			int w = getStringWidth(line->chunks[i], line->chunks[i].text);
			int mW = getStringMaxWordWidth(line->chunks[i], line->chunks[i].text);

			if (firstWord) {
				minWidth = mW + width; // Take indent into account
				firstWord = false;
			} else {
				minWidth = MAX(minWidth, mW);
			}
			width += w;
			charwidth += line->chunks[i].text.size();
		}

		height = MAX(height, line->chunks[i].getLineHeight());
	}

	line->width = width;
	line->minWidth = minWidth;
	line->height = height;
	line->charwidth = charwidth;

	return width;
}

int MacTextCanvas::getLineCharWidth(int line, bool enforce) {
	if ((uint)line >= _text.size())
		return 0;

	if (_text[line].charwidth != -1 && !enforce)
		return _text[line].charwidth;

	int width = 0;

	for (uint i = 0; i < _text[line].chunks.size(); i++) {
		if (!_text[line].chunks[i].text.empty())
			width += _text[line].chunks[i].text.size();
	}

	_text[line].charwidth = width;

	return width;
}

// With the character that ends the line, which is not a part of its chunks
int MacTextCanvas::getLineLength(int line) {
	bool hasEnd = line + 1 < (int)_text.size() && (_text[line].paragraphEnd || !_text[line].wordContinuation);
	return getLineCharWidth(line) + (hasEnd ? 1 : 0);
}

bool MacTextCanvas::isWindowsLine(int line) {
	return !_text[line].chunks.empty() && _wm->_fontMan->isWindowsFont(_text[line].firstChunk().fontId);
}

int MacTextCanvas::getLineHeight(int line) {
	if ((uint)line >= _text.size())
		return 0;

	(void)getLineWidth(line); // This calculates height also

	return _interLinear > 1 ? _interLinear : _text[line].height;
}

void MacTextCanvas::recalcDims() {
	if (_text.empty())
		return;

	int y = 0;
	_textMaxWidth = 0;

	for (uint i = 0; i < _text.size(); i++) {
		_text[i].y = y;

		// We must calculate width first, because it enforces
		// the computation. Calling Height() will return cached value!
		_textMaxWidth = MAX(_textMaxWidth, getLineWidth(i, true));
		y += getLineHeight(i);
	}

	_textMaxHeight = MIN<int>(y, kMaxTextHeight);
}

int MacTextCanvas::getAlignOffset(int row) {
	int alignOffset = 0;
	if (_textAlignment == kTextAlignRight) {
		int width = getLineWidth(row);

		// On the Mac, the blanks at the end of the line do not count
		if (!isWindowsLine(row)) {
			width++;

			Common::Array<MacFontRun> &chunks = _text[row].chunks;
			bool blank = true;
			for (int i = chunks.size() - 1; i >= 0 && blank; i--) {
				for (int j = chunks[i].text.size() - 1; j >= 0 && blank; j--) {
					blank = chunks[i].text[j] == ' ';
					if (blank)
						width -= chunks[i].getFont()->getCharWidth(' ');
				}
			}
		}

		alignOffset = MAX<int>(0, _maxWidth - width);
	} else if (_textAlignment == kTextAlignCenter) {
		int width = getLineWidth(row);
		const MacTextLine &line = _text[row];

		// The space where the line was wrapped is not in our text, but it counts
		if (row + 1 < (int)_text.size() && !line.paragraphEnd && !line.wordContinuation)
			width += _text[row].lastChunk().getFont()->getCharWidth(' ');

		for (auto &chunk : _text[row].chunks)
			width += getOverhang(chunk);

		// Text starts one pixel to the right, see render()
		// and the trailing blanks may leave the area on both sides
		alignOffset = isWindowsLine(row) ? (_maxWidth - width) / 2 : ((_maxWidth - width + 1) >> 1) - 1;
	}
	return alignOffset;
}

// If adjacent chunks have same format, then skip the format definition
// This happens when a long paragraph is split into several lines
#define ADDFORMATTING()                                                                      \
	if (formatted) {                                                                         \
		formatting = Common::U32String(_text[i].chunks[chunk].toString()); \
		if (formatting != prevformatting) {                                                  \
			res += formatting;                                                               \
			prevformatting = formatting;                                                     \
		}                                                                                    \
	}

Common::U32String MacTextCanvas::getTextChunk(int startRow, int startCol, int endRow, int endCol, bool formatted, bool newlines) {
	Common::U32String res("");

	if (endRow == -1)
		endRow = _text.size() - 1;

	if (endCol == -1)
		endCol = getLineCharWidth(endRow);
	if (_text.empty()) {
		return res;
	}

	startRow = CLIP(startRow, 0, (int)_text.size() - 1);
	endRow = CLIP(endRow, 0, (int)_text.size() - 1);

	// Whether the last line is requested with the character that ends it
	const bool withEnd = endCol > getLineCharWidth(endRow) && getLineLength(endRow) > getLineCharWidth(endRow);
	Common::U32String formatting(""), prevformatting("");

	for (int i = startRow; i <= endRow; i++) {
		// We requested only part of one line
		if (i == startRow && i == endRow) {
			for (uint chunk = 0; chunk < _text[i].chunks.size(); chunk++) {
				if (_text[i].chunks[chunk].text.empty()) {
					// skip empty chunks, but keep them formatted,
					// a text input box needs to keep the formatting even when all text is removed.
					ADDFORMATTING();
					continue;
				}

				Common::U32String nextChunk;
				if (startCol <= 0) {
					if (endCol >= (int)_text[i].chunks[chunk].text.size()) {
						nextChunk = _text[i].chunks[chunk].text;
					} else {
						nextChunk = _text[i].chunks[chunk].text.substr(0, endCol);
					}
				} else if ((int)_text[i].chunks[chunk].text.size() > startCol) {
					nextChunk = _text[i].chunks[chunk].text.substr(startCol, endCol - startCol);
				}

				if (!nextChunk.empty()) {
					ADDFORMATTING();
					res += nextChunk;
					if (debugLevelSet(5)) {
						debugN(5, "MacTextCanvas::getTextChunk: row %d, startCol %d, endCol %d - %s\n", i, startCol, endCol, nextChunk.encode().c_str());
					}
				}

				startCol -= _text[i].chunks[chunk].text.size();
				endCol -= _text[i].chunks[chunk].text.size();

				if (endCol <= 0)
					break;
			}
		// We are at the top line and it is not completely requested
		} else if (i == startRow && startCol != 0) {
			for (uint chunk = 0; chunk < _text[i].chunks.size(); chunk++) {
				if (_text[i].chunks[chunk].text.empty()) // skip empty chunks
					continue;

				Common::U32String nextChunk;

				if (startCol <= 0) {
					nextChunk = _text[i].chunks[chunk].text;
				} else if ((int)_text[i].chunks[chunk].text.size() > startCol) {
					nextChunk = _text[i].chunks[chunk].text.substr(startCol);
				}

				if (!nextChunk.empty()) {
					ADDFORMATTING();
					res += nextChunk;
					if (debugLevelSet(5)) {
						debugN(5, "MacTextCanvas::getTextChunk: (topline) row %d, startCol %d, endCol %d - %s\n", i, startCol, endCol, nextChunk.encode().c_str());
					}
				}

				startCol -= _text[i].chunks[chunk].text.size();
			}
			if (newlines && _text[i].paragraphEnd)
				res += '\n';
			else if (!_text[i].paragraphEnd && !_text[i].wordContinuation)
				res += ' '; // The line was wrapped here

		// We are at the end row, and it could be not completely requested
		} else if (i == endRow) {
			for (uint chunk = 0; chunk < _text[i].chunks.size(); chunk++) {
				if (_text[i].chunks[chunk].text.empty()) // skip empty chunks
					continue;

				Common::U32String nextChunk;

				if (endCol >= (int)_text[i].chunks[chunk].text.size()) {
					nextChunk = _text[i].chunks[chunk].text;
				} else {
					nextChunk = _text[i].chunks[chunk].text.substr(0, endCol);
				}

				if (!nextChunk.empty()) {
					ADDFORMATTING();
					res += nextChunk;
					if (debugLevelSet(5)) {
						debugN(5, "MacTextCanvas::getTextChunk: (endline) row %d, startCol %d, endCol %d - %s\n", i, startCol, endCol, nextChunk.encode().c_str());
					}
				}

				endCol -= _text[i].chunks[chunk].text.size();

				if (endCol <= 0)
					break;
			}
		// We are in the middle of requested range, pass whole line
		} else {
			for (uint chunk = 0; chunk < _text[i].chunks.size(); chunk++) {
				if (_text[i].chunks[chunk].text.empty()) // skip empty chunks
					continue;

				ADDFORMATTING();
				res += _text[i].chunks[chunk].text;
				if (debugLevelSet(5)) {
					debugN(5, "MacTextCanvas::getTextChunk: (midline) row %d, startCol %d, endCol %d - %s\n", i, startCol, endCol, _text[i].chunks[chunk].text.encode().c_str());
				}
			}

			if (newlines && _text[i].paragraphEnd)
				res += '\n';
			else if (!_text[i].paragraphEnd && !_text[i].wordContinuation)
				res += ' '; // The line was wrapped here
		}
	}

	if (withEnd)
		res += Common::U32String(_text[endRow].paragraphEnd ? (newlines ? "\n" : "") : " ");

	return res;
}

void MacTextCanvas::reshuffleParagraph(int *row, int *col, MacFontRun &defaultFormatting) {
	_defaultFormatting = defaultFormatting;

	// First, we looking for the paragraph start and end
	int start = *row, end = *row;

	// Since one previous line could be affected, compute it
	if (start && !_text[start - 1].paragraphEnd)
		start--;

	// Find end of the paragraph
	while (end < (int)_text.size() - 1 && !_text[end].paragraphEnd)
		end++;

	// Get character pos within paragraph
	int ppos = 0;

	for (int i = start; i < *row; i++)
		ppos += getLineLength(i);

	ppos += *col;

	bool paragraphEnd = _text[end].paragraphEnd;

#if DEBUG
	D(9, "MacTextCanvas::reshuffleParagraph: ppos: %d, start: %d, end: %d", ppos, start, end);
	debugPrint("MacTextCanvas::reshuffleParagraph(1)");
#endif

	// Assemble all chunks to chop, combining the matching ones
	Common::Array<MacFontRun> chunks;

	for (int i = start; i <= end; i++) {
		for (auto &ch : _text[i].chunks) {
			if (!chunks.size()) {
				chunks.push_back(ch);
			} else {
				if (chunks.back().equals(ch))
					chunks.back().text += ch.text;
				else
					chunks.push_back(ch);
			}
		}

		if (i != end && !_text[i].wordContinuation)
			chunks.back().text += ' ';
	}

#if DEBUG
	D(9, "Chunks: ");
	for (auto &ch : chunks)
		ch.debugPrint();

	D(9, "");
#endif

	int curLine = start;
	int indent = _text[curLine].indent;
	int firstLineIndent = _text[curLine].firstLineIndent;

	// Remove paragraph from the text
	for (int i = start; i <= end; i++) {
		_text.remove_at(start);
	}

#if DEBUG
	debugPrint("MacTextCanvas::reshuffleParagraph(2)");
#endif

	// And now read it
	D(9, "start %d end %d", start, end);

	_text.insert_at(curLine, MacTextLine());
	_text[curLine].indent = indent;
	_text[curLine].firstLineIndent = firstLineIndent;

	for (auto &ch : chunks) {
		_text[curLine].chunks.push_back(ch);
		_text[curLine].chunks.back().text.clear(); // We wil add it later
		chopChunk(ch.text, &curLine, indent, _maxWidth);
	}

#if DEBUG
	debugPrint("MacTextCanvas::reshuffleParagraph(3)");
	D(9, "Chunks: ");
	for (auto &ch : _text[curLine].chunks)
		ch.debugPrint();

	D(9, "");
#endif


	// Restore the paragraph marker
	_text[curLine].paragraphEnd = paragraphEnd;

	// Find new pos within paragraph after reshuffling
	*row = start;

	while (ppos > getLineCharWidth(*row, true)) {
		if (*row == (int)_text.size() - 1) {
			ppos = getLineCharWidth(*row);
			break;
		}

		ppos -= getLineLength(*row);
		(*row)++;
	}
	*col = ppos;
}

void MacTextCanvas::setMaxWidth(int maxWidth, MacFontRun &defaultFormatting) {
	if (maxWidth == _maxWidth)
		return;

	if (maxWidth < 0) {
		warning("MacTextCanvas::setMaxWidth(): trying to set maxWidth to %d", maxWidth);
		return;
	}

	_defaultFormatting = defaultFormatting;

	_maxWidth = maxWidth;

	int row, col = 0;

	for (uint i = 0; i < _text.size(); i++) {
		row = i;

		if (_text[i].table) {
			processTable(i, maxWidth);
			continue;
		}

		reshuffleParagraph(&row, &col, _defaultFormatting);

		while (i < _text.size() - 1 && !_text[i].paragraphEnd)
			i++;
	}
}

void MacTextCanvas::processTable(int line, int maxWidth) {
	Common::Array<MacTextTableRow> *table = _text[line].table;
	uint numCols = table->front().cells.size();
	uint numRows = table->size();
	Common::Array<int> maxW(numCols), maxL(numCols), colW(numCols), rowH(numRows);
	Common::Array<bool> flex(numCols), wrap(numCols);

	int width = maxWidth * 0.9;
	int gutter = 10;

	// Compute column widths, both minimal and maximal
	for (auto &row : *table) {
		int i = 0;
		for (auto &cell : row.cells) {
			int cW = 0, cL = 0;
			for (uint l = 0; l < cell._text.size(); l++) {
				(void)cell.getLineWidth(l); // calculate it

				cW = MAX(cW, cell._text[l].width);
				cL = MAX(cL, cell._text[l].minWidth);
			}

			maxW[i] = MAX(maxW[i], cW);
			maxL[i] = MAX(maxL[i], cL);

			i++;
		}
	}

	for (uint i = 0; i < numCols; i++) {
		D(8, "cell #%d: width range: %d - %d", i, maxL[i], maxW[i]);

		wrap[i] = (maxW[i] != maxL[i]);
	}

	int left = width - (numCols - 1) * gutter;
	int avg = left / numCols;
	int nflex = 0;

	// determine whether columns should be flexible and assign
	// width of non-flexible cells
	for (uint i = 0; i < numCols; i++) {
		flex[i] = (maxW[i] > 2 * avg);
		if (flex[i]) {
			nflex++;
		} else {
			colW[i] = maxW[i];
			left -= colW[i];
		}
	}

	// if there is not enough space, make columns that could
	// be word-wrapped flexible, too
	if (left < nflex * avg) {
		for (uint i = 0; i < numCols; i++) {
			if (!flex[i] && wrap[i]) {
				left += colW[i];
				colW[i] = 0;
				flex[i] = true;
				nflex += 1;
			}
		}
	}

	// Calculate weights for flexible columns. The max width
	// is capped at the page width to treat columns that have to
	// be wrapped more or less equal
	int tot = 0;
	for (uint i = 0; i < numCols; i++) {
		if (flex[i]) {
			maxW[i] = MIN(maxW[i], width);
			tot += maxW[i];
		}
	}

	// Now assign the actual width for flexible columns. Make
	// sure that it is at least as long as the longest word length
	for (uint i = 0; i < numCols; i++) {
		if (flex[i]) {
			colW[i] = left * maxW[i] / tot;
			colW[i] = MAX(colW[i], maxL[i]);
			left -= colW[i];
		}
	}

	for (uint i = 0; i < numCols; i++) {
		D(8, "Table cell #%d: width: %d", i, colW[i]);
	}

	int r = 0;
	for (auto &row : *table) {
		int c = 0;
		rowH[r] = 0;
		for (auto &cell : row.cells) {
			cell.setMaxWidth(colW[c], _defaultFormatting);

			cell.recalcDims();
			cell.reallocSurface();
			cell._surface->clear(_tbgcolor);
			cell.render(0, cell._text.size());

			rowH[r] = MAX(rowH[r], cell._textMaxHeight);

			c++;
		}

		r++;
	}

	int tW = 1, tH = 1;
	for (uint i = 0; i < table->size(); i++)
		tH += rowH[i] + gutter * 2 + 1;

	for (uint i = 0; i < table->front().cells.size(); i++)
		tW += colW[i] + gutter * 2 + 1;

	ManagedSurface *surf = new ManagedSurface(tW, tH, _wm->_pixelformat);
	_text[line].tableSurface = surf;
	_text[line].height = tH;
	_text[line].width = tW;
	surf->clear(_tbgcolor);

	surf->hLine(0, 0, tW, _tfgcolor);
	surf->vLine(0, 0, tH, _tfgcolor);

	int y = 1;
	for (uint i = 0; i < table->size(); i++) {
		y += gutter * 2 + rowH[i];
		surf->hLine(0, y, tW, _tfgcolor);
		y++;
	}

	int x = 1;
	for (uint i = 0; i < table->front().cells.size(); i++) {
		x += gutter * 2 + colW[i];
		surf->vLine(x, 0, tH, _tfgcolor);
		x++;
	}

	r = 0;
	y = 1 + gutter;
	for (auto &row : *table) {
		int c = 0;
		x = 1 + gutter;
		for (auto &cell : row.cells) {
			surf->blitFrom(*cell._surface, Common::Point(x, y));
			x += gutter * 2 + 1 + colW[c];
			c++;
		}
		y += gutter * 2 + 1 + rowH[r];
		r++;
	}
}

void MacFontRun::debugPrint() {
	DN(8, "{%d}[%d (%d)] \"%s\" ", text.size(), fontId, textSlant, Common::toPrintable(text.encode()).c_str());
}

void MacTextCanvas::debugPrint(const char *prefix) {
	for (uint i = 0; i < _text.size(); i++) {
		if (prefix)
			DN(8, "%s: ", prefix);
		DN(8, "%2d, %c %c fi: %d, i: %d ", i, _text[i].paragraphEnd ? '$' : '.', _text[i].table ? 'T' : ' ',
					_text[i].firstLineIndent, _text[i].indent);

		for (uint j = 0; j < _text[i].chunks.size(); j++)
			_text[i].chunks[j].debugPrint();

		DN(8, "\n");
	}

	if (prefix)
		DN(8, "%s: ", prefix);
	D(8, "[done]");
}

} // End of namespace Graphics
