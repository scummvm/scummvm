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

#include "common/stream.h"
#include "common/textconsole.h"

#include "blueice/blueice.h"

namespace BlueIce {

// Glyph advance widths, indexed by font glyph (local table of the original text_print)
static const int16 kCharWidths[128] = {
	 8,  8,  6,  7,  7,  7,  7,  5,  6,  6,  6,  5,  5,  5,  9,  9,
	 8,  8,  8,  6,  6,  6,  8,  8,  6,  9,  9,  5,  6,  8,  8, 10,
	 4,  3,  6,  6,  5, 10,  9,  3,  5,  5, 11, 11,  3,  7,  3,  8,
	 6,  5,  6,  6,  7,  6,  6,  6,  6,  6,  3,  3, 11, 11,  6,  6,
	 9,  9,  8,  8,  9,  8,  8,  9, 10,  5,  7, 10,  8, 12, 10,  9,
	 8,  9,  8,  7,  9,  9,  9, 13,  9,  9,  8, 11, 11, 11, 11, 11,
	 7,  7,  6,  5,  7,  6,  6,  7,  7,  5,  4,  8,  5, 11,  8,  6,
	 6,  7,  6,  5,  5,  8,  6,  9,  7,  7,  6, 11, 11, 11, 11,  0
};

// Text shapes: left indent of each line (local table of the original text_print).
// 1 is a circle, 2 leaves room for the drop-cap letter on the first 6 lines.
// The last entry of shapes 2 and 3 is not initialised by the original (0 here).
static const int kTextShapeCount = 6;
static const int kTextShapeLines = 30;
static const int16 kTextShapes[kTextShapeCount * kTextShapeLines] = {
	// 0
	  0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
	  0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
	// 1
	104,  76,  57,  39,  26,  17,   9,   3,   1,   0,   1,   3,   9,  17,  26,
	 39,  57,  76, 104, 140, 194,   0,   0,   0,   0,   0,   0,   0,   0,   0,
	// 2
	140, 140, 140, 140, 140, 140,  20,  20,  20,  20,  20,  20,  20,  20,  20,
	 20,  20,  20,  20,  20,  20,  20,  20,  20,  20,  20,  20,  20,   0,   0,
	// 3
	 60,  60,  60,  60,  60,  60,  60,  60,  60,  60,  60,  60,  60,  60,  60,
	 60,  60,  60,  60,  60,  60,  60,  60,  60,  60,  60,  60,  60,   0,   0,
	// 4
	100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
	100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
	// 5
	110, 110, 110, 110, 110, 110, 110, 110, 110, 110, 110, 110, 110, 110, 110,
	110, 110, 110, 110, 110, 110, 110, 110, 110, 110, 110, 110, 110, 110, 110
};

static const int16 kTextLineHeight = 15;

// Indent of a line. The original reads past the table when a text has too many lines.
static int16 textIndent(int16 shape, int16 line) {
	int idx = shape * kTextShapeLines + line;
	if (idx < 0 || idx >= kTextShapeCount * kTextShapeLines) {
		warning("textIndent: shape %d line %d out of range", shape, line);
		return 0;
	}
	return kTextShapes[idx];
}

// Right edge of a line: 570, minus the indent unless the indent is 140
static int16 textRightLimit(int16 shape, int16 line, int16 xOffset) {
	int16 indent = textIndent(shape, line);
	if (indent == 140)
		return 570;
	return xOffset + 570 - indent;
}

// Original rik_decrypt: XOR stream, the key byte is the running sum of the key characters.
void BlueIceEngine::rikDecrypt(byte *buf, const char *key, int32 len) {
	int keyLen = strlen(key);
	byte k = 0;
	for (int i = 0; i < keyLen; i++)
		k += (byte)key[i];

	int keyPos = 0;
	for (int32 i = 0; i < len; i++) {
		buf[i] ^= k;
		keyPos++;
		if (keyPos == keyLen)
			keyPos = 0;
		k += (byte)key[keyPos];
	}
}

// Original WinMain: all.rik (language folder) is read whole, decrypted, and split in sections.
// The original buffer is not NUL terminated.
void BlueIceEngine::loadAllText() {
	Common::SeekableReadStream *file = openLang("all.rik");
	if (!file)
		error("Can't open text file");

	int32 size = file->size();
	_allText = new char[size + 1];
	file->read(_allText, size);
	_allText[size] = 0;
	delete file;

	rikDecrypt((byte *)_allText, "nipples", size);

	static const char *const sectionNames[kTextSectionCount] = {
		"#STORY", "#RULES", "#THOUGHTS", "#BOOKS", "#MISC", "#INFO", "#CHARACTERS"
	};
	for (int i = 0; i < kTextSectionCount; i++) {
		_txtSections[i] = strstr(_allText, sectionNames[i]);
		if (!_txtSections[i])
			error("loadAllText: section %s not found", sectionNames[i]);
	}
}

// Original text_getEntry: copies entry n of a section into _textBuf. Entries start with '#',
// the character before the next '#' (end of line) is dropped.
void BlueIceEngine::textGetEntry(TextSection section, int16 n) {
	const char *p = strchr(_txtSections[section] + 1, '#');
	for (int16 i = 0; i < n && p; i++)
		p = strchr(p + 1, '#');

	// Original textBuf_clear
	memset(_textBuf, 0, sizeof(_textBuf));

	// The original does not check for a missing entry
	if (!p) {
		warning("textGetEntry: section %d has no entry %d", section, n);
		return;
	}

	int len = (int)strcspn(p + 1, "#") - 1;
	if (len > 0)
		strncpy(_textBuf, p + 1, MIN(len, kTextBufSize - 1));
}

// Original text_remapChar: ANSI characters to font glyphs
byte BlueIceEngine::textRemapChar(byte c) {
	switch (c) {
	case 10:
		c = ' ';
		break;
	case 141:
		c = '$';
		break;
	case 160:
		c = '`';
		break;
	case 161:
	case 162:
	case 163:
	case 164:
	case 165:
		c = c - 161 + 0x1B;
		break;
	case 168:
		c = 0x11;
		break;
	case 181:
		c = '&';
		break;
	case 225:
		c = '@';
		break;
	default:
		break;
	}
	return c & 0x7F;
}

// Original font_drawChar: 16x16 glyph, colour 0 transparent. '\r' uses glyph 0x7F, '"' uses
// glyph '#' (opening quote) and '"' (closing quote) alternately.
void BlueIceEngine::fontDrawChar(byte c, int16 x, int16 y) {
	if (c == '\r')
		c = 0x7F;

	if (c == '"') {
		if (!_quoteToggle) {
			_quoteToggle = true;
			c = '#';
		} else {
			_quoteToggle = false;
		}
	}

	spriteDrawSaveBg(_fontData + c * 256, x, y, 16, 16, nullptr);
}

// Original text_print: word-wrapped text inside a shape (see kTextShapes).
// setX == 0 keeps the current position, y == 0 keeps the current line.
// maxChars == 0 means no limit. A new paragraph ('\r') starts at indent + 70, a wrapped line at
// indent + 64.
void BlueIceEngine::textPrint(const char *text, int16 setX, int16 y, int16 maxChars, int16 shape, int16 xOffset) {
	int16 line = 0;
	_quoteToggle = false;

	int16 rightLimit = textRightLimit(shape, line, xOffset);
	if (setX)
		_textX = textIndent(shape, line) + xOffset + 70;
	if (y)
		_textY = y;

	const byte *p = (const byte *)text;
	do {
		// Measure the next word (it starts with its leading space)
		const byte *wordStart = p;
		int16 countAtStart = maxChars;
		int16 width = 0;
		do {
			width += kCharWidths[textRemapChar(*p++)];
			maxChars--;
		} while (*p != ' ' && *p != 0 && maxChars != 0 && *p != '\r');

		if (_textX + width > rightLimit) {
			line++;
			_textX = textIndent(shape, line) + xOffset + 64;
			_textY += kTextLineHeight;
			rightLimit = textRightLimit(shape, line, xOffset);
		}

		// Draw it
		p = wordStart;
		maxChars = countAtStart;
		do {
			byte c = textRemapChar(*p++);
			fontDrawChar(c, _textX, _textY);
			_textX += kCharWidths[c];

			if (c == '\r') {
				line++;
				_textX = textIndent(shape, line) + xOffset + 70;
				_textY += kTextLineHeight;
				rightLimit = textRightLimit(shape, line, xOffset);
			}

			maxChars--;
		} while (*p != ' ' && *p != 0 && maxChars != 0);
	} while (*p != 0 && maxChars != 0);
}

// Original text_printEntry: the extra #MISC entries that follow text entry 'entry' of a display
// action, when their condition holds, printed after it (shape 4)
void BlueIceEngine::textPrintEntry(int16 entry) {
	for (int i = 0; i < kRoomTextCount; i++) {
		const RoomText &t = kRoomTexts[i];
		if (t.entry != entry)
			continue;
		if (t.reqFlag != kNone && !_flags[t.reqFlag])
			continue;
		if (t.var != kNone && _vars[t.var] != t.value)
			continue;
		textGetEntry(kTextMisc, t.miscText);
		textPrint(_textBuf, 0, 0, 0, 4, 0);
	}
}

// Original screen_showPictureText: a full screen picture with one text entry printed on it,
// and optionally an IMG sprite.
void BlueIceEngine::screenShowPictureText(TextSection section, const char *name, int16 entry, int16 shape, int16 xOffset,
                                          const char *imgName, int16 imgX, int16 imgY) {
	fi1LoadScreen(name, 240, 0, 0, false, false);
	// The original does not pass img_loadDraw's update flag here
	if (imgName)
		imgLoadDraw(imgName, imgX, imgY, false);

	textGetEntry(section, entry);
	textPrint(_textBuf, 60, 49, 0, shape, xOffset);

	screenUpdateAll();
	screenSetPalette(_fi1Palette, 240);
}

// Original screen_showPointerInfo: a picture and the #INFO entry of a pointer (pointers 0..40
// have entries 0..40, the info pointer 99 has entry 41, other values give entry 0)
void BlueIceEngine::screenShowPointerInfo(const char *name, int16 pointer, int16 shape, int16 xOffset, int16 y) {
	fi1LoadScreen(name, 240, 0, 0, false, false);

	int16 entry = 0;
	if (pointer >= 0 && pointer <= 40)
		entry = pointer;
	else if (pointer == kPointerInfo)
		entry = 41;
	textGetEntry(kTextInfo, entry);
	textPrint(_textBuf, 60, y, 0, shape, xOffset);

	screenUpdateAll();
	screenSetPalette(_fi1Palette, 240);
}

// Original screen_showRule: a full screen picture with entry n of #RULES
void BlueIceEngine::screenShowRule(const char *name, int16 n, int16 shape, int16 xOffset, int16 y) {
	fi1LoadScreen(name, 240, 0, 0, false, false);
	textGetEntry(kTextRules, n);
	textPrint(_textBuf, 60, y, 0, shape, xOffset);

	screenUpdateAll();
	screenSetPalette(_fi1Palette, 240);
}

} // End of namespace BlueIce
