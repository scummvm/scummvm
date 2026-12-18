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
/*
 * Regeneration (from the root of the ScummVM source tree; generated files are committed):
 *
 *   flex engines/gk3/Engine/Sheep/Compiler/sheep.l
 *   bison -d engines/gk3/Engine/Sheep/Compiler/sheep.y
 *
 * Tested with flex 2.6.4 and bison 3.8.2. The outputs are sheep.tab.cpp, sheep.tab.h
 * and lex.yy.cpp, all in this directory.
 */

%require "3.6"
%defines "engines/gk3/Engine/Sheep/Compiler/sheep.tab.h"
%output "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"

/* Re-entrant (no global parser state) C parser with all public symbols prefixed with "sheep". */
%define api.pure full
%define api.prefix {sheep}
%define api.token.prefix {T_}

/* Track locations, using our own location type (see %code requires). */
%locations
%define api.location.type {GK3::SheepLocation}

/* Output more verbose error messages. */
%define parse.error verbose

/* Parameters passed to both yyparse and yylex. */
%param { GK3::SheepParseContext *ctx }

/* Code added to the very top of sheep.tab.cpp. */
%code top
{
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

/* Code added to sheep.tab.h (and sheep.tab.cpp). */
%code requires
{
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

#include "common/str.h"

namespace GK3 {

class SheepCompiler;
class SheepScriptBuilder;

// A range of text in a Sheep script. Lines and columns start at 1.
struct SheepLocation {
	int first_line;
	int first_column;
	int last_line;
	int last_column;
};

// State shared by the scanner, the parser and the semantic actions.
struct SheepParseContext {
	SheepCompiler *compiler;
	SheepScriptBuilder *builder;
	bool hadError; // set by the scanner when it can't tokenize the input
};

} // namespace GK3
}

/* Semantic values. Strings are owned pointers: they are deleted by the actions that consume them
   (or by the %destructor if the parser discards them). */
%union {
	int ival;
	float fval;
	Common::String *str;
	int exprType; // a SheepValueType
}

%destructor { delete $$; } <str>

/* Code added to sheep.tab.cpp only. */
%code
{
#include "gk3/Engine/Sheep/Compiler/SheepCompiler.h"
#include "gk3/Engine/Sheep/Compiler/SheepScriptBuilder.h"

using namespace GK3;

int yylex(YYSTYPE *yylval, YYLTYPE *yylloc, SheepParseContext *ctx);
static void yyerror(YYLTYPE *yylloc, SheepParseContext *ctx, const char *msg);

// Frees the heap-allocated parser stacks. A out-of-line wrapper keeps GCC from reporting a false
// -Wfree-nonheap-object for the parser's initial (stack allocated) buffers.
#if defined(__GNUC__)
__attribute__((noinline))
#endif
static void sheepFreeStack(void *ptr) {
	free(ptr);
}
#define YYFREE sheepFreeStack

#define BUILDER (*ctx->builder)
#define EXPR(type) (SheepValue(static_cast<SheepValueType>(type)))
}

%initial-action
{
	(void)yynerrs; // only used by error recovery, which this grammar doesn't use
	@$.first_line = @$.last_line = 1;
	@$.first_column = @$.last_column = 1;
}

/*
	TOKENS
	Declare all the unique tokens that are used to generate/identify more complex types in the code.
*/
%token END 0 "end of file"

/* section keywords */
%token CODE SYMBOLS

/* logical branching */
%token IF ELSE GOTO RETURN

/* various other symbols for a c-like language */
%token COMMA ","
%token COLON ":"
%token SEMICOLON ";"
%token OPENPAREN "("
%token CLOSEPAREN ")"
%token OPENBRACKET "{"
%token CLOSEBRACKET "}"

/* TODO: These tokens are not used below, so do we really need them at all? */
%token DOLLAR QUOTE

/* pretty critical keyword for scripting synchronization */
%token WAIT "wait"

/* Some other keywords outlined in the language doc, but not sure if they are used */
%token YIELD EXPORT BREAKPOINT SITNSPIN

/* variable types */
%token INTVAR FLOATVAR STRINGVAR

/* literals - we're also indicating the type for these guys */
%token <ival> INT
%token <fval> FLOAT
%token <str> STRING

/* symbol dictating a user-defined name (variable or function) or a system name (function) */
%token <str> USERID
%token <str> SYSID

/*
	TYPES
	Here we declare what the "type" is of certain complex/non-terminal symbols are.

	For example, an "expr" (e.g. 4 + 4) has a type as it's output.
	Similarly, a system function always returns a value (even void "under the hood" for simplicity).

	We use a SheepValueType (stored as an int in the %union) as the semantic value of expressions;
	that is all the script builder needs to know about an expression.
*/
%type <exprType> expr
%type <exprType> sysfunc_call

/*
   OPERATOR ASSOCIATIVITY
   %left dictates left associativity, which means multiple operators at once will group
   to the left first. Ex: x OP y OP z with '%left OP' means ((x OP y) OP z).

   Also, the order here defines precendence of associativity. The ones declared later
   will group FIRST. Ex: NOT is the lowest on the list so that it will group before
   anything else.

   For _most_ operators, we want left associativity.
   Since Sheep is C-like, we base the precendences off of C (http://en.cppreference.com/w/c/language/operator_precedence)
   */
%right ASSIGN
%left OR
%left AND
%left EQUAL NOTEQUAL
%left LT LTE GT GTE
%left PLUS MINUS
%left MULTIPLY DIVIDE MOD
%right NOT NEGATE

%start script

%%
/* Grammer rules */

/* script can be empty, just symbols, just code, or both symbols and code */
script: %empty 								{ }	/* just an empty file :( */
	| symbols_section						{ } /* symbols { } */
	| code_section 							{ } /* code { } */
	| symbols_section code_section 			{ } /* symbols { } code { } */
	| OPENBRACKET statements CLOSEBRACKET   { } /* supports a sheep "snippet" or anonymous function, as used in NVC assets */
	;

/* symbols starts with "symbols {" and ends with "}"
   between brackets is zero or more symbols */
symbols_section: SYMBOLS OPENBRACKET { BUILDER.BeginSymbols(); } symbol_decls CLOSEBRACKET { }

/* zero or more symbols */
symbol_decls: %empty 				{  }
	| symbol_decls symbol_decl      {  }
	;

/* all symbol declarations must start with a value type (int, float, string)
   and end with a semicolon. Between, there must be one or more
   symbol names and default values specified */
symbol_decl: INTVAR symbol_decl_int SEMICOLON 		{ }
	| FLOATVAR symbol_decl_float SEMICOLON 			{ }
	| STRINGVAR symbol_decl_string SEMICOLON 		{ }
	;

symbol_decl_int: USERID 							{ BUILDER.AddIntVariable(*$1, 0); delete $1; } 		/* myInt$ */
	| USERID ASSIGN INT 							{ BUILDER.AddIntVariable(*$1, $3); delete $1; }		/* myInt$ = 100 */
	| symbol_decl_int COMMA USERID 					{ BUILDER.AddIntVariable(*$3, 0); delete $3; }		/* <others>, myInt2$ */
	| symbol_decl_int COMMA USERID ASSIGN INT  		{ BUILDER.AddIntVariable(*$3, $5); delete $3; }		/* <others>, myInt2$ = 10 */
	;

symbol_decl_float: USERID 							{ BUILDER.AddFloatVariable(*$1, 0.0f); delete $1; }
	| USERID ASSIGN FLOAT 							{ BUILDER.AddFloatVariable(*$1, $3); delete $1; }
	| symbol_decl_float COMMA USERID    			{ BUILDER.AddFloatVariable(*$3, 0.0f); delete $3; }
	| symbol_decl_float COMMA USERID ASSIGN FLOAT   { BUILDER.AddFloatVariable(*$3, $5); delete $3; }
	;

symbol_decl_string: USERID 							{ BUILDER.AddStringVariable(*$1, ""); delete $1; }
	| USERID ASSIGN STRING 							{ BUILDER.AddStringVariable(*$1, *$3); delete $1; delete $3; }
	| symbol_decl_string COMMA USERID 				{ BUILDER.AddStringVariable(*$3, ""); delete $3; }
	| symbol_decl_string COMMA USERID ASSIGN STRING { BUILDER.AddStringVariable(*$3, *$5); delete $3; delete $5; }
	;


/* code section starts with "code {" and ends with "}"
   between brackets is zero or more functions */
code_section: CODE OPENBRACKET { BUILDER.BeginCode(); } functions CLOSEBRACKET { }
	;

/* functions in code section is either zero or more function */
functions: %empty 			{ }
	| functions function 	{ }
	;

/* all functions start with like "test$() {" and end with "}"
   the internals is zero or more statements */
function: USERID OPENPAREN CLOSEPAREN { BUILDER.StartFunction(*$1); } OPENBRACKET statements CLOSEBRACKET { BUILDER.EndFunction(*$1); delete $1; }
	;

/* statements in a function is either zero or more statement */
statements: %empty
	| statements statement
	;

/* a statement is any individual line inside of a function */
statement: USERID ASSIGN expr SEMICOLON 				{ BUILDER.Store(*$1, @$); delete $1; } /* myInt$ = 2 + 8; */
	| expr 												{ } /* sys func call or pointless expression like (2+4); */
	| RETURN SEMICOLON 									{ BUILDER.ReturnV(); } /* return; */
	| BREAKPOINT SEMICOLON 								{ BUILDER.Breakpoint(); } /* breakpoint; */
	| SITNSPIN SEMICOLON 								{ BUILDER.SitnSpin(); } /* sitnspin; */
	| GOTO USERID SEMICOLON 							{ BUILDER.BranchGoto(*$2); delete $2; } /* goto blah$; */
	| USERID COLON										{ BUILDER.AddGoto(*$1, @$); delete $1; } /* blah$: */
	| WAIT SEMICOLON 									{ BUILDER.BeginWait(); BUILDER.EndWait(); } /* wait; */
	| WAIT { BUILDER.BeginWait(); } sysfunc_call 		{ BUILDER.EndWait(); } /* wait WalkTo("Gab", "FR_25"); */
	| WAIT { BUILDER.BeginWait(); } OPENBRACKET statements CLOSEBRACKET { BUILDER.EndWait(); } /* wait { // stuff } */
	| statements_block 									/* { // stuff } */
	| SEMICOLON 										{ } /* ; */
	| { BUILDER.BeginIfElseBlock(); } if_else_block 	{ BUILDER.EndIfElseBlock(); } /* if(blah) { } else if(foo) { } else { } */
	;

/* just an indented section with MORE statements */
statements_block: OPENBRACKET statements CLOSEBRACKET
	;

/* an expression is any constant value, math operation, system function call */
expr: sysfunc_call 						{ $$ = $1; } 												/* PrintString("Ahhh") */
	| USERID 							{ SheepValueType type = BUILDER.Load(*$1, @$); delete $1; $$ = static_cast<int>(type); } 	/* foo$ */
	| INT								{ BUILDER.PushI($1); $$ = static_cast<int>(SheepValueType::Int); }
	| FLOAT 							{ BUILDER.PushF($1); $$ = static_cast<int>(SheepValueType::Float); }
	| STRING 							{ BUILDER.AddStringConst(*$1); BUILDER.PushS(*$1); delete $1; $$ = static_cast<int>(SheepValueType::String); }

	| expr PLUS expr					{ $$ = static_cast<int>(BUILDER.Add(EXPR($1), EXPR($3), @$)); }
	| expr MINUS expr					{ $$ = static_cast<int>(BUILDER.Subtract(EXPR($1), EXPR($3), @$)); }
	| expr MULTIPLY expr				{ $$ = static_cast<int>(BUILDER.Multiply(EXPR($1), EXPR($3), @$)); }
	| expr DIVIDE expr					{ $$ = static_cast<int>(BUILDER.Divide(EXPR($1), EXPR($3), @$)); }
	| expr MOD expr						{ BUILDER.Modulo(EXPR($1), EXPR($3), @$); $$ = static_cast<int>(SheepValueType::Int); }
	| NEGATE expr 						{ BUILDER.Negate(EXPR($2), @$); $$ = static_cast<int>(SheepValueType::Int); }

	| expr LT expr 						{ $$ = static_cast<int>(BUILDER.IsLess(EXPR($1), EXPR($3), @$)); }
	| expr GT expr						{ $$ = static_cast<int>(BUILDER.IsGreater(EXPR($1), EXPR($3), @$)); }
	| expr LTE expr 					{ $$ = static_cast<int>(BUILDER.IsLessEqual(EXPR($1), EXPR($3), @$)); }
	| expr GTE expr 					{ $$ = static_cast<int>(BUILDER.IsGreaterEqual(EXPR($1), EXPR($3), @$)); }
	| expr EQUAL expr 					{ $$ = static_cast<int>(BUILDER.IsEqual(EXPR($1), EXPR($3), @$)); }
	| expr NOTEQUAL expr 				{ $$ = static_cast<int>(BUILDER.IsNotEqual(EXPR($1), EXPR($3), @$)); }
	| expr OR expr 						{ BUILDER.Or(EXPR($1), EXPR($3), @$); $$ = static_cast<int>(SheepValueType::Int); }
	| expr AND expr 					{ BUILDER.And(EXPR($1), EXPR($3), @$); $$ = static_cast<int>(SheepValueType::Int); }
	| NOT expr 							{ BUILDER.Not(); $$ = $2; }

	| OPENPAREN expr CLOSEPAREN 		{ $$ = $2; } /* (10 + 12) */
	;

/* a sysfunc call is like GetEgoName(); or PrintString("Ahh");
   it can have zero or more arguments */
sysfunc_call: SYSID OPENPAREN sysfunc_call_args CLOSEPAREN { SheepValueType type = BUILDER.CallSysFunc(*$1, @$); delete $1; $$ = static_cast<int>(type); }
	;

/* sysfunc call args are either empty, or a list or args */
sysfunc_call_args: %empty				{ } /* No arg */
	| expr 								{ BUILDER.AddSysFuncArg(EXPR($1), @$); } /* 5 + 2 */
	| sysfunc_call_args COMMA expr 		{ BUILDER.AddSysFuncArg(EXPR($3), @$); } /* 5 + 2, "Gab", GetCameraFov() */
	;

if_else_block: if_statement
	| if_statement else_statement
	;

if_statement: IF OPENPAREN expr CLOSEPAREN { BUILDER.BeginIfBlock(); } statements_block { BUILDER.EndIfBlock(); } /* if(1) { // stuff } */
	;

else_statement: ELSE { BUILDER.BeginElseBlock(); } statements_block { BUILDER.EndElseBlock(); } /* else { // stuff } */
	| ELSE if_else_block 				{  } /* else if(1) { // stuff } */
	;

%%

// In case of error, pass that back to our SheepCompiler class to handle.
static void yyerror(YYLTYPE *yylloc, SheepParseContext *ctx, const char *msg) {
	ctx->compiler->Error(ctx->builder, *yylloc, Common::String(msg));
}
