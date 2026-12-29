%top{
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

#include "common/str.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-ast.h"
#include "director/lingo/lingo-builtins.h"
#include "director/lingo/lingo-codegen.h"
#include "director/lingo/lingo-gr.h"
#include "director/lingo/lingo-the.h"

using namespace Director;

static const char *inputbuffer;
static uint inputlen;

// See yylex() for the tokens of the dot syntax
#define YY_DECL static int readToken()

}

%option noyywrap
%option noinput
%option nounput
%option never-interactive
%option case-insensitive

%option outfile="engines/director/lingo/lingo-lex.cpp"

%{

static int readToken();

// No token of the grammar, the parser stops at it
static const int kBadNumber = 1;

static bool hasDotSyntax() {
	return g_director->getVersion() >= 700;
}

// Names can have dots before D7
#define CUT_AT_DOT() { \
		const char *dot = hasDotSyntax() ? strchr(yytext, '.') : nullptr; \
		if (dot) \
			yyless(dot - yytext); \
	}

// Push lines in stack
static void pushLine(uint num) {
	LingoCompiler *compiler = g_lingo->_compiler;

	if (num > inputlen)
		return;

	compiler->_lines[2] = compiler->_lines[1];
	compiler->_lines[1] = compiler->_lines[0];
	compiler->_lines[0] = &inputbuffer[num];
}

static void count() {
	LingoCompiler *compiler = g_lingo->_compiler;

	if (debugChannelSet(-1, kDebugParse))
		debug("LEXER: Read '%s' at %d:%d", yytext, compiler->_linenumber, compiler->_colnumber);

	char *p = yytext;

	while (*p) {
		if (*p == '\n') {
			compiler->_linenumber++;
			compiler->_colnumber = 0;
			pushLine(compiler->_bytenumber + 1);
		} else if (*p == '\xC2' && *(p + 1) == '\xAC') { // continuation
			compiler->_linenumber++;
			compiler->_colnumber = 0;
		} else {
			compiler->_colnumber++;
		}
		p++;
		compiler->_bytenumber++;
	}
}

// A number is a whole word: letters and more dots must not follow. Call it after count()
static bool isBadNumber() {
	const int version = g_director->getVersion();
	if (version < 850)
		return false;
	const char *next = inputbuffer + g_lingo->_compiler->_bytenumber;
	const byte lead = *next;
	if (Common::isAlnum(lead) || lead == '_' || (lead == '.' && next[1] != '.'))
		return true;
	if (lead >= 0xc2) {
		const Common::U32String letter(next, lead < 0xe0 ? 2 : lead < 0xf0 ? 3 : 4);
		if (!letter.empty() && LB::isSymbolChar(letter[0]))
			return true;
	}
	// Not every exponent can have a sign
	return strpbrk(yytext, "+-") && (yytext[0] == '.' || (version >= 1100 && strchr(yytext, 'E')));
}

static Common::String *cleanupString(const char *s) {
	Common::String *res = new Common::String;

	while (*s) {
		if (*s == '\xC2' && *(s + 1) == '\xAC') { // continuation
			s += 2;
			*res += ' '; // replace with space
			continue;
		}
		*res += *s;
		s++;
	}

	return res;
}

static void skipWhitespace(const char **ptr) {
	while (true) {
		if (**ptr == ' ' || **ptr == '\t') {
			*ptr += 1;
		} else if (**ptr == '\xC2' && *(*ptr + 1) == '\xAC') { // continuation
			*ptr += 2;
		} else {
			break;
		}
	}
}

static Common::String *readUntilWhitespace(const char **ptr) {
	Common::String *res = new Common::String;

	while (true) {
		if (**ptr == ' ' || **ptr == '\t') {
			break;
		}
		if (**ptr == '\xC2' && *(*ptr + 1) == '\xAC') { // continuation
			break;
		}
		*res += **ptr;
		*ptr += 1;
	}

	return res;
}

static Common::String *readUntilNewline(const char **ptr) {
	Common::String *res = new Common::String;

	while ((**ptr != '\n') && (**ptr != '\r') && (**ptr != '\0')) {
		if (**ptr == '\xC2' && *(*ptr + 1) == '\xAC') { // continuation
			*ptr += 2;
			*res += ' '; // replace with space
			continue;
		}
		*res += **ptr;
		*ptr += 1;
	}

	return res;
}

%}

identifier [_[:alpha:]][_\.[:alnum:]]*
greek (\xCE[\x91-\xBF]|\xCF[\x80-\x89]|\xD0[\x81\x90-\xBF]|\xD1[\x80-\x8F\x91])
number \xE2(\x85[\xA0-\xBF]|\x91[\xA0-\xB3])
kana \xE3(\x80[\x85\x87\x9C]|\x81[\x81-\xBF]|\x82[\x80-\x96\xA1-\xBF]|\x83[\x80-\xBA\xBC]|\x88[\xB1-\xB9])
kanji ((\xE4[\xB8-\xBF]|[\xE5-\xE9][\x80-\xBF])[\x80-\xBF]|\xEF[\xA4-\xAB][\x80-\xBF])
wide \xEF(\xBC[\x90-\x99\xA1-\xBA]|\xBD[\x81-\x9A\xA6-\xBF]|\xBE[\x80-\x9F])
japanese ({greek}|{number}|{kana}|{kanji}|{wide})
japanesename ([_[:alpha:]]|{japanese})([_\.[:alnum:]]|{japanese})*
exponent [eE][+-]?[[:digit:]]+
constfloat [[:digit:]]*\.[[:digit:]]*
constexponent ([[:digit:]]+\.?[[:digit:]]*|\.[[:digit:]]+){exponent}
constinteger [[:digit:]]+
conststring \"[^\"\r\n]*\"
operator [-+*/%^:,()><&\[\]]
newline (" "|\t|\xC2\xAC)*[\n\r]
spc (" "|\t|\xC2\xAC)
eventname (keyDown|keyUp|mouseDown|mouseUp|timeOut)
unparsedstmt [^\r\n]*

%s JAPANESE

%%

{spc}+		{ count(); }

<JAPANESE>[#]{japanesename}	|
[#]{identifier}	{ CUT_AT_DOT(); count(); yylval.s = new Common::String(yytext + 1); return tSYMBOL; }	// D3, skip '#'

abbreviated	{ count(); return tABBREVIATED; }
abbrev		{ count(); return tABBREV; }
abbr		{ count(); return tABBR; }
after		{ count(); return tAFTER; }		// D3
and			{ count(); return tAND; }
before		{ count(); return tBEFORE; }	// D3
cast		{ count(); return tCAST; }
castlib		{ count(); return tCASTLIB; }	// D5
castlibs	{ count(); return tCASTLIBS; }	// D5
char		{ count(); return tCHAR; }		// D3
chars		{ count(); return tCHARS; }
contains	{ count(); return tCONTAINS; }
date		{ count(); return tDATE; }
delete		{ count(); return tDELETE; }
down		{ count(); return tDOWN; }
else		{ count(); return tELSE; }
<JAPANESE>end{spc}+{japanesename}	|
end({spc}+{identifier})?	{
		count();

		const char *ptr = &yytext[3]; // Skip 'end '
		skipWhitespace(&ptr);

		if (!scumm_stricmp(ptr, "if"))
			return tENDIF;
		else if (!scumm_stricmp(ptr, "repeat"))
			return tENDREPEAT;
		else if (!scumm_stricmp(ptr, "tell"))
			return tENDTELL;

		yylval.s = new Common::String(ptr);

		return tENDCLAUSE;
	}
exit		{ count(); return tEXIT; }
^{spc}*factory { count(); return tFACTORY; }
field		{ count(); return tFIELD; }
frame		{ count(); return tFRAME; }
global		{ count(); return tGLOBAL; }
go({spc}+to)?	{ count(); return tGO; }
hilite		{ count(); return tHILITE; }
if			{ count(); return tIF; }
instance	{ count(); return tINSTANCE; }
intersects	{ count(); return tINTERSECTS;}
into		{ count(); return tINTO; }
in			{ count(); return tIN; }
item		{ count(); return tITEM; }
items		{ count(); return tITEMS; }
last		{ count(); return tLAST; }
line		{ count(); return tLINE; }
lines		{ count(); return tLINES; }
long		{ count(); return tLONG; }
macro		{ count(); return tMACRO; }
member		{ count(); return tMEMBER; }
menu		{ count(); return tMENU; }
menus		{ count(); return tMENUS; }
menuItem	{ count(); return tMENUITEM;}
menuItems	{ count(); return tMENUITEMS; }
method		{ count(); return tMETHOD; }
mod			{ count(); return tMOD;}
movie		{ count(); return tMOVIE; }
next		{ count(); return tNEXT; }
not			{ count(); return tNOT; }
number		{ count(); return tNUMBER; }
of			{ count(); return tOF; }
on			{ count(); return tON; }		// D3
open		{ count(); return tOPEN; }
or			{ count(); return tOR; }
play		{ count(); return tPLAY; }
previous	{ count(); return tPREVIOUS; }
property	{ count(); return tPROPERTY; }	// D4
put			{ count(); return tPUT; }
repeat		{ count(); return tREPEAT; }
return		{ count(); return tRETURN; }
script		{ count(); return tSCRIPT; }
scummvmAssertError	{ count(); return tASSERTERROR; }
set			{ count(); return tSET; }
short		{ count(); return tSHORT; }
sound		{ count(); return tSOUND; }
sprite			{ count(); return tSPRITE; }
starts		{ count(); return tSTARTS; }
tell		{
		count();
		if (g_director->getVersion() < 400) {
			yylval.s = new Common::String(yytext);
			return tVARID;
		}
		return tTELL;
	}
the			{ count(); return tTHE; }
then		{ count(); return tTHEN; }
time		{ count(); return tTIME; }
to			{ count(); return tTO; }
when{spc}+{eventname}{spc}+then{spc}*{unparsedstmt}	{
		count();

		const char *ptr =  &yytext[5]; // Skip 'when '
		skipWhitespace(&ptr);

		Common::String *eventName = readUntilWhitespace(&ptr);

		skipWhitespace(&ptr);
		ptr += 4; // Skip 'then'
		skipWhitespace(&ptr);

		Common::String *stmt = readUntilNewline(&ptr);

		yylval.w.eventName = eventName;
		yylval.w.stmt = stmt;
		return tWHEN;
	}
while		{ count(); return tWHILE; }
window		{ count(); return tWINDOW; }
with		{ count(); return tWITH; }
within		{ count(); return tWITHIN; }
word		{ count(); return tWORD; }
words		{ count(); return tWORDS; }
xtra		{ count(); return tXTRA; }  // D5
xtras		{ count(); return tXTRAS; } // D5

[<][>]			{ count(); return tNEQ; }
[>][=]			{ count(); return tGE; }
[<][=]			{ count(); return tLE; }
[&][&]			{ count(); return tCONCAT; }
[=]				{ count(); return tEQ; }

<JAPANESE>{japanesename}	|
{identifier}		{
		CUT_AT_DOT();
		count();
		yylval.s = new Common::String(yytext);

		return tVARID;
	}
[[:digit:]]+\.\.	{	// D7, 1..2
		if (hasDotSyntax()) {
			yyless(yyleng - 2);
			count();
			yylval.i = strtol(yytext, NULL, 10);
			return tINT;
		}
		yyless(yyleng - 1);
		count();
		yylval.f = atof(yytext);
		return tFLOAT;
	}
\.\.			{	// D7
		if (!hasDotSyntax())
			yyless(1);
		count();
		yylval.f = 0;
		return hasDotSyntax() ? tRANGE : tFLOAT;
	}
\.				{ count(); yylval.f = 0; return hasDotSyntax() ? tDOT : tFLOAT; }
{constfloat}	|
{constexponent}	{
		count();
		if (isBadNumber())
			return kBadNumber;
		yylval.f = atof(yytext);
		return tFLOAT;
	}
{constinteger}	{
		count();
		if (isBadNumber())
			return kBadNumber;
		// Too large for an integer
		if (atof(yytext) > 2147483647.0) {
			yylval.f = atof(yytext);
			return tFLOAT;
		}
		yylval.i = strtol(yytext, NULL, 10);
		return tINT;
	}
{operator}		{ count(); return *yytext; }
{newline}		{ count(); return '\n'; }
{conststring}	{ count(); yylval.s = cleanupString(&yytext[1]); yylval.s->deleteLastChar(); return tSTRING; }
.				{ count(); }

%%

// The last two tokens, and how many parentheses and cases are open
static int lastToken, tokenBefore;
static int parenDepth, caseDepth;

static bool isStatementStart(int token) {
	return token == 0 || token == '\n' || token == tTHEN || token == tELSE || token == tOTHERWISE || (token == ':' && !parenDepth);
}

// Whether a dot or an index follows the parentheses which start before ptr,
// or for isSprite anything but `intersects` and `within`
static bool isParenFollowed(const char *ptr, bool isSprite) {
	int depth = 1;
	for (; *ptr && *ptr != '\n' && *ptr != '\r'; ptr++) {
		if (*ptr == '"') {
			ptr = strpbrk(ptr + 1, "\"\n\r");
			if (!ptr || *ptr != '"')
				return false;
		} else if (*ptr == '(') {
			depth++;
		} else if (*ptr == ')' && !--depth) {
			ptr++;
			skipWhitespace(&ptr);
			if (isSprite)
				return scumm_strnicmp(ptr, "intersects", 10) && scumm_strnicmp(ptr, "within", 6);
			return *ptr == '.' || *ptr == '[';
		}
	}
	return false;
}

// Whether the line has the values of a branch of a case statement
static bool isCaseLabel(const char *ptr) {
	skipWhitespace(&ptr);
	if (!scumm_strnicmp(ptr, "otherwise", 9))
		return false;
	int depth = 0;
	bool inString = false;
	for (; *ptr && *ptr != '\n' && *ptr != '\r'; ptr++) {
		if (*ptr == '"')
			inString = !inString;
		else if (inString)
			continue;
		else if (*ptr == '(' || *ptr == '[')
			depth++;
		else if (*ptr == ')' || *ptr == ']')
			depth--;
		else if (*ptr == ':' && !depth)
			return true;
	}
	return false;
}

static int setLastToken(int token) {
	tokenBefore = lastToken;
	lastToken = token;
	return token;
}

// An operator right before the current token, or this is a malformed number
bool isAfterOperator() {
	if (lastToken == kBadNumber)
		return true;
	// Since Director 7 the bracket is an operator as well, but not after a number
	if (lastToken == '[')
		return g_director->getVersion() >= 700 && tokenBefore != tINT && tokenBefore != tFLOAT;

	switch (tokenBefore) {
	case '+': case '-': case '*': case '/': case '<': case '>': case '&':
	case tGE: case tLE: case tEQ: case tNEQ: case tAND: case tOR: case tNOT: case tMOD:
	case tCONCAT: case tCONTAINS: case tSTARTS:
		return true;
	default:
		return false;
	}
}

int yylex() {
	const uint start = g_lingo->_compiler->_bytenumber;
	if (caseDepth && lastToken == '\n' && isCaseLabel(inputbuffer + start))
		return setLastToken(tCASELABEL);

	int token = readToken();
	if (token == '(' || token == '[')
		parenDepth++;
	else if (token == ')' || token == ']')
		parenDepth--;

	if (token == tVARID && lastToken == tOF && tokenBefore == tNUMBER &&
			(!scumm_stricmp(yytext, "castMembers") || (g_director->getVersion() >= 500 && !scumm_stricmp(yytext, "members")))) {
		delete yylval.s;
		return setLastToken(tMEMBERS);	// The number of castMembers
	}

	if (g_director->getVersion() >= 500) {
		if (token == tVARID && isStatementStart(lastToken)) {
			const bool isCase = !scumm_stricmp(yytext, "case");
			if (isCase || (caseDepth && !scumm_stricmp(yytext, "otherwise"))) {
				delete yylval.s;
				caseDepth += isCase;
				return setLastToken(isCase ? tCASE : tOTHERWISE);
			}
		} else if (token == tOF && caseDepth) {
			const char *ptr = inputbuffer + g_lingo->_compiler->_bytenumber;
			skipWhitespace(&ptr);
			if (*ptr == '\n' || *ptr == '\r')
				return setLastToken(tCASEOF);
		} else if (token == tENDCLAUSE && caseDepth && yylval.s->equalsIgnoreCase("case")) {
			delete yylval.s;
			caseDepth--;
			return setLastToken(tENDCASE);
		}
	}
	if (!hasDotSyntax())
		return setLastToken(token);

	const bool isMember = tokenBefore == tDOT;
	const bool isName = lastToken == tVARID;
	if (lastToken == tDOT && token > 255 && token != tVARID && token != tSTRING && token != tSYMBOL && Common::isAlpha(yytext[0])) {
		// Keywords are normal names there
		if (token == tENDCLAUSE)
			delete yylval.s;
		yylval.s = new Common::String(yytext);
		token = tVARID;
	} else if (token == tTHE && isStatementStart(lastToken)) {
		token = tCMDTHE;
	} else if (token == '[') {
		// `cmd [1]` has a list as argument, but `x = a [1]` an index
		const bool isSpaced = g_lingo->_compiler->_bytenumber - start > 1;
		const bool isCmd = isName && isSpaced && isStatementStart(tokenBefore);
		if ((isName && !isCmd) || lastToken == ')' || lastToken == ']' || lastToken == tSTRING)
			token = tINDEX;
	} else if (token == '(') {
		switch (lastToken) {
		case tVARID:
		case tCAST:
		case tCASTLIB:
		case tFIELD:
		case tMEMBER:
		case tSCRIPT:
		case tSOUND:
		case tSPRITE:
		case tWINDOW:
		case tXTRA:
			if (isMember || isParenFollowed(inputbuffer + g_lingo->_compiler->_bytenumber, lastToken == tSPRITE && tokenBefore != tOF))
				token = tREFPAREN;
			break;
		default:
			break;
		}
	}

	return setLastToken(token);
}

extern int yydebug;

namespace Director {

int LingoCompiler::parse(const char *code) {
	inputbuffer = code;
	_bytenumber = 0;
	lastToken = tokenBefore = parenDepth = caseDepth = 0;
	inputlen = strlen(code);

	_lines[0] = _lines[1] = _lines[2] = code;

	YY_BUFFER_STATE bp;

	if (debugChannelSet(-1, kDebugParse))
		yydebug = 1;
	else
		yydebug = 0;

	yy_delete_buffer(YY_CURRENT_BUFFER);

	bp = yy_scan_string(code);
	yy_switch_to_buffer(bp);
	if (hasJapaneseNames())
		BEGIN(JAPANESE);
	else
		BEGIN(INITIAL);
	yyparse();
	yy_delete_buffer(bp);

	return 0;
}

} // End of namespace Director
