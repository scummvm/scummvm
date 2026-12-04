/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison interface for Yacc-like parsers in C

   Copyright (C) 1984, 1989-1990, 2000-2015, 2018-2021 Free Software Foundation,
   Inc.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.

   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

#ifndef YY_SHEEP_ENGINES_GK3_ENGINE_SHEEP_COMPILER_SHEEP_TAB_H_INCLUDED
# define YY_SHEEP_ENGINES_GK3_ENGINE_SHEEP_COMPILER_SHEEP_TAB_H_INCLUDED
/* Debug traces.  */
#ifndef SHEEPDEBUG
# if defined YYDEBUG
#if YYDEBUG
#   define SHEEPDEBUG 1
#  else
#   define SHEEPDEBUG 0
#  endif
# else /* ! defined YYDEBUG */
#  define SHEEPDEBUG 0
# endif /* ! defined YYDEBUG */
#endif  /* ! defined SHEEPDEBUG */
#if SHEEPDEBUG
extern int sheepdebug;
#endif
/* "%code requires" blocks.  */
#line 70 "engines/gk3/Engine/Sheep/Compiler/sheep.y"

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

#line 108 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.h"

/* Token kinds.  */
#ifndef SHEEPTOKENTYPE
# define SHEEPTOKENTYPE
  enum sheeptokentype
  {
    T_SHEEPEMPTY = -2,
    T_END = 0,                     /* "end of file"  */
    T_SHEEPerror = 256,            /* error  */
    T_SHEEPUNDEF = 257,            /* "invalid token"  */
    T_CODE = 258,                  /* CODE  */
    T_SYMBOLS = 259,               /* SYMBOLS  */
    T_IF = 260,                    /* IF  */
    T_ELSE = 261,                  /* ELSE  */
    T_GOTO = 262,                  /* GOTO  */
    T_RETURN = 263,                /* RETURN  */
    T_COMMA = 264,                 /* ","  */
    T_COLON = 265,                 /* ":"  */
    T_SEMICOLON = 266,             /* ";"  */
    T_OPENPAREN = 267,             /* "("  */
    T_CLOSEPAREN = 268,            /* ")"  */
    T_OPENBRACKET = 269,           /* "{"  */
    T_CLOSEBRACKET = 270,          /* "}"  */
    T_DOLLAR = 271,                /* DOLLAR  */
    T_QUOTE = 272,                 /* QUOTE  */
    T_WAIT = 273,                  /* "wait"  */
    T_YIELD = 274,                 /* YIELD  */
    T_EXPORT = 275,                /* EXPORT  */
    T_BREAKPOINT = 276,            /* BREAKPOINT  */
    T_SITNSPIN = 277,              /* SITNSPIN  */
    T_INTVAR = 278,                /* INTVAR  */
    T_FLOATVAR = 279,              /* FLOATVAR  */
    T_STRINGVAR = 280,             /* STRINGVAR  */
    T_INT = 281,                   /* INT  */
    T_FLOAT = 282,                 /* FLOAT  */
    T_STRING = 283,                /* STRING  */
    T_USERID = 284,                /* USERID  */
    T_SYSID = 285,                 /* SYSID  */
    T_ASSIGN = 286,                /* ASSIGN  */
    T_OR = 287,                    /* OR  */
    T_AND = 288,                   /* AND  */
    T_EQUAL = 289,                 /* EQUAL  */
    T_NOTEQUAL = 290,              /* NOTEQUAL  */
    T_LT = 291,                    /* LT  */
    T_LTE = 292,                   /* LTE  */
    T_GT = 293,                    /* GT  */
    T_GTE = 294,                   /* GTE  */
    T_PLUS = 295,                  /* PLUS  */
    T_MINUS = 296,                 /* MINUS  */
    T_MULTIPLY = 297,              /* MULTIPLY  */
    T_DIVIDE = 298,                /* DIVIDE  */
    T_MOD = 299,                   /* MOD  */
    T_NOT = 300,                   /* NOT  */
    T_NEGATE = 301                 /* NEGATE  */
  };
  typedef enum sheeptokentype sheeptoken_kind_t;
#endif

/* Value type.  */
#if ! defined SHEEPSTYPE && ! defined SHEEPSTYPE_IS_DECLARED
union SHEEPSTYPE
{
#line 123 "engines/gk3/Engine/Sheep/Compiler/sheep.y"

	int ival;
	float fval;
	Common::String *str;
	int exprType; // a SheepValueType

#line 178 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.h"

};
typedef union SHEEPSTYPE SHEEPSTYPE;
# define SHEEPSTYPE_IS_TRIVIAL 1
# define SHEEPSTYPE_IS_DECLARED 1
#endif

/* Location type.  */
typedef GK3::SheepLocation SHEEPLTYPE;




int sheepparse (GK3::SheepParseContext *ctx);


#endif /* !YY_SHEEP_ENGINES_GK3_ENGINE_SHEEP_COMPILER_SHEEP_TAB_H_INCLUDED  */
