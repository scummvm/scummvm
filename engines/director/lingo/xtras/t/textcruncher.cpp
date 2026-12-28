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
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/t/textcruncher.h"

/**************************************************
 *
 * USED IN:
 * Nothing known, Director 5 for Windows came with it
 *
 **************************************************/

/*
-- xtra TextCruncher
   -- Rapid Text-Handling Xtra for Macromedia Director
     -- By Yair Sageev

* SetPosition integer -- set position in chunk for start of search
* GetPosition         -- Returns position in chunk where search will start
* SetCaseSensitivity integer isCaseSensitive -- 1 matches case, 0 ignores case

-- _________________________SEARCHING____________________________
* FindFirst    string sourceString, string findString     -- Find first occurrence
* FindNext     string sourceString, string findString     -- Find next occurrence
* FindPrevious string sourceString, string findString     -- Find previous occurrence
* FindAll      string sourceString, string findString     -- Find all occurrences

-- _________________________REPLACING____________________________
* ReplaceFirst string, string, string       -- Replace first occurrence
* ReplaceNext  string, string, string       -- Replace next occurrence
* ReplaceAll   string, string, string       -- Replace all occurrences

--_____________________CASE CONVERSION________________________
* ToUpperCase string -- Uppercase the chunk
* ToLowerCase string -- Lowercase the chunk

--_____________________POSITIONAL INFORMATION________________________
* GetWordOfCharPosition string sourceString, integer position -- Get the word of the char position
* GetLineOfCharPosition string sourceString, integer position -- Get the line of the char position
* GetItemOfCharPosition string sourceString, integer position, integer itemKeyCode -- Get the line of the char position

--_____________________FORMATTING________________________
* HardWrapText    string, integer charsPerLine -- Hard Wrap lines to numchars
* HardCenterText  string, integer charsPerLine -- Hard center lines to numchars
* HardAlignTextRight string, integer -- Hard right align lines to numchars

--_____________________LISTS...________________________
* GetListOfWords    string sourceString     -- Get list of words
* GetListOfLines    string sourceString     -- Get list of lines
* GetListOfItems    string sourceString, integer itemKeyCode     -- Get list of items

- The position is the one of the last text which was found, 0 for none. Only a search from the start leaves the 0.
- Without a text to search in or for, the result is -1 and the case counts from then on. An empty list is VOID.
- Case only means the letters A to Z. A word ends at a space or a RETURN, for GetListOfWords also at a dot or a comma.
- The formatting has its oddities with words which are longer than a line. They are kept, but not the crash with a first one.
Not implemented: version 4 for Director 8 (TC_Register, TC_URLEncode, TC_URLDecode, TC_GetLastError, TC_ErrorCodeToString).
 */

namespace Director {

const char *TextCruncherXtra::xlibName = "TextCruncher";
const XlibFileDesc TextCruncherXtra::fileNames[] = {
	{ "textcruncher", nullptr },
	{ "txtcrnch", nullptr },
	{ nullptr, nullptr },
};

static MethodProto xlibMethods[] = {
	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {
	{ "SetPosition", TextCruncherXtra::m_SetPosition, 1, 1, 500, HBLTIN },
	{ "GetPosition", TextCruncherXtra::m_GetPosition, 0, 0, 500, HBLTIN },
	{ "SetCaseSensitivity", TextCruncherXtra::m_SetCaseSensitivity, 1, 1, 500, HBLTIN },
	{ "FindFirst", TextCruncherXtra::m_FindFirst, 2, 2, 500, HBLTIN },
	{ "FindNext", TextCruncherXtra::m_FindNext, 2, 2, 500, HBLTIN },
	{ "FindPrevious", TextCruncherXtra::m_FindPrevious, 2, 2, 500, HBLTIN },
	{ "FindAll", TextCruncherXtra::m_FindAll, 2, 2, 500, HBLTIN },
	{ "ReplaceFirst", TextCruncherXtra::m_ReplaceFirst, 3, 3, 500, HBLTIN },
	{ "ReplaceNext", TextCruncherXtra::m_ReplaceNext, 3, 3, 500, HBLTIN },
	{ "ReplaceAll", TextCruncherXtra::m_ReplaceAll, 3, 3, 500, HBLTIN },
	{ "ToUpperCase", TextCruncherXtra::m_ToUpperCase, 1, 1, 500, HBLTIN },
	{ "ToLowerCase", TextCruncherXtra::m_ToLowerCase, 1, 1, 500, HBLTIN },
	{ "GetWordOfCharPosition", TextCruncherXtra::m_GetWordOfCharPosition, 2, 2, 500, HBLTIN },
	{ "GetLineOfCharPosition", TextCruncherXtra::m_GetLineOfCharPosition, 2, 2, 500, HBLTIN },
	{ "GetItemOfCharPosition", TextCruncherXtra::m_GetItemOfCharPosition, 3, 3, 500, HBLTIN },
	{ "HardWrapText", TextCruncherXtra::m_HardWrapText, 2, 2, 500, HBLTIN },
	{ "HardCenterText", TextCruncherXtra::m_HardCenterText, 2, 2, 500, HBLTIN },
	{ "HardAlignTextRight", TextCruncherXtra::m_HardAlignTextRight, 2, 2, 500, HBLTIN },
	{ "GetListOfWords", TextCruncherXtra::m_GetListOfWords, 1, 1, 500, HBLTIN },
	{ "GetListOfLines", TextCruncherXtra::m_GetListOfLines, 1, 1, 500, HBLTIN },
	{ "GetListOfItems", TextCruncherXtra::m_GetListOfItems, 2, 2, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

TextCruncherXtraObject::TextCruncherXtraObject(ObjectType objType) : Object<TextCruncherXtraObject>("TextCruncher") {
	_objType = objType;
}

bool TextCruncherXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum TextCruncherXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(TextCruncherXtra::xlibName);
	warning("TextCruncherXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

static int position = -1;	// Counts from 0
static bool matchesCase = false;

static Common::U32String popText() {
	const Common::String text = g_lingo->pop().asString();
	return text.decode(Common::kUtf8);
}

static void pushText(const Common::U32String &text) {
	g_lingo->push(text.encode(Common::kUtf8));
}

static uint32 foldCase(uint32 c) {
	return !matchesCase && c >= 'A' && c <= 'Z' ? c + 'a' - 'A' : c;
}

static bool isAt(const Common::U32String &text, uint pos, const Common::U32String &what) {
	if (pos + what.size() > text.size())
		return false;
	for (uint i = 0; i < what.size(); i++)
		if (foldCase(text[pos + i]) != foldCase(what[i]))
			return false;
	return true;
}

static int findText(const Common::U32String &text, int start, const Common::U32String &what) {
	for (uint i = MAX(start, 0); i < text.size(); i++)
		if (isAt(text, i, what))
			return i;
	return -1;
}

// Gives the position after the new text. A letter which ends the start of a match is not looked at again: "aab" is not in "aaab".
static int replaceText(Common::U32String &text, int start, const Common::U32String &by, const Common::U32String &what) {
	uint matched = 0;
	for (uint i = MAX(start, 0); i < text.size() && !what.empty(); i++) {
		if (foldCase(text[i]) != foldCase(what[matched])) {
			matched = 0;
		} else if (++matched == what.size()) {
			const uint pos = i + 1 - what.size();
			text = text.substr(0, pos) + by + text.substr(i + 1);
			return pos + by.size();
		}
	}

	return -1;
}

void TextCruncherXtra::open(ObjectType type, const Common::Path &path) {
	TextCruncherXtraObject::initMethods(xlibMethods);
	TextCruncherXtraObject *xobj = new TextCruncherXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
	position = -1;
	matchesCase = false;
}

void TextCruncherXtra::close(ObjectType type) {
	TextCruncherXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void TextCruncherXtra::m_SetPosition(int nargs) {
	position = g_lingo->pop().asInt() - 1;
	g_lingo->push(Datum());
}

void TextCruncherXtra::m_GetPosition(int nargs) {
	g_lingo->push(position + 1);
}

void TextCruncherXtra::m_SetCaseSensitivity(int nargs) {
	matchesCase = g_lingo->pop().asInt() != 0;
	g_lingo->push(Datum());
}

void TextCruncherXtra::m_FindFirst(int nargs) {
	const Common::U32String what = popText();
	const Common::U32String text = popText();
	if (text.empty() || what.empty()) {
		matchesCase = true;
		g_lingo->push(-1);
		return;
	}

	position = findText(text, 0, what);
	g_lingo->push(position + 1);
}

void TextCruncherXtra::m_FindNext(int nargs) {
	const Common::U32String what = popText();
	const Common::U32String text = popText();
	if (position == -1) {
		g_lingo->push(0);
		return;
	}

	if (text.empty() || what.empty()) {
		position = -1;
		g_lingo->push(-1);
		return;
	}

	position = findText(text, position + 1, what);
	g_lingo->push(position + 1);
}

void TextCruncherXtra::m_FindPrevious(int nargs) {
	const Common::U32String what = popText();
	const Common::U32String text = popText();
	if (position < 2) {
		g_lingo->push(0);
		return;
	}

	const int start = MIN<int>(position - 1, text.size());
	position = -1;
	if (!what.empty() && start >= (int)what.size())
		for (position = start; position >= 0 && !isAt(text, position, what);)
			position--;

	g_lingo->push(position + 1);
}

void TextCruncherXtra::m_FindAll(int nargs) {
	const Common::U32String what = popText();
	const Common::U32String text = popText();
	if (text.empty() || what.empty()) {
		matchesCase = true;
		g_lingo->push(-1);
		return;
	}

	Datum list = newList();
	for (int pos = findText(text, 0, what); pos != -1; pos = findText(text, pos + 1, what))
		list.u.farr->arr.push_back(pos + 1);
	g_lingo->push(list.u.farr->arr.empty() ? Datum() : list);
}

void TextCruncherXtra::m_ReplaceFirst(int nargs) {
	const Common::U32String what = popText();
	const Common::U32String by = popText();
	Common::U32String text = popText();
	position = replaceText(text, 0, by, what);
	pushText(text);
}

void TextCruncherXtra::m_ReplaceNext(int nargs) {
	const Common::U32String what = popText();
	const Common::U32String by = popText();
	Common::U32String text = popText();
	if (position != -1)
		position = replaceText(text, position, by, what);
	pushText(text);
}

void TextCruncherXtra::m_ReplaceAll(int nargs) {
	const Common::U32String what = popText();
	const Common::U32String by = popText();
	Common::U32String text = popText();
	for (int pos = 0; pos != -1;)
		pos = replaceText(text, pos, by, what);
	pushText(text);
}

static void changeCase(char first, char last, int offset) {
	Common::U32String text = popText();
	for (uint i = 0; i < text.size(); i++)
		if (text[i] >= (uint32)first && text[i] <= (uint32)last)
			text.setChar(text[i] + offset, i);
	pushText(text);
}

void TextCruncherXtra::m_ToUpperCase(int nargs) {
	changeCase('a', 'z', 'A' - 'a');
}

void TextCruncherXtra::m_ToLowerCase(int nargs) {
	changeCase('A', 'Z', 'a' - 'A');
}

void TextCruncherXtra::m_GetWordOfCharPosition(int nargs) {
	const int pos = g_lingo->pop().asInt();
	const Common::U32String text = popText();
	if (pos > (int)text.size() + 1) {
		g_lingo->push(-2);
		return;
	}

	int words = 0;
	bool inWord = false;

	// The place after the text counts as a letter
	for (int i = 0; i < MAX(pos, 1); i++) {
		const bool isLetter = i >= (int)text.size() || (text[i] != ' ' && text[i] != '\r');
		if (isLetter && !inWord)
			words++;
		inWord = isLetter;
	}

	g_lingo->push(pos > 0 && !inWord ? -1 : words);
}

static void pushChunkNumber(const Common::U32String &text, int pos, uint32 delimiter) {
	if (pos > (int)text.size() + 1) {
		g_lingo->push(-1);
		return;
	}

	int number = 1;
	for (int i = 0; i < MAX(pos, 1) && i < (int)text.size(); i++)
		if (text[i] == delimiter)
			number++;

	g_lingo->push(number);
}

void TextCruncherXtra::m_GetLineOfCharPosition(int nargs) {
	const int pos = g_lingo->pop().asInt();
	pushChunkNumber(popText(), pos, '\r');
}

void TextCruncherXtra::m_GetItemOfCharPosition(int nargs) {
	const int delimiter = g_lingo->pop().asInt();
	const int pos = g_lingo->pop().asInt();
	pushChunkNumber(popText(), pos, delimiter);
}

void TextCruncherXtra::m_HardWrapText(int nargs) {
	const int width = g_lingo->pop().asInt();
	Common::U32String text = popText();
	int space = -1;	// The last one, also of a line before
	int count = 0;
	for (uint i = 0; i < text.size();) {
		if (text[i] == '\r') {
			count = -1;
		} else if (text[i] == ' ') {
			space = i;
			if (count >= width) {
				text.setChar('\r', i);
				count = -1;
			}
		} else if (count >= width && space != -1 && text[space] != '\r') {
			text.setChar('\r', space);
			i = space;
			count = -1;
		}

		count++;
		i++;
	}

	pushText(text);
}

// The last line stays as it is when no RETURN ends it
static void alignText(int divisor) {
	const int width = g_lingo->pop().asInt();
	Common::U32String text = popText();
	int space = -1, count = 0;
	uint lineStart = 0;
	bool isLong = false;	// A word which does not fit
	for (uint i = 0; i < text.size();) {
		if (text[i] == '\r') {
			if (!isLong && count) {
				const int spaces = MAX((width - ((int)i - (int)lineStart)) / divisor, 0);
				text.insertString(Common::U32String((size_t)spaces, (Common::u32char_type_t)' '), lineStart);
				i += spaces;
				space += spaces;
			}

			lineStart = ++i;
			count = 0;
			isLong = false;
		} else if (text[i] == ' ') {
			const bool isSecond = (int)i - space == 1;
			space = i;

			if (isLong || (count >= width && !isSecond)) {
				text.setChar('\r', i);
				lineStart = ++i;
				count = 0;
				isLong = false;
			} else if (count >= width) {
				text.setChar('\r', i);
			} else {
				count++;
				i++;
			}
		} else if (count < width) {
			count++;
			i++;
		} else if (space == -1 || text[space] == '\r') {
			isLong = true;
			i++;
		} else {
			text.setChar('\r', space);
			i = space;
		}
	}

	pushText(text);
}

void TextCruncherXtra::m_HardCenterText(int nargs) {
	alignText(2);
}

void TextCruncherXtra::m_HardAlignTextRight(int nargs) {
	alignText(1);
}

// Without the empty ones
static void pushChunks(const Common::U32String &text, const Common::U32String &delimiters) {
	Datum list = newList();
	Common::U32String chunk;
	for (uint i = 0; i <= text.size(); i++) {
		if (i < text.size() && !delimiters.contains(text[i])) {
			chunk += text[i];
		} else if (!chunk.empty()) {
			list.u.farr->arr.push_back(chunk.encode(Common::kUtf8));
			chunk.clear();
		}
	}

	g_lingo->push(list.u.farr->arr.empty() ? Datum() : list);
}

void TextCruncherXtra::m_GetListOfWords(int nargs) {
	pushChunks(popText(), Common::U32String("\r .,"));
}

void TextCruncherXtra::m_GetListOfLines(int nargs) {
	pushChunks(popText(), Common::U32String("\r"));
}

void TextCruncherXtra::m_GetListOfItems(int nargs) {
	const uint32 delimiter = g_lingo->pop().asInt();
	pushChunks(popText(), Common::U32String(delimiter));
}

} // End of namespace Director
