/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

#include "gk3/Engine/Sheep/Compiler/SheepScanner.h"

#include "common/str.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "gk3/Engine/Sheep/Compiler/sheep.tab.h"

namespace GK3 {

static const char *sPos = nullptr;
static const char *sEnd = nullptr;

// Row/column of sPos, for error reporting (1-based).
static int sLine = 1;
static int sColumn = 1;

static const struct {
	const char *text;
	int token;
} kKeywords[] = {
	{"symbols", T_SYMBOLS},
	{"code", T_CODE},
	{"int", T_INTVAR},
	{"float", T_FLOATVAR},
	{"string", T_STRINGVAR},
	{"return", T_RETURN},
	{"wait", T_WAIT},
	{"if", T_IF},
	{"else", T_ELSE},
	{"goto", T_GOTO}
};

// Two-character operators come first, so that the longest one matches.
static const struct {
	const char *text;
	int token;
} kOperators[] = {
	{"==", T_EQUAL},
	{"!=", T_NOTEQUAL},
	{">=", T_GTE},
	{"<=", T_LTE},
	{"&&", T_AND},
	{"||", T_OR},
	{":", T_COLON},
	{";", T_SEMICOLON},
	{",", T_COMMA},
	{"$", T_DOLLAR},
	{"(", T_OPENPAREN},
	{")", T_CLOSEPAREN},
	{"{", T_OPENBRACKET},
	{"}", T_CLOSEBRACKET},
	{"\"", T_QUOTE},
	{"=", T_ASSIGN},
	{"+", T_PLUS},
	{"-", T_MINUS},
	{"*", T_MULTIPLY},
	{"/", T_DIVIDE},
	{">", T_GT},
	{"<", T_LT},
	{"!", T_NOT}
};

// Returns the character at the given offset from the current position, or -1 past the end of the text.
static int peek(size_t offset = 0) {
	return offset < static_cast<size_t>(sEnd - sPos) ? static_cast<byte>(sPos[offset]) : -1;
}

static void advance(size_t length) {
	for (; length > 0; --length, ++sPos) {
		if (*sPos == '\n') {
			++sLine;
			sColumn = 1;
		} else {
			++sColumn;
		}
	}
}

static void skipWhitespaceAndComments() {
	while (true) {
		int c = peek();
		if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
			advance(1);
		} else if (c == '/' && peek(1) == '/') {
			while (peek() != -1 && peek() != '\n') {
				advance(1);
			}
		} else if (c == '/' && peek(1) == '*') {
			advance(2);
			while (peek() != -1 && !(peek() == '*' && peek(1) == '/')) {
				advance(1);
			}
			if (peek() != -1) {
				advance(2);
			}
		} else {
			return;
		}
	}
}

// Returns the length of the string literal at the current position, or 0 if there isn't a complete one.
// Literals are either "text" (with backslash escapes) or |<text>|.
static size_t stringLength() {
	if (peek() == '"') {
		for (size_t i = 1; peek(i) != -1; ++i) {
			if (peek(i) == '"') {
				return i + 1;
			}
			if (peek(i) == '\\') {
				++i;
				if (peek(i) == -1 || peek(i) == '\n') {
					return 0;
				}
			}
		}
	} else if (peek() == '|' && peek(1) == '<') {
		for (size_t i = 2; peek(i) != -1 && peek(i) != '|'; ++i) {
			if (peek(i) == '>') {
				return peek(i + 1) == '|' ? i + 2 : 0;
			}
		}
	}
	return 0;
}

// Reads the token at the current position. Returns its type, and its length in outLength.
static int readToken(SHEEPSTYPE *value, size_t &outLength, SheepParseContext *ctx) {
	size_t length = stringLength();
	if (length > 0) {
		value->str = new Common::String(sPos, length);
		outLength = length;
		return T_STRING;
	}

	// A minus sign directly followed by a digit is always part of the number.
	if (Common::isDigit(peek()) || (peek() == '-' && Common::isDigit(peek(1)))) {
		length = 1;
		while (Common::isDigit(peek(length))) {
			++length;
		}
		bool isFloat = peek(length) == '.' && Common::isDigit(peek(length + 1));
		if (isFloat) {
			++length;
			while (Common::isDigit(peek(length))) {
				++length;
			}
		}
		outLength = length;

		const Common::String text(sPos, length);
		if (isFloat) {
			value->fval = strtof(text.c_str(), nullptr);
			return T_FLOAT;
		}
		value->ival = static_cast<int>(strtol(text.c_str(), nullptr, 10));
		return T_INT;
	}

	if (Common::isAlpha(peek())) {
		length = 1;
		while (Common::isAlnum(peek(length)) || peek(length) == '_') {
			++length;
		}

		// Names defined by a script end with a dollar sign. Other names are keywords or system functions.
		if (peek(length) == '$') {
			outLength = length + 1;
			value->str = new Common::String(sPos, outLength);
			return T_USERID;
		}
		outLength = length;

		const Common::String text(sPos, length);
		for (uint i = 0; i < ARRAYSIZE(kKeywords); ++i) {
			if (text.equalsIgnoreCase(kKeywords[i].text)) {
				return kKeywords[i].token;
			}
		}
		value->str = new Common::String(text);
		return T_SYSID;
	}

	for (uint i = 0; i < ARRAYSIZE(kOperators); ++i) {
		const char *text = kOperators[i].text;
		if (peek() == text[0] && (text[1] == '\0' || peek(1) == text[1])) {
			outLength = text[1] == '\0' ? 1 : 2;
			return kOperators[i].token;
		}
	}

	warning("Sheep scanner: bad input character '%c' at line %d", *sPos, sLine);
	ctx->hadError = true;
	outLength = 1;
	return T_END;
}

void SheepScannerBegin(const char *data, size_t length) {
	sPos = data;
	sEnd = data + length;
	sLine = 1;
	sColumn = 1;
}

} // namespace GK3

// Called by the parser to get the next token.
int sheeplex(SHEEPSTYPE *value, SHEEPLTYPE *location, GK3::SheepParseContext *ctx) {
	using namespace GK3;

	skipWhitespaceAndComments();
	location->first_line = sLine;
	location->first_column = sColumn;

	int token = T_END;
	if (sPos != sEnd) {
		size_t length = 0;
		token = readToken(value, length, ctx);
		advance(length);
	}

	location->last_line = sLine;
	location->last_column = sColumn;
	return token;
}
