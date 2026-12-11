%top{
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

#define YY_NO_UNISTD_H
#define FORBIDDEN_SYMBOL_EXCEPTION_FILE
#define FORBIDDEN_SYMBOL_EXCEPTION_fprintf
#define FORBIDDEN_SYMBOL_EXCEPTION_fwrite
#define FORBIDDEN_SYMBOL_EXCEPTION_fread
#define FORBIDDEN_SYMBOL_EXCEPTION_stdin
#define FORBIDDEN_SYMBOL_EXCEPTION_stdout
#define FORBIDDEN_SYMBOL_EXCEPTION_stderr
#define FORBIDDEN_SYMBOL_EXCEPTION_exit
#define FORBIDDEN_SYMBOL_EXCEPTION_getc
}

/*
 * Regeneration (from the root of the ScummVM source tree; generated files are committed):
 *
 *   flex engines/gk3/Engine/Sheep/Compiler/sheep.l
 *   bison -d engines/gk3/Engine/Sheep/Compiler/sheep.y
 *
 * Tested with flex 2.6.4 and bison 3.8.2. The output is lex.yy.cpp in this directory.
 */

%option outfile="engines/gk3/Engine/Sheep/Compiler/lex.yy.cpp"

/* All scanner symbols are prefixed with "sheep" (sheeplex, sheep_scan_bytes, ...), matching the parser. */
%option prefix="sheep"

/* yywrap function returns 1 if there's no more input upon reaching EOF, 0 if there is more input at EOF. */
/* Since we always want to say "no more input" at EOF, we can just use this option to specify that. */
%option noyywrap
%option noinput
%option nounput

/* We don't need an interactive scanner/parser. We are scanning an in-memory buffer. */
%option never-interactive

/* We don't care about case (code == CODE == CoDe) */
%option case-insensitive

/* Define all "start conditions" used in the scanner here. Besides the implicit INITIAL condition, we only use COMMENT right now.*/
%x COMMENT

%{
#include "common/textconsole.h"
#include "common/str.h"
#include "common/util.h"

#include "gk3/Engine/Sheep/Compiler/SheepScanner.h"
#include "gk3/Engine/Sheep/Compiler/sheep.tab.h"

using namespace GK3;

// The parser passes its value/location/context to the scanner on each call.
#undef YY_DECL
#define YY_DECL int yylex(SHEEPSTYPE *yylval, SHEEPLTYPE *yylloc, SheepParseContext *ctx)

// Flex's fatal error handler (out of memory, internal scanner errors) prints to stderr and calls exit().
// Those errors can't be recovered from, so report them through ScummVM instead.
// The system headers must be seen before the macros below are defined.
#include <stdio.h>
#include <stdlib.h>
#undef fprintf
#undef exit
#define fprintf(stream, ...) warning(__VA_ARGS__)
#define exit(code) error("Sheep scanner fatal error")

// Row/column tracking for error reporting (1-based). This code is run every time yylex matches a token.
static int sLine = 1;
static int sColumn = 1;

static void trackLocation(SHEEPLTYPE *loc, const char *text, int length) {
	loc->first_line = sLine;
	loc->first_column = sColumn;
	for (int i = 0; i < length; ++i) {
		if (text[i] == '\n') {
			++sLine;
			sColumn = 1;
		} else {
			++sColumn;
		}
	}
	loc->last_line = sLine;
	loc->last_column = sColumn;
}

#define YY_USER_ACTION trackLocation(yylloc, yytext, yyleng);

static void badInput(const SHEEPLTYPE *loc, const char *text, SheepParseContext *ctx) {
	warning("Sheep scanner: bad input character '%s' at line %d", text, loc->first_line);
	ctx->hadError = true;
}
%}

%%

[ \t\n\r]+	{ } 	/* Ignore 1 or more spaces, tabs, or newlines. */
"//".* { } 			/* Ignore any single-line comments. */

"symbols"	return T_SYMBOLS; /* Symbols section contains variable declarations. */
"code"		return T_CODE;    /* Code section contains functions and operations on variables. */

"int"		return T_INTVAR;	/* Sheep only allows three types of variables: int, float, and string. */
"float"		return T_FLOATVAR;
"string"	return T_STRINGVAR;

"return" 	return T_RETURN; /* Returns from a function before the end is reached. */
"wait"		return T_WAIT;   /* Sheep's async operation support - some commands can be "waited on" before continuing script execution many frames later. */
"if"		return T_IF;	 /* if/else are your standard logic control statements. Combine to "else if" as well. */
"else"		return T_ELSE;
"goto"		return T_GOTO;   /* Sheep supports labels and gotos...for those who like to live dangerously. */

":"		return T_COLON;		 /* Used for goto labels (e.g. MyLabel:) */
";"		return T_SEMICOLON;	 /* Each statement in Sheep is ended by a semicolon - similar to C-style languages. */
","		return T_COMMA;      /* Separates parameters in function parameter lists. */

"$"		return T_DOLLAR;	 /* Dollar symbol is used to identify user-specified symbols. All user-defined symbols must end with $. */

"("		return T_OPENPAREN;  /* Open/close parentheses are used for function calls and math operation precedence. */
")"		return T_CLOSEPAREN;

"{"		return T_OPENBRACKET; /* Open/close braces are used for section/function/logic scopes. */
"}"		return T_CLOSEBRACKET;

"\""	return T_QUOTE; 	/* Signifies start/end of a string literal. */

"=="	return T_EQUAL;		/* Equality and inequality comparisons. */
"!="	return T_NOTEQUAL;

"="		return T_ASSIGN; 	/* Assignment to a variable. */

"+"		return T_PLUS;		/* Basic math operators. Sheep doesn't support +=, -=, etc. */
"-"		return T_MINUS;
"*"		return T_MULTIPLY;
"/"		return T_DIVIDE;

">="	return T_GTE; 		/* Logical comparisons. */
"<="	return T_LTE;
">"		return T_GT;
"<"		return T_LT;

"!"		return T_NOT;		/* Logical operators. */
"&&"	return T_AND;
"||"	return T_OR;


-?([0-9])+\.([0-9])+	{ yylval->fval = strtof(yytext, nullptr); return T_FLOAT; }	/* Float literals are identified by use of a decimal point (e.g. 4.5). Sheep DOES NOT use "f" suffix. */
-?([0-9])+				{ yylval->ival = static_cast<int>(strtol(yytext, nullptr, 10)); return T_INT; }	/* Int literals are just whole numbers. */
\"([^\\\"]|\\.)*\"		{ yylval->str = new Common::String(yytext, yyleng); return T_STRING; }	/* String literals have quotes around them. */
\|\<[^\>\|]*\>\|		{ yylval->str = new Common::String(yytext, yyleng); return T_STRING; }	/* String literals with from |<This is a string>| - don't know if we need this? */

[a-zA-Z][a-zA-Z0-9_]*[$] { yylval->str = new Common::String(yytext, yyleng); return T_USERID; } 	/* A user id is any non-keyword or non-literal string with a $ on the end. Used for user-defined functions and variables. */
[a-zA-Z][a-zA-Z0-9_]* { yylval->str = new Common::String(yytext, yyleng); return T_SYSID; }		/* A system id is any non-keyworld or non-literal with no $ on the end. Used mostly for systen functions. */

"/*"    BEGIN(COMMENT); 	/*  Uses "start conditions" to capture block comments. */
<COMMENT>"*/"	BEGIN(INITIAL);
<COMMENT>[^*\n]+ { } // eat comment in chunks
<COMMENT>\n      { } // eat newlines within comments
<COMMENT>"*"     { } // eat the lone star

.	{ badInput(yylloc, yytext, ctx); yyterminate(); } /* If we get to this point, we have some unexpected input. */

%%

namespace GK3 {

bool SheepScannerBegin(const char *data, size_t length) {
	sLine = 1;
	sColumn = 1;
	// yy_scan_bytes copies the data, so the caller's buffer doesn't need to be NUL terminated.
	return yy_scan_bytes(data, (yy_size_t)length) != nullptr;
}

void SheepScannerEnd() {
	// Releases the buffer created by SheepScannerBegin and resets all scanner state (including the start condition).
	yylex_destroy();
}

} // namespace GK3
