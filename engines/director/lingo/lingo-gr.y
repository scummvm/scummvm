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

// Heavily inspired by hoc
// Copyright (C) AT&T 1995
// All Rights Reserved
//
// Permission to use, copy, modify, and distribute this software and
// its documentation for any purpose and without fee is hereby
// granted, provided that the above copyright notice appear in all
// copies and that both that the copyright notice and this
// permission notice and warranty disclaimer appear in supporting
// documentation, and that the name of AT&T or any of its entities
// not be used in advertising or publicity pertaining to
// distribution of the software without specific, written prior
// permission.
//
// AT&T DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE,
// INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS.
// IN NO EVENT SHALL AT&T OR ANY OF ITS ENTITIES BE LIABLE FOR ANY
// SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
// WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER
// IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
// ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF
// THIS SOFTWARE.

%require "3.6"
%defines "engines/director/lingo/lingo-gr.h"
%output "engines/director/lingo/lingo-gr.cpp"
%define parse.error custom
%define parse.trace

// %glr-parser

%{
#define FORBIDDEN_SYMBOL_EXCEPTION_FILE
#define FORBIDDEN_SYMBOL_EXCEPTION_fprintf
#define FORBIDDEN_SYMBOL_EXCEPTION_fwrite
#define FORBIDDEN_SYMBOL_EXCEPTION_fread
#define FORBIDDEN_SYMBOL_EXCEPTION_stdin
#define FORBIDDEN_SYMBOL_EXCEPTION_stdout
#define FORBIDDEN_SYMBOL_EXCEPTION_stderr
#define FORBIDDEN_SYMBOL_EXCEPTION_exit
#define FORBIDDEN_SYMBOL_EXCEPTION_getc

#include "common/endian.h"
#include "common/hash-str.h"
#include "common/rect.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-ast.h"
#include "director/lingo/lingo-code.h"
#include "director/lingo/lingo-codegen.h"
#include "director/lingo/lingo-gr.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-the.h"

extern int yylex();
extern bool isAfterOperator();

using namespace Director;

// if we have the trim garbage flag on, and we encounter
// an unwelcome surprise in an expression, use everything up until
// the first failing token.
#define TRIM_GARBAGE(src, target) \
	if (g_lingo->_compiler->_trimGarbage) { \
		warning("Trimming garbage and continuing.");	\
		src = target;	\
		yyerrok; \
	} else { \
		src = nullptr; \
		YYABORT; \
	}	\


static void yyerror(const char *s) {
	LingoCompiler *compiler = g_lingo->_compiler;
	compiler->_hadError = true;
	warning("%s  LINGO: %s at line %d col %d in %s id: %d",
		(g_director->_noFatalLingoError ? "####" : "######################"), s, compiler->_linenumber, compiler->_colnumber, scriptType2str(compiler->_assemblyContext->_scriptType),
		compiler->_assemblyContext->_id);
	if (compiler->_lines[2] != compiler->_lines[1])
		warning("# %3d: %s", compiler->_linenumber - 2, Common::String(compiler->_lines[2], compiler->_lines[1] - 1).c_str());

	if (compiler->_lines[1] != compiler->_lines[0])
		warning("# %3d: %s", compiler->_linenumber - 1, Common::String(compiler->_lines[1], compiler->_lines[0] - 1).c_str());

	const char *ptr = compiler->_lines[0];

	while (*ptr && *ptr != '\n')
		ptr++;

	warning("# %3d: %s", compiler->_linenumber, Common::String(compiler->_lines[0], ptr).c_str());

	Common::String arrow;
	for (uint i = 0; i < compiler->_colnumber; i++)
		arrow += ' ';

	warning("#      %s^ about here", arrow.c_str());
}

static void checkEnd(Common::String *token, Common::String *expect, bool required) {
	if (required) {
		if (token->compareToIgnoreCase(*expect)) {
			Common::String err = Common::String::format("end mismatch. Expected %s but got %s", expect->c_str(), token->c_str());
			yyerror(err.c_str());
		}
	}
}

// DOT SYNTAX (D7+)
// Director compiles methods and indexes to calls: a.add(1) is add(a, 1),
// a[1] is getAt(a, 1), and x.list[1] is getProp(x, #list, 1).

// The base of something which follows with a dot or an index
static Node *dotBase(Node *base) {
	switch (base->type) {
	case kVarNode:
		// Functions get variables as references without this
		return new ParensNode(base);
	case kDotNode:
		static_cast<DotNode *>(base)->isRef = true;
		break;
	case kFuncNode:
		{
			FuncNode *func = static_cast<FuncNode *>(base);
			if (func->isIndex && func->name->equals("getProp"))
				*func->name = "getPropRef";
		}
		break;
	default:
		break;
	}
	return base;
}

// Replaces obj.prop by a call of func(obj, #prop)
static FuncNode *dotPropFunc(Node *node, const char *func) {
	DotNode *dot = static_cast<DotNode *>(node);
	NodeList *args = new NodeList;
	args->push_back(dotBase(dot->obj));
	args->push_back(new SymbolNode(dot->prop));
	dot->obj = nullptr;
	dot->prop = nullptr;
	delete dot;
	return new FuncNode(new Common::String(func), args);
}

static Node *dotProp(Node *obj, Common::String *prop) {
	if (obj->type == kDotNode && prop->equalsIgnoreCase("count")) {
		delete prop;
		return dotPropFunc(obj, "count");
	}
	return new DotNode(dotBase(obj), prop);
}

static Node *dotMethod(Node *obj, Common::String *method, NodeList *args) {
	args->insert_at(0, dotBase(obj));
	return new FuncNode(method, args);
}

static Node *dotIndex(Node *obj, Node *start, Node *end) {
	FuncNode *func;
	if (obj->type == kDotNode) {
		func = dotPropFunc(obj, "getProp");
	} else {
		NodeList *args = new NodeList;
		args->push_back(dotBase(obj));
		func = new FuncNode(new Common::String("getAt"), args);
	}
	func->isIndex = true;
	func->args->push_back(start);
	if (end)
		func->args->push_back(end);
	return func;
}

// The target of put and delete, which can be a chunk of a variable
static Node *dotTarget(Node *target) {
	target = dotBase(target);
	Node *node = target;
	while (node->type == kFuncNode && static_cast<FuncNode *>(node)->isIndex) {
		Node *&base = (*static_cast<FuncNode *>(node)->args)[0];
		if (base->type == kParensNode && static_cast<ParensNode *>(base)->expr->type == kVarNode) {
			ParensNode *parens = static_cast<ParensNode *>(base);
			base = parens->expr;
			parens->expr = nullptr;
			delete parens;
		}
		node = base;
	}
	return target;
}

// The statements obj.prop = val and obj[1] = val
static Node *dotAssign(Node *target, Node *val) {
	if (target->type != kFuncNode)
		return new SetNode(target, val);

	FuncNode *func = static_cast<FuncNode *>(target);
	if (!func->isIndex) {
		yyerror("Can't assign to the result of a method");
		delete target;
		delete val;
		return nullptr;
	}
	NodeList *args = func->args;
	args->push_back(val);
	Common::String *name = new Common::String(func->name->equals("getAt") ? "setAt" : "setProp");
	func->args = new NodeList;
	delete func;
	return new CmdNode(name, args, g_lingo->_compiler->_linenumber - 1);
}

// The statement obj.method()
static Node *dotCmd(Node *node) {
	if (node->type != kFuncNode) {
		yyerror("Expected =");
		delete node;
		return nullptr;
	}
	FuncNode *func = static_cast<FuncNode *>(node);
	CmdNode *cmd = new CmdNode(func->name, func->args, g_lingo->_compiler->_linenumber - 1);
	func->name = nullptr;
	func->args = new NodeList;
	delete func;
	return cmd;
}

%}

%union {
	Common::String *s;
	int i;
	double f;
	Director::ChunkType chunktype;
	struct {
		Common::String *eventName;
		Common::String *stmt;
	} w;

	Director::IDList *idlist;
	Director::Node *node;
	Director::NodeList *nodelist;
	Common::Array<Director::NodeList *> *branches;
}

%token tUNARY

%token<i> tINT
%token<f> tFLOAT
%token<s> tVARID tSTRING tSYMBOL
%token<s> tENDCLAUSE
%token tCAST tFIELD tSCRIPT tWINDOW tMEMBER tCASTLIB tXTRA
%token tDELETE tDOWN tELSE tEXIT tFRAME tGLOBAL tGO tHILITE tIF tIN tINTO tMACRO tRETURN
%token tMOVIE tNEXT tOF tPREVIOUS tPUT tREPEAT tSET tTHEN tTO tWHEN
%token tWITH tWHILE tFACTORY tOPEN tPLAY tINSTANCE
%token tGE tLE tEQ tNEQ tAND tOR tNOT tMOD
%token tAFTER tBEFORE tCONCAT tCONTAINS tSTARTS
%token tCHAR tCHARS tITEM tITEMS tLINE tLINES tWORD tWORDS
%token tABBREVIATED tABBREV tABBR tLONG tSHORT
%token tDATE tLAST tMENU tMENUS tMENUITEM tMENUITEMS tNUMBER tTHE tTIME tXTRAS tCASTLIBS tMEMBERS
%token tSOUND tSPRITE tINTERSECTS tWITHIN tTELL tPROPERTY
%token tON tMETHOD tENDIF tENDREPEAT tENDTELL
%token tASSERTERROR
%token tDOT tINDEX tREFPAREN tRANGE tCMDTHE // D7+

%token tCASE tCASEOF tCASELABEL tOTHERWISE tENDCASE // D5+

%type<w> tWHEN

// TOP-LEVEL STUFF
%type<node> script scriptpart
%type<nodelist> scriptpartlist

// MACRO
%type<node> macro

// FACTORY
%type<node> factory method
%type<nodelist> methodlist nonemptymethodlist
%type<node> methodlistline

// HANDLER
%type<node> handler

// GENERIC VAR STUFF
%type<s> CMDID ID
%type<idlist> idlist nonemptyidlist

// STATEMENT
%type<node> stmt stmt_insideif stmtoneliner
%type<node> proc asgn definevars
%type<node> ifstmt ifelsestmt case loop tell when
%type<branches> caselist
%type<nodelist> otherwise
%type<nodelist> cmdargs frameargs stmtlist nonemptystmtlist stmtlist_insideif nonemptystmtlist_insideif
%type<node> stmtlistline stmtlistline_insideif

// EXPRESSION
%type<node> simpleexpr_nounarymath simpleexpr
%type<node> unarymath
%type<node> expr expr_nounarymath expr_noeq sprite
%type<node> var varorchunk varorthe
%type<chunktype> chunktype
%type<node> the theobj menu thedatetime thenumberof
%type<node> writablethe writabletheobj
%type<node> list proppair
%type<node> chunk object
%type<node> primary dotbase dotted cmdbase cmddotted
%type<nodelist> dotargs
%type<nodelist> refargs wordargs parenargs proplist exprlist nonemptyexprlist

%left tAND tOR
%left '<' tLE '>' tGE tEQ tNEQ tCONTAINS tSTARTS
%left '&' tCONCAT
%left '+' '-'
%left '*' '/' tMOD
%right tUNARY
// %right tCAST tFIELD tSCRIPT tWINDOW
// %nonassoc tVARID

%destructor { delete $$; } <s>
%destructor { delete $$; } <node>

%%

// TOP-LEVEL STUFF

script: scriptpartlist					{ g_lingo->_compiler->_assemblyAST = Common::SharedPtr<Node>(new ScriptNode($scriptpartlist)); $$ = nullptr; } ;

scriptpartlist: scriptpart[item]				{
		NodeList *list = new NodeList;
		if ($item) {
			list->push_back($item);
		}
		$$ = list; }
	| scriptpartlist[prev] scriptpart[item]		{
		if ($item) {
			$prev->push_back($item);
		}
		$$ = $prev; }
	;

scriptpart:	'\n'						{ $$ = nullptr; }
	| macro
	| factory
	| handler
	| stmt
	| tENDCLAUSE endargdef '\n'			{ $$ = nullptr; delete $tENDCLAUSE; } // stray `end`s are allowed for some reason
	;

// MACRO

// Special Note  The macro keyword is retained in Director 3.0 to maintain compatibility
// with scripts developed under Version 2.0. When writing new scripts, or editing old
// scripts, you should use handlers instead of macros. (Handlers are defined with the on keyword.)
//
// Syntax:
//
// --  [comment]
// macro macroName [argument1] [, argument2]
// [, argument3]
// [statement1]
// [statement2]
//
// Keyword.  Defines a macro. A macro is a multiple-line script defined
// in the Text window. Macros can accept arguments (inputs) and
// optionally return a result. Macros can call other macros and can be
// called from any other script or factory.
//
// The first line of a castmember in the Text window that contains a macro must be
// a comment (--). You can define more than one macro in a given text castmember.
// The macro definition ends where the next macro (or factory) begins.
//
// See also:
//   on keyword

macro: tMACRO ID idlist '\n' stmtlist	{ $$ = new HandlerNode($ID, $idlist, $stmtlist); }
	| tMACRO ID idlist error '\n' stmtlist	{ TRIM_GARBAGE($$, new HandlerNode($ID, $idlist, $stmtlist)); }
	;

// FACTORY

factory: tFACTORY ID '\n' methodlist	{ $$ = new FactoryNode($ID, $methodlist); }
	| tFACTORY ID error '\n' methodlist	{ TRIM_GARBAGE($$, new FactoryNode($ID, $methodlist)); }
	;

method: tMETHOD ID idlist '\n' stmtlist	{ $$ = new HandlerNode($ID, $idlist, $stmtlist); }
	|  tMETHOD ID idlist error '\n' stmtlist	{ TRIM_GARBAGE($$, new HandlerNode($ID, $idlist, $stmtlist)); }
	;

methodlist: /* empty */				{ $$ = new NodeList; }
	| nonemptymethodlist
	;

nonemptymethodlist: methodlistline[item]			{
		NodeList *list = new NodeList;
		if ($item) {
			list->push_back($item);
		}
		$$ = list; }
	| nonemptymethodlist[prev] methodlistline[item]	{
		if ($item) {
			$prev->push_back($item);
		}
		$$ = $prev; }
	;

methodlistline: '\n'				{ $$ = nullptr; }
	| method
	| tENDCLAUSE endargdef '\n'			{ $$ = nullptr; delete $tENDCLAUSE; } // stray `end`s are allowed for some reason
	;

// HANDLER

handler: tON ID idlist '\n' stmtlist tENDCLAUSE endargdef '\n' {	// D3
		$$ = new HandlerNode($ID, $idlist, $stmtlist);
		checkEnd($tENDCLAUSE, $ID, false);
		delete $tENDCLAUSE; }
	| tON ID idlist error '\n' stmtlist tENDCLAUSE endargdef '\n' {	// D3
		TRIM_GARBAGE($$, new HandlerNode($ID, $idlist, $stmtlist));
		checkEnd($tENDCLAUSE, $ID, false);
		delete $tENDCLAUSE; }
	| tON ID idlist '\n' stmtlist {	// D4. No 'end' clause
		$$ = new HandlerNode($ID, $idlist, $stmtlist); }
	| tON ID idlist error '\n' stmtlist {	// D4. No 'end' clause
		TRIM_GARBAGE($$, new HandlerNode($ID, $idlist, $stmtlist)); }
	;

endargdef:	/* nothing */
	| ID						{ delete $ID; }
	| endargdef ',' ID			{ delete $ID; }
	;

// GENERIC VAR STUFF

// This is only the identifiers that can appaear at the start of a line
// and will not conflict with other statement types.
CMDID: tVARID
	| tABBREVIATED	{ $$ = new Common::String("abbreviated"); }
	| tABBREV		{ $$ = new Common::String("abbrev"); }
	| tABBR			{ $$ = new Common::String("abbr"); }
	| tAFTER		{ $$ = new Common::String("after"); }
	| tBEFORE		{ $$ = new Common::String("before"); }
	| tCAST			{ $$ = new Common::String("cast"); }
	| tCASTLIB		{ $$ = new Common::String("castLib"); }
	| tCHAR			{ $$ = new Common::String("char"); }
	| tCHARS		{ $$ = new Common::String("chars"); }
	| tDATE			{ $$ = new Common::String("date"); }
	| tDELETE		{ $$ = new Common::String("delete"); }
	| tDOWN			{ $$ = new Common::String("down"); }
	| tFIELD		{ $$ = new Common::String("field"); }
	| tFRAME		{ $$ = new Common::String("frame"); }
	| tHILITE		{ $$ = new Common::String("hilite"); }
	| tIN			{ $$ = new Common::String("in"); }
	| tINTERSECTS	{ $$ = new Common::String("intersects"); }
	| tINTO			{ $$ = new Common::String("into"); }
	| tITEM			{ $$ = new Common::String("item"); }
	| tITEMS		{ $$ = new Common::String("items"); }
	| tLAST			{ $$ = new Common::String("last"); }
	| tLINE			{ $$ = new Common::String("line"); }
	| tLINES		{ $$ = new Common::String("lines"); }
	| tLONG			{ $$ = new Common::String("long"); }
	| tMEMBER		{ $$ = new Common::String("member"); }
	| tMENU			{ $$ = new Common::String("menu"); }
	| tMENUITEM		{ $$ = new Common::String("menuItem"); }
	| tMENUITEMS	{ $$ = new Common::String("menuItems"); }
	| tMOVIE		{ $$ = new Common::String("movie"); }
	| tNEXT			{ $$ = new Common::String("next"); }
	| tNUMBER		{ $$ = new Common::String("number"); }
	| tOF			{ $$ = new Common::String("of"); }
	| tPREVIOUS		{ $$ = new Common::String("previous"); }
	| tREPEAT		{ $$ = new Common::String("repeat"); }
	| tSCRIPT		{ $$ = new Common::String("script"); }
	| tASSERTERROR	{ $$ = new Common::String("scummvmAssertError"); }
	| tSHORT		{ $$ = new Common::String("short"); }
	| tSOUND		{ $$ = new Common::String("sound"); }
	| tSPRITE		{ $$ = new Common::String("sprite"); }
	| tTHE			{ $$ = new Common::String("the"); }
	| tTIME			{ $$ = new Common::String("time"); }
	| tTO			{ $$ = new Common::String("to"); }
	| tWHILE		{ $$ = new Common::String("while"); }
	| tWINDOW		{ $$ = new Common::String("window"); }
	| tXTRA			{ $$ = new Common::String("xtra"); }
	| tWITH			{ $$ = new Common::String("with"); }
	| tWITHIN		{ $$ = new Common::String("within"); }
	| tWORD			{ $$ = new Common::String("word"); }
	| tWORDS		{ $$ = new Common::String("words"); }
	;

ID: CMDID
	| tELSE			{ $$ = new Common::String("else"); }
	| tENDCLAUSE	{ $$ = new Common::String("end"); delete $tENDCLAUSE; }
	| tEXIT			{ $$ = new Common::String("exit"); }
	| tFACTORY		{ $$ = new Common::String("factory"); }
	| tGLOBAL		{ $$ = new Common::String("global"); }
	| tGO			{ $$ = new Common::String("go"); }
	| tIF			{ $$ = new Common::String("if"); }
	| tINSTANCE		{ $$ = new Common::String("instance"); }
	| tMACRO		{ $$ = new Common::String("macro"); }
	| tMETHOD		{ $$ = new Common::String("method"); }
	| tON			{ $$ = new Common::String("on"); }
	| tOPEN			{ $$ = new Common::String("open"); }
	| tPLAY			{ $$ = new Common::String("play"); }
	| tPROPERTY		{ $$ = new Common::String("property"); }
	| tPUT			{ $$ = new Common::String("put"); }
	| tRETURN		{ $$ = new Common::String("return"); }
	| tSET			{ $$ = new Common::String("set"); }
	| tTELL			{ $$ = new Common::String("tell"); }
	| tTHEN			{ $$ = new Common::String("then"); }
	;

idlist: /* empty */					{ $$ = new IDList; }
	| nonemptyidlist
	| nonemptyidlist ',' // allow trailing comma
	;

nonemptyidlist: ID[item]					{
		Common::Array<Common::String *> *list = new IDList;
		list->push_back($item);
		$$ = list; }
	| nonemptyidlist[prev] ',' ID[item]		{
		$prev->push_back($item);
		$$ = $prev; }
	;

// STATEMENT
// N.B. A statement must always be terminated by a '\n' symbol.
// Sometimes this '\n' is in a nested statement (e.g. tIF expr tTHEN stmt).
// It may not look like there's a '\n', but it's there.

stmt: stmt_insideif
	| tENDIF '\n'						{ $$ = nullptr; } // stray `end if`s are allowed for some reason
	;

stmt_insideif: stmtoneliner
	| ifstmt
	| ifelsestmt
	| case
	| loop
	| tell
	| when
	;

stmtoneliner: proc
	| asgn
	| definevars
	;

proc: CMDID cmdargs '\n'				{ $$ = new CmdNode($CMDID, $cmdargs, g_lingo->_compiler->_linenumber - 1); }
	| CMDID cmdargs error '\n'			{ TRIM_GARBAGE($$, new CmdNode($CMDID, $cmdargs, g_lingo->_compiler->_linenumber - 1)); }
	| tPUT cmdargs '\n'					{ $$ = new CmdNode(new Common::String("put"), $cmdargs, g_lingo->_compiler->_linenumber - 1); }
	| tPUT cmdargs error '\n'					{ TRIM_GARBAGE($$, new CmdNode(new Common::String("put"), $cmdargs, g_lingo->_compiler->_linenumber - 1)); }
	| tGO cmdargs '\n'					{ $$ = new CmdNode(new Common::String("go"), $cmdargs, g_lingo->_compiler->_linenumber - 1); }
	| tGO cmdargs error '\n'					{ TRIM_GARBAGE($$, new CmdNode(new Common::String("go"), $cmdargs, g_lingo->_compiler->_linenumber - 1)); }
	| tGO frameargs '\n'				{ $$ = new CmdNode(new Common::String("go"), $frameargs, g_lingo->_compiler->_linenumber - 1); }
	| tGO frameargs error '\n'				{ TRIM_GARBAGE($$, new CmdNode(new Common::String("go"), $frameargs, g_lingo->_compiler->_linenumber - 1)); }
	| tPLAY cmdargs '\n'				{ $$ = new CmdNode(new Common::String("play"), $cmdargs, g_lingo->_compiler->_linenumber - 1); }
	| tPLAY cmdargs error '\n'				{ TRIM_GARBAGE($$, new CmdNode(new Common::String("play"), $cmdargs, g_lingo->_compiler->_linenumber - 1)); }
	| tPLAY frameargs '\n'				{ $$ = new CmdNode(new Common::String("play"), $frameargs, g_lingo->_compiler->_linenumber - 1); }
	| tPLAY frameargs error '\n'				{ TRIM_GARBAGE($$, new CmdNode(new Common::String("play"), $frameargs, g_lingo->_compiler->_linenumber - 1)); }
	| tOPEN cmdargs '\n'				{ $$ = new CmdNode(new Common::String("open"), $cmdargs, g_lingo->_compiler->_linenumber - 1); }
	| tOPEN cmdargs error '\n'				{ TRIM_GARBAGE($$, new CmdNode(new Common::String("open"), $cmdargs, g_lingo->_compiler->_linenumber - 1)); }
	| tOPEN expr[arg1] tWITH expr[arg2] '\n' {
		NodeList *args = new NodeList;
		args->push_back($arg1);
		args->push_back($arg2);
		$$ = new CmdNode(new Common::String("open"), args, g_lingo->_compiler->_linenumber - 1); }
	| tNEXT tREPEAT '\n'				{ $$ = new NextRepeatNode(); }
	| tNEXT tREPEAT error '\n'				{ TRIM_GARBAGE($$, new NextRepeatNode()); }
	| tEXIT tREPEAT '\n'				{ $$ = new ExitRepeatNode(); }
	| tEXIT tREPEAT error '\n'				{ TRIM_GARBAGE($$, new ExitRepeatNode()); }
	| tEXIT '\n'						{ $$ = new ExitNode(); }
	| tEXIT error '\n'						{ TRIM_GARBAGE($$, new ExitNode()); }
	| tRETURN '\n'						{ $$ = new ReturnNode(nullptr); }
	| tRETURN error '\n'						{
		if (g_lingo->_compiler->_needOperands) {
			g_lingo->_compiler->_missingOperand = true;
			$$ = nullptr;
			YYABORT;
		}
		TRIM_GARBAGE($$, new ReturnNode(nullptr)); }
	| tRETURN expr '\n'					{ $$ = new ReturnNode($expr); }
	| tRETURN expr error '\n'					{
		if (g_lingo->_compiler->_missingOperand) {
			delete $expr;
			$$ = nullptr;
			YYABORT;
		}
		TRIM_GARBAGE($$, new ReturnNode($expr)); }
	| tDELETE chunk '\n'				{ $$ = new DeleteNode($chunk); }
	| tDELETE chunk error '\n'				{ TRIM_GARBAGE($$, new DeleteNode($chunk)); }
	| tHILITE chunk '\n'				{ $$ = new HiliteNode($chunk); }
	| tHILITE chunk error '\n'				{ TRIM_GARBAGE($$, new HiliteNode($chunk)); }
	| tASSERTERROR stmtoneliner			{ $$ = new AssertErrorNode($stmtoneliner); }
	| cmddotted '\n'					{ $$ = dotCmd($cmddotted); if (!$$) YYABORT; }	// D7
	| tDELETE dotted '\n'				{ $$ = new DeleteNode(dotTarget($dotted)); }	// D7
	| tHILITE dotted '\n'				{ $$ = new HiliteNode(dotTarget($dotted)); }	// D7
	;

cmdargs: /* empty */									{
		// This matches `cmd`
		$$ = new NodeList; }
	| expr trailingcomma								{
		// This matches `cmd arg` and `cmd(arg)`
		NodeList *args = new NodeList;
		args->push_back($expr);
		$$ = args; }
	| expr ',' nonemptyexprlist[args] trailingcomma		{
		// This matches `cmd arg, ...)
		$args->insert_at(0, $expr);
		$$ = $args; }
	| expr expr_nounarymath trailingcomma				{
		// This matches `cmd arg arg`
		NodeList *args = new NodeList;
		args->push_back($expr);
		args->push_back($expr_nounarymath);
		$$ = args; }
	| expr expr_nounarymath ',' nonemptyexprlist[args] trailingcomma	{
		// This matches `cmd arg arg, ...`
		$args->insert_at(0, $expr_nounarymath);
		$args->insert_at(0, $expr);
		$$ = $args; }
	| '(' ')'							{
		// This matches `cmd()`
		$$ = new NodeList; }
	| '(' expr ',' ')' {
		// This matches `cmd(arg,)`
		NodeList *args = new NodeList;
		args->push_back($expr);
		$$ = args; }
	| '(' expr ',' nonemptyexprlist[args] trailingcomma ')' {
		// This matches `cmd(arg, ...)`
		$args->insert_at(0, $expr);
		$$ = $args; }
	| '(' var[method] expr_nounarymath trailingcomma ')'	{
		// This matches `obj(method arg)`
		NodeList *args = new NodeList;
		args->push_back($method);
		args->push_back($expr_nounarymath);
		$$ = args; }
	| '(' var[method] expr_nounarymath ',' nonemptyexprlist[args] trailingcomma ')'	{
		// This matches `obj(method arg, ...)`
		$args->insert_at(0, $expr_nounarymath);
		$args->insert_at(0, $method);
		$$ = $args; }
	;

trailingcomma: /* empty */ | ',' ;

frameargs:
	// On the off chance that we encounter something like `play frame done`
	// we will wrap the frame arg in a FrameNode. This has no purpose other than
	// to avoid detecting this case as `play done`.
	tFRAME expr[frame]						{
		// This matches `play frame arg`
		NodeList *args = new NodeList;
		args->push_back(new FrameNode($frame));
		$$ = args; }
	| tMOVIE expr[movie]							{
		// This matches `play movie arg`
		NodeList *args = new NodeList;
		args->push_back(new IntNode(1));
		args->push_back(new MovieNode($movie));
		$$ = args; }
	| tFRAME expr[frame] tOF tMOVIE expr[movie]		{
		// This matches `play frame arg of movie arg`
		NodeList *args = new NodeList;
		args->push_back(new FrameNode($frame));
		args->push_back(new MovieNode($movie));
		$$ = args; }
	| expr[frame] tOF tMOVIE expr[movie]			{
		// This matches `play arg of movie arg` (weird but valid)
		NodeList *args = new NodeList;
		args->push_back($frame);
		args->push_back(new MovieNode($movie));
		$$ = args; }
	| tFRAME expr[frame] expr_nounarymath[movie]	{
		// This matches `play frame arg arg` (also weird but valid)
		NodeList *args = new NodeList;
		args->push_back(new FrameNode($frame));
		args->push_back($movie);
		$$ = args; }
	;

asgn: tPUT expr tINTO varorchunk '\n'	{ $$ = new PutIntoNode($expr, $varorchunk); }
	| tPUT expr tINTO varorchunk error '\n'	{ TRIM_GARBAGE($$, new PutIntoNode($expr, $varorchunk)); }
	| tPUT expr tAFTER varorchunk '\n'	{ $$ = new PutAfterNode($expr, $varorchunk); }
	| tPUT expr tAFTER varorchunk error '\n'	{ TRIM_GARBAGE($$, new PutAfterNode($expr, $varorchunk)); }
	| tPUT expr tBEFORE varorchunk '\n'	{ $$ = new PutBeforeNode($expr, $varorchunk); }
	| tPUT expr tBEFORE varorchunk error '\n'	{ TRIM_GARBAGE($$, new PutBeforeNode($expr, $varorchunk)); }
	| tSET varorthe to expr '\n'		{ $$ = new SetNode($varorthe, $expr); }
	| tSET varorthe to expr error '\n'	{ TRIM_GARBAGE($$, new SetNode($varorthe, $expr)); }
	| CMDID tEQ expr '\n'				{ // D7
		if (g_director->getVersion() >= 700) {
			$$ = new SetNode(new VarNode($CMDID), $expr);
		} else {
			yyerror("syntax error, unexpected tEQ");
			delete $expr;
			TRIM_GARBAGE($$, new CmdNode($CMDID, new NodeList, g_lingo->_compiler->_linenumber - 1));
		} }
	| cmddotted tEQ expr '\n'			{ $$ = dotAssign($cmddotted, $expr); if (!$$) YYABORT; }	// D7
	| tCMDTHE ID tEQ expr '\n'			{ $$ = new SetNode(new TheNode($ID), $expr); }	// D7
	| tCMDTHE ID tOF writabletheobj tEQ expr '\n'	{ $$ = new SetNode(new TheOfNode($ID, $writabletheobj), $expr); }	// D7
	| tSET dotted to expr '\n'			{ $$ = dotAssign($dotted, $expr); if (!$$) YYABORT; }	// D7
	| tPUT expr tINTO dotted '\n'		{ $$ = new PutIntoNode($expr, dotTarget($dotted)); }	// D7
	| tPUT expr tAFTER dotted '\n'		{ $$ = new PutAfterNode($expr, dotTarget($dotted)); }	// D7
	| tPUT expr tBEFORE dotted '\n'		{ $$ = new PutBeforeNode($expr, dotTarget($dotted)); }	// D7
	;

to: tTO | tEQ ;

definevars: tGLOBAL idlist '\n'			{ $$ = new GlobalNode($idlist); }
	| tGLOBAL idlist error '\n'			{ TRIM_GARBAGE($$, new GlobalNode($idlist)); }
	| tPROPERTY idlist '\n'				{ $$ = new PropertyNode($idlist); }
	| tPROPERTY idlist error '\n'				{ TRIM_GARBAGE($$, new PropertyNode($idlist)); }
	| tINSTANCE idlist '\n'				{ $$ = new InstanceNode($idlist); }
	| tINSTANCE idlist error '\n'				{ TRIM_GARBAGE($$, new InstanceNode($idlist)); }
	;

ifstmt: tIF expr tTHEN stmt {
		NodeList *stmtlist = new NodeList;
		stmtlist->push_back($stmt);
		$$ = new IfStmtNode($expr, stmtlist); }
	| tIF expr tTHEN '\n' stmtlist_insideif endif {
		$$ = new IfStmtNode($expr, $stmtlist_insideif); }
	| tIF expr tTHEN error '\n' stmtlist_insideif endif {
		TRIM_GARBAGE($$, new IfStmtNode($expr, $stmtlist_insideif)); }
	;

ifelsestmt: tIF expr tTHEN stmt[stmt1] tELSE stmt[stmt2] {
		NodeList *stmtlist1 = new NodeList;
		stmtlist1->push_back($stmt1);
		NodeList *stmtlist2 = new NodeList;
		stmtlist2->push_back($stmt2);
		$$ = new IfElseStmtNode($expr, stmtlist1, stmtlist2); }
	| tIF expr tTHEN stmt[stmt1] tELSE '\n' stmtlist_insideif[stmtlist2] endif {
		NodeList *stmtlist1 = new NodeList;
		stmtlist1->push_back($stmt1);
		$$ = new IfElseStmtNode($expr, stmtlist1, $stmtlist2); }
	| tIF expr tTHEN '\n' stmtlist_insideif[stmtlist1] tELSE stmt[stmt2] {
		NodeList *stmtlist2 = new NodeList;
		stmtlist2->push_back($stmt2);
		$$ = new IfElseStmtNode($expr, $stmtlist1, stmtlist2); }
	| tIF expr tTHEN '\n' stmtlist_insideif[stmtlist1] tELSE '\n' stmtlist_insideif[stmtlist2] endif {
		$$ = new IfElseStmtNode($expr, $stmtlist1, $stmtlist2); }
	;

endif: /* empty */	{
		LingoCompiler *compiler = g_lingo->_compiler;
		warning("LingoCompiler::parse: no end if at line %d col %d in %s id: %d",
			compiler->_linenumber, compiler->_colnumber, scriptType2str(compiler->_assemblyContext->_scriptType),
			compiler->_assemblyContext->_id);

		}
	| tENDIF '\n' ;

// The lexer returns tCASEOF for the `of` at the end of the line, and tCASELABEL
// at the start of lines with the values of a branch.
case: tCASE expr tCASEOF '\n' caselist otherwise tENDCASE '\n'	{ $$ = new CaseNode($expr, $caselist, $otherwise); } ;

caselist: /* empty */				{ $$ = new Common::Array<NodeList *>; }
	| caselist[prev] '\n'			{ $$ = $prev; }
	| caselist[prev] tCASELABEL nonemptyexprlist[values] ':' stmtlist	{
		$prev->push_back($values);
		$prev->push_back($stmtlist);
		$$ = $prev; }
	;

otherwise: /* empty */				{ $$ = new NodeList; }
	| tOTHERWISE ':' stmtlist		{ $$ = $stmtlist; }
	| tOTHERWISE stmtlist			{ $$ = $stmtlist; }
	;

loop: tREPEAT tWHILE expr '\n' stmtlist tENDREPEAT '\n' {
		$$ = new RepeatWhileNode($expr, $stmtlist); }
	| tREPEAT tWHILE expr error '\n' stmtlist tENDREPEAT '\n' {
		TRIM_GARBAGE($$, new RepeatWhileNode($expr, $stmtlist)); }
	| tREPEAT tWITH ID tEQ expr[start] tTO expr[end] '\n' stmtlist tENDREPEAT '\n' {
		$$ = new RepeatWithToNode($ID, $start, false, $end, $stmtlist); }
	| tREPEAT tWITH ID tEQ expr[start] tTO expr[end] error '\n' stmtlist tENDREPEAT '\n' {
		TRIM_GARBAGE($$, new RepeatWithToNode($ID, $start, false, $end, $stmtlist)); }
	| tREPEAT tWITH ID tEQ expr[start] tDOWN tTO expr[end] '\n' stmtlist tENDREPEAT '\n' {
		$$ = new RepeatWithToNode($ID, $start, true, $end, $stmtlist); }
	| tREPEAT tWITH ID tEQ expr[start] tDOWN tTO expr[end] error '\n' stmtlist tENDREPEAT '\n' {
		TRIM_GARBAGE($$, new RepeatWithToNode($ID, $start, true, $end, $stmtlist)); }
	| tREPEAT tWITH ID tIN expr '\n' stmtlist tENDREPEAT '\n' {
		$$ = new RepeatWithInNode($ID, $expr, $stmtlist); }
	| tREPEAT tWITH ID tIN expr error '\n' stmtlist tENDREPEAT '\n' {
		TRIM_GARBAGE($$, new RepeatWithInNode($ID, $expr, $stmtlist)); }
	;

tell: tTELL expr tTO stmtoneliner				{
		NodeList *stmtlist = new NodeList;
		stmtlist->push_back($stmtoneliner);
		$$ = new TellNode($expr, stmtlist); }
	| tTELL expr '\n' stmtlist tENDTELL '\n'	{
		$$ = new TellNode($expr, $stmtlist); }
	| tTELL expr error '\n' stmtlist tENDTELL '\n'	{
		TRIM_GARBAGE($$, new TellNode($expr, $stmtlist)); }
	;

when: tWHEN '\n'					{ $$ = new WhenNode($tWHEN.eventName, $tWHEN.stmt); } ;

stmtlist: /* empty */				{ $$ = new NodeList; }
	| nonemptystmtlist
	;

nonemptystmtlist:
	stmtlistline[item]					{
		NodeList *list = new NodeList;
		if ($item) {
			list->push_back($item);
		}
		$$ = list; }
	| nonemptystmtlist[prev] stmtlistline[item]	{
		if ($item) {
			$prev->push_back($item);
		}
		$$ = $prev; }
	;

stmtlistline: '\n'					{ $$ = nullptr; }
	| stmt
	;

stmtlist_insideif: /* empty */		{ $$ = new NodeList; }
	| nonemptystmtlist_insideif
	;

nonemptystmtlist_insideif:
	stmtlistline_insideif[item]		{
		NodeList *list = new NodeList;
		if ($item) {
			list->push_back($item);
		}
		$$ = list; }
	| nonemptystmtlist_insideif[prev] stmtlistline_insideif[item]	{
		if ($item) {
			$prev->push_back($item);
		}
		$$ = $prev; }
	;

stmtlistline_insideif: '\n'			{ $$ = nullptr; }
	| stmt_insideif
	;

// EXPRESSION

simpleexpr_nounarymath: primary
	| dotted
	| tNOT simpleexpr[arg]  %prec tUNARY	{ $$ = new UnaryOpNode(LC::c_not, $arg); }
	| chunk
	| object
	| the
	;

// What a dot or an index can follow
primary:
	  tINT							{ $$ = new IntNode($tINT); }
	| tFLOAT						{ $$ = new FloatNode($tFLOAT); }
	| tSYMBOL						{ $$ = new SymbolNode($tSYMBOL); }	// D3
	| tSTRING						{ $$ = new StringNode($tSTRING); }
	| ID '(' ')'					{ $$ = new FuncNode($ID, new NodeList); }
	| ID '(' nonemptyexprlist[args] trailingcomma ')'	{ $$ = new FuncNode($ID, $args); }
	| ID '(' var[method] expr_nounarymath trailingcomma ')'	{
		// This matches `obj(method arg)`
		NodeList *args = new NodeList;
		args->push_back($method);
		args->push_back($expr_nounarymath);
		$$ = new FuncNode($ID, args); }
	| ID '(' var[method] expr_nounarymath ',' nonemptyexprlist[args] trailingcomma ')'	{
		// This matches `obj(method arg, ...)`
		$args->insert_at(0, $expr_nounarymath);
		$args->insert_at(0, $method);
		$$ = new FuncNode($ID, $args); }
	| ID tREFPAREN dotargs			{ $$ = new FuncNode($ID, $dotargs); }
	| '(' expr ')'					{ $$ = $expr; }
	| tTHE ID						{ $$ = new TheNode($ID); }
	| var
	| list
	;

dotbase: primary
	| dotted
	;

// The lexer returns these tokens only in D7 and later. tREFPAREN is the parenthesis
// of a function or a method which something follows, so that `member("x").text` is
// not taken for `member (("x").text)`.
dotted: dotbase tDOT tVARID			{ $$ = dotProp($dotbase, $tVARID); }
	| dotbase tDOT tVARID tREFPAREN dotargs	{ $$ = dotMethod($dotbase, $tVARID, $dotargs); }
	| dotbase tINDEX expr ']'		{ $$ = dotIndex($dotbase, $expr, nullptr); }
	| dotbase tINDEX expr[start] tRANGE expr[end] ']'	{ $$ = dotIndex($dotbase, $start, $end); }
	;

dotargs: ')'						{ $$ = new NodeList; }
	| nonemptyexprlist[args] trailingcomma ')'	{ $$ = $args; }
	;

// The same at the start of a statement, which can't be a keyword like `else`
cmdbase: CMDID						{ $$ = new VarNode($CMDID); }
	| CMDID tREFPAREN dotargs		{ $$ = new FuncNode($CMDID, $dotargs); }
	| tCMDTHE ID					{ $$ = new TheNode($ID); }
	| '(' expr ')'					{ $$ = $expr; }
	| cmddotted
	;

cmddotted: cmdbase tDOT tVARID			{ $$ = dotProp($cmdbase, $tVARID); }
	| cmdbase tDOT tVARID tREFPAREN dotargs	{ $$ = dotMethod($cmdbase, $tVARID, $dotargs); }
	| cmdbase tINDEX expr ']'		{ $$ = dotIndex($cmdbase, $expr, nullptr); }
	| cmdbase tINDEX expr[start] tRANGE expr[end] ']'	{ $$ = dotIndex($cmdbase, $start, $end); }
	;

var: ID							{ $$ = new VarNode($ID); } ;

varorchunk: var
	| chunk
	;

varorthe: var
	| writablethe
	;

chunk: tFIELD simpleexpr[m] tOF tCASTLIB simpleexpr[l] {
		NodeList *args = new NodeList;
		args->push_back($m);
		args->push_back($l);
		$$ = new FuncNode(new Common::String("field"), args);	}
	| tFIELD refargs		{ $$ = new FuncNode(new Common::String("field"), $refargs); }
	| tCAST simpleexpr_nounarymath[m] tOF tCASTLIB simpleexpr[l] {
		NodeList *args = new NodeList;
		args->push_back($m);
		args->push_back($l);
		$$ = new FuncNode(new Common::String("cast"), args);	}
	| tCAST wordargs			{ $$ = new FuncNode(new Common::String("cast"), $wordargs); }
	| tMEMBER simpleexpr_nounarymath[m] tOF tCASTLIB simpleexpr[l] {
		NodeList *args = new NodeList;
		args->push_back($m);
		args->push_back($l);
		$$ = new FuncNode(new Common::String("member"), args);	}
	| tMEMBER wordargs		{ $$ = new FuncNode(new Common::String("member"), $wordargs); }
	| tCASTLIB wordargs		{ $$ = new FuncNode(new Common::String("castLib"), $wordargs); }
	| tCHAR expr[idx] tOF simpleexpr[src]	{
		$$ = new ChunkExprNode(kChunkChar, $idx, nullptr, $src); }
	| tCHAR expr[start] tTO expr[end] tOF simpleexpr[src]	{
		$$ = new ChunkExprNode(kChunkChar, $start, $end, $src); }
	| tWORD expr[idx] tOF simpleexpr[src]	{
		$$ = new ChunkExprNode(kChunkWord, $idx, nullptr, $src); }
	| tWORD expr[start] tTO expr[end] tOF simpleexpr[src]	{
		$$ = new ChunkExprNode(kChunkWord, $start, $end, $src); }
	| tITEM expr[idx] tOF simpleexpr[src]	{
		$$ = new ChunkExprNode(kChunkItem, $idx, nullptr, $src); }
	| tITEM expr[start] tTO expr[end] tOF simpleexpr[src]	{
		$$ = new ChunkExprNode(kChunkItem, $start, $end, $src); }
	| tLINE expr[idx] tOF simpleexpr[src]	{
		$$ = new ChunkExprNode(kChunkLine, $idx, nullptr, $src); }
	| tLINE expr[start] tTO expr[end] tOF simpleexpr[src]	{
		$$ = new ChunkExprNode(kChunkLine, $start, $end, $src); }
	| tTHE tLAST chunktype inof simpleexpr	{ $$ = new TheLastNode($chunktype, $simpleexpr); }
	;

chunktype: tCHAR				{ $$ = kChunkChar; }
	| tWORD						{ $$ = kChunkWord; }
	| tITEM						{ $$ = kChunkItem; }
	| tLINE						{ $$ = kChunkLine; }
	;

object: tSCRIPT wordargs		{ $$ = new FuncNode(new Common::String("script"), $wordargs); }
	| tWINDOW wordargs		{ $$ = new FuncNode(new Common::String("window"), $wordargs); }
	| tXTRA wordargs			{ $$ = new FuncNode(new Common::String("xtra"), $wordargs); }	// D5
	;

// The arguments of a word which is a variable if an operator follows:
// `member - 1` is a subtraction, but `field -1` a reference
wordargs: simpleexpr_nounarymath				{
		NodeList *args = new NodeList;
		args->push_back($simpleexpr_nounarymath);
		$$ = args; }
	| parenargs
	;

refargs: simpleexpr								{
		// This matches `ref arg` and `ref(arg)`
		NodeList *args = new NodeList;
		args->push_back($simpleexpr);
		$$ = args; }
	| parenargs
	;

parenargs: '(' ')'									{
		// This matches `ref()`
		$$ = new NodeList; }
	| '(' expr ',' ')' {
		// This matches `ref(arg,)`
		NodeList *args = new NodeList;
		args->push_back($expr);
		$$ = args; }
	| '(' expr ',' nonemptyexprlist[args] trailingcomma ')'	{
		// This matches `ref(arg, ...)`
		$args->insert_at(0, $expr);
		$$ = $args; }
	;

the: tTHE ID tOF theobj				{ $$ = new TheOfNode($ID, $theobj); }
	| tTHE tNUMBER tOF theobj			{ $$ = new TheOfNode(new Common::String("number"), $theobj); }
	| thedatetime
	| thenumberof
	;

theobj: simpleexpr
	| menu
	| tMENUITEM simpleexpr[item] tOF tMENU simpleexpr[menu]	{ $$ = new MenuItemNode($item, $menu); }
	| tSOUND simpleexpr[arg]			{ $$ = new SoundNode($arg); }
	| tSPRITE simpleexpr[arg]			{ $$ = new SpriteNode($arg); }
	;

menu: tMENU	simpleexpr[arg]				{ $$ = new MenuNode($arg); } ;

thedatetime: tTHE tABBREVIATED tDATE	{ $$ = new TheDateTimeNode(kTheAbbr, kTheDate); }
	| tTHE tABBREVIATED tTIME			{ $$ = new TheDateTimeNode(kTheAbbr, kTheTime); }
	| tTHE tABBREV tDATE				{ $$ = new TheDateTimeNode(kTheAbbr, kTheDate); }
	| tTHE tABBREV tTIME				{ $$ = new TheDateTimeNode(kTheAbbr, kTheTime); }
	| tTHE tABBR tDATE					{ $$ = new TheDateTimeNode(kTheAbbr, kTheDate); }
	| tTHE tABBR tTIME					{ $$ = new TheDateTimeNode(kTheAbbr, kTheTime); }
	| tTHE tLONG tDATE					{ $$ = new TheDateTimeNode(kTheLong, kTheDate); }
	| tTHE tLONG tTIME					{ $$ = new TheDateTimeNode(kTheLong, kTheTime); }
	| tTHE tSHORT tDATE					{ $$ = new TheDateTimeNode(kTheShort, kTheDate); }
	| tTHE tSHORT tTIME					{ $$ = new TheDateTimeNode(kTheShort, kTheTime); }
	;

thenumberof:
	  tTHE tNUMBER tOF tCHARS inof simpleexpr	{ $$ = new TheNumberOfNode(kNumberOfChars, $simpleexpr); }
	| tTHE tNUMBER tOF tWORDS inof simpleexpr	{ $$ = new TheNumberOfNode(kNumberOfWords, $simpleexpr); }
	| tTHE tNUMBER tOF tITEMS inof simpleexpr	{ $$ = new TheNumberOfNode(kNumberOfItems, $simpleexpr); }
	| tTHE tNUMBER tOF tLINES inof simpleexpr	{ $$ = new TheNumberOfNode(kNumberOfLines, $simpleexpr); }
	| tTHE tNUMBER tOF tMENUITEMS inof menu		{ $$ = new TheNumberOfNode(kNumberOfMenuItems, $menu); }
	| tTHE tNUMBER tOF tMENUS					{ $$ = new TheNumberOfNode(kNumberOfMenus, nullptr); }
	| tTHE tNUMBER tOF tXTRAS					{ $$ = new TheNumberOfNode(kNumberOfXtras, nullptr); } // D5
	| tTHE tNUMBER tOF tCASTLIBS				{ $$ = new TheNumberOfNode(kNumberOfCastlibs, nullptr); } // D5
	| tTHE tNUMBER tOF tMEMBERS					{ $$ = new TheNumberOfNode(kNumberOfMembers, nullptr); } // D3
	| tTHE tNUMBER tOF tMEMBERS tOF simpleexpr	{ $$ = new TheNumberOfNode(kNumberOfMembers, $simpleexpr); } // D5
	;

inof: tIN | tOF ;

writablethe: tTHE ID					{ $$ = new TheNode($ID); }
	| tTHE ID tOF writabletheobj		{ $$ = new TheOfNode($ID, $writabletheobj); }
	;

writabletheobj: simpleexpr
	| tMENU	expr_noeq[arg]				{ $$ = new MenuNode($arg); } ;
	| tMENUITEM expr_noeq[item] tOF tMENU expr_noeq[menu]	{ $$ = new MenuItemNode($item, $menu); }
	| tSOUND expr_noeq[arg]				{ $$ = new SoundNode($arg); }
	| tSPRITE expr_noeq[arg]			{ $$ = new SpriteNode($arg); }
	| tMEMBERS							{ $$ = new VarNode(new Common::String("castMembers")); }
	;

list: '[' exprlist ']'			{ $$ = new ListNode($exprlist); }
	| '[' ':' ']'				{ $$ = new PropListNode(new NodeList); }
	| '[' proplist ']'			{ $$ = new PropListNode($proplist); }
	;

// A property list must start with a proppair, but it may be followed by
// keyless expressions, which will be compiled as equivalent to the
// proppair <index>: <expr>.
proplist: proppair[item]				{
		NodeList *list = new NodeList;
		list->push_back($item);
		$$ = list; }
	| proplist[prev] ',' proppair[item]	{
		$prev->push_back($item);
		$$ = $prev; }
	| proplist[prev] ',' expr[item]	{
		$prev->push_back($item);
		$$ = $prev; }
	;

proppair: tSYMBOL ':' expr		{ $$ = new PropPairNode(new SymbolNode($tSYMBOL), $expr); }
	| ID ':' expr				{ $$ = new PropPairNode(new SymbolNode($ID), $expr); }
	| tSTRING ':' expr 			{ $$ = new PropPairNode(new StringNode($tSTRING), $expr); }
	| tINT ':' expr             { $$ = new PropPairNode(new IntNode($tINT), $expr); }
	| tFLOAT ':' expr           { $$ = new PropPairNode(new FloatNode($tFLOAT), $expr); }
	;

unarymath: '+' simpleexpr[arg]  %prec tUNARY	{ $$ = $arg; }
	| '-' simpleexpr[arg]  %prec tUNARY			{ $$ = new UnaryOpNode(LC::c_negate, $arg); }
	;

simpleexpr: simpleexpr_nounarymath
	| unarymath
	;

// REMEMBER TO SYNC THIS WITH expr_nounarymath and expr_noeq!
expr: simpleexpr
	| sprite
	| expr[a] '+' expr[b]		{ $$ = new BinaryOpNode(LC::c_add, $a, $b); }
	| expr[a] '-' expr[b]		{ $$ = new BinaryOpNode(LC::c_sub, $a, $b); }
	| expr[a] '*' expr[b]		{ $$ = new BinaryOpNode(LC::c_mul, $a, $b); }
	| expr[a] '/' expr[b]		{ $$ = new BinaryOpNode(LC::c_div, $a, $b); }
	| expr[a] tMOD expr[b]		{ $$ = new BinaryOpNode(LC::c_mod, $a, $b); }
	| expr[a] '>' expr[b]		{ $$ = new BinaryOpNode(LC::c_gt, $a, $b); }
	| expr[a] '<' expr[b]		{ $$ = new BinaryOpNode(LC::c_lt, $a, $b); }
	| expr[a] tEQ expr[b]		{ $$ = new BinaryOpNode(LC::c_eq, $a, $b); }
	| expr[a] tNEQ expr[b]		{ $$ = new BinaryOpNode(LC::c_neq, $a, $b); }
	| expr[a] tGE expr[b]		{ $$ = new BinaryOpNode(LC::c_ge, $a, $b); }
	| expr[a] tLE expr[b]		{ $$ = new BinaryOpNode(LC::c_le, $a, $b); }
	| expr[a] tAND expr[b]		{ $$ = new BinaryOpNode(LC::c_and, $a, $b); }
	| expr[a] tOR expr[b]		{ $$ = new BinaryOpNode(LC::c_or, $a, $b); }
	| expr[a] '&' expr[b]		{ $$ = new BinaryOpNode(LC::c_ampersand, $a, $b); }
	| expr[a] tCONCAT expr[b]	{ $$ = new BinaryOpNode(LC::c_concat, $a, $b); }
	| expr[a] tCONTAINS expr[b]	{ $$ = new BinaryOpNode(LC::c_contains, $a, $b); }
	| expr[a] tSTARTS expr[b]	{ $$ = new BinaryOpNode(LC::c_starts, $a, $b); }
	;

// This is the same as expr except it can't start with a unary math operator.
// It's ugly but unfortunately necessary to allow two expressions in a row with no delimeter.
// Without this, `cmd 1 + 1` could be interpreted as either `cmd(1 + 1)` or `cmd(1, +1)`.
// We only want to allow the first interpretation, so we must exclude unary math from the second expression.
expr_nounarymath: simpleexpr_nounarymath
	| sprite
	| expr_nounarymath[a] '+' expr[b]		{ $$ = new BinaryOpNode(LC::c_add, $a, $b); }
	| expr_nounarymath[a] '-' expr[b]		{ $$ = new BinaryOpNode(LC::c_sub, $a, $b); }
	| expr_nounarymath[a] '*' expr[b]		{ $$ = new BinaryOpNode(LC::c_mul, $a, $b); }
	| expr_nounarymath[a] '/' expr[b]		{ $$ = new BinaryOpNode(LC::c_div, $a, $b); }
	| expr_nounarymath[a] tMOD expr[b]		{ $$ = new BinaryOpNode(LC::c_mod, $a, $b); }
	| expr_nounarymath[a] '>' expr[b]		{ $$ = new BinaryOpNode(LC::c_gt, $a, $b); }
	| expr_nounarymath[a] '<' expr[b]		{ $$ = new BinaryOpNode(LC::c_lt, $a, $b); }
	| expr_nounarymath[a] tEQ expr[b]		{ $$ = new BinaryOpNode(LC::c_eq, $a, $b); }
	| expr_nounarymath[a] tNEQ expr[b]		{ $$ = new BinaryOpNode(LC::c_neq, $a, $b); }
	| expr_nounarymath[a] tGE expr[b]		{ $$ = new BinaryOpNode(LC::c_ge, $a, $b); }
	| expr_nounarymath[a] tLE expr[b]		{ $$ = new BinaryOpNode(LC::c_le, $a, $b); }
	| expr_nounarymath[a] tAND expr[b]		{ $$ = new BinaryOpNode(LC::c_and, $a, $b); }
	| expr_nounarymath[a] tOR expr[b]		{ $$ = new BinaryOpNode(LC::c_or, $a, $b); }
	| expr_nounarymath[a] '&' expr[b]		{ $$ = new BinaryOpNode(LC::c_ampersand, $a, $b); }
	| expr_nounarymath[a] tCONCAT expr[b]	{ $$ = new BinaryOpNode(LC::c_concat, $a, $b); }
	| expr_nounarymath[a] tCONTAINS expr[b]	{ $$ = new BinaryOpNode(LC::c_contains, $a, $b); }
	| expr_nounarymath[a] tSTARTS expr[b]	{ $$ = new BinaryOpNode(LC::c_starts, $a, $b); }
	;

expr_noeq: simpleexpr
	| sprite
	| expr_noeq[a] '+' expr_noeq[b]			{ $$ = new BinaryOpNode(LC::c_add, $a, $b); }
	| expr_noeq[a] '-' expr_noeq[b]			{ $$ = new BinaryOpNode(LC::c_sub, $a, $b); }
	| expr_noeq[a] '*' expr_noeq[b]			{ $$ = new BinaryOpNode(LC::c_mul, $a, $b); }
	| expr_noeq[a] '/' expr_noeq[b]			{ $$ = new BinaryOpNode(LC::c_div, $a, $b); }
	| expr_noeq[a] tMOD expr_noeq[b]		{ $$ = new BinaryOpNode(LC::c_mod, $a, $b); }
	| expr_noeq[a] '>' expr_noeq[b]			{ $$ = new BinaryOpNode(LC::c_gt, $a, $b); }
	| expr_noeq[a] '<' expr_noeq[b]			{ $$ = new BinaryOpNode(LC::c_lt, $a, $b); }
	| expr_noeq[a] tNEQ expr_noeq[b]		{ $$ = new BinaryOpNode(LC::c_neq, $a, $b); }
	| expr_noeq[a] tGE expr_noeq[b]			{ $$ = new BinaryOpNode(LC::c_ge, $a, $b); }
	| expr_noeq[a] tLE expr_noeq[b]			{ $$ = new BinaryOpNode(LC::c_le, $a, $b); }
	| expr_noeq[a] tAND expr_noeq[b]		{ $$ = new BinaryOpNode(LC::c_and, $a, $b); }
	| expr_noeq[a] tOR expr_noeq[b]			{ $$ = new BinaryOpNode(LC::c_or, $a, $b); }
	| expr_noeq[a] '&' expr_noeq[b]			{ $$ = new BinaryOpNode(LC::c_ampersand, $a, $b); }
	| expr_noeq[a] tCONCAT expr_noeq[b]		{ $$ = new BinaryOpNode(LC::c_concat, $a, $b); }
	| expr_noeq[a] tCONTAINS expr_noeq[b]	{ $$ = new BinaryOpNode(LC::c_contains, $a, $b); }
	| expr_noeq[a] tSTARTS expr_noeq[b]		{ $$ = new BinaryOpNode(LC::c_starts, $a, $b); }
	;

sprite: tSPRITE expr tINTERSECTS simpleexpr	{ $$ = new IntersectsNode($expr, $simpleexpr); }
	| tSPRITE expr tWITHIN simpleexpr		{ $$ = new WithinNode($expr, $simpleexpr); }
	// shortcut: before an operator the lines above win, as in Director 4 to 6. Since 7 `sprite 1 & "a"` is `(sprite 1) & "a"`
	| tSPRITE simpleexpr[arg]				{ $$ = new SpriteNode($arg); }
	;

exprlist: /* empty */						{ $$ = new NodeList; }
	| nonemptyexprlist
	;

nonemptyexprlist: expr[item]				{
		NodeList *list = new NodeList;
		list->push_back($item);
		$$ = list; }
	| nonemptyexprlist[prev] ',' expr[item]	{
		$prev->push_back($item);
		$$ = $prev; }
	;

%%

int yyreport_syntax_error(const yypcontext_t *ctx) {
	int res = 0;

	Common::String msg = "syntax error, ";

	// Report the unexpected token.
	yysymbol_kind_t lookahead = yypcontext_token(ctx);
	if (lookahead != YYSYMBOL_YYEMPTY)
		msg += Common::String::format("unexpected %s", yysymbol_name(lookahead));

	// Report the tokens expected at this point.
	enum { TOKENMAX = 10 };
	yysymbol_kind_t expected[TOKENMAX];

	int n = yypcontext_expected_tokens(ctx, expected, TOKENMAX);
	if (n < 0)
		// Forward errors to yyparse.
		res = n;
	else
		for (int i = 0; i < n; ++i)
			msg += Common::String::format("%s %s", i == 0 ? ": expected" : " or", yysymbol_name(expected[i]));

	LingoCompiler *compiler = g_lingo->_compiler;
	if (compiler->_needOperands && !compiler->_hadError)
		compiler->_missingOperand = isAfterOperator();

	yyerror(msg.c_str());

	return res;
}
