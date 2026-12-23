/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison implementation for Yacc-like parsers in C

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

/* C LALR(1) parser skeleton written by Richard Stallman, by
   simplifying the original so-called "semantic" parser.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Identify Bison output, and Bison version.  */
#define YYBISON 30802

/* Bison version string.  */
#define YYBISON_VERSION "3.8.2"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 0

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1




/* First part of user prologue.  */
#line 53 "engines/director/lingo/lingo-gr.y"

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


#line 269 "engines/director/lingo/lingo-gr.cpp"

# ifndef YY_CAST
#  ifdef __cplusplus
#   define YY_CAST(Type, Val) static_cast<Type> (Val)
#   define YY_REINTERPRET_CAST(Type, Val) reinterpret_cast<Type> (Val)
#  else
#   define YY_CAST(Type, Val) ((Type) (Val))
#   define YY_REINTERPRET_CAST(Type, Val) ((Type) (Val))
#  endif
# endif
# ifndef YY_NULLPTR
#  if defined __cplusplus
#   if 201103L <= __cplusplus
#    define YY_NULLPTR nullptr
#   else
#    define YY_NULLPTR 0
#   endif
#  else
#   define YY_NULLPTR ((void*)0)
#  endif
# endif

#include "lingo-gr.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_tUNARY = 3,                     /* tUNARY  */
  YYSYMBOL_tINT = 4,                       /* tINT  */
  YYSYMBOL_tFLOAT = 5,                     /* tFLOAT  */
  YYSYMBOL_tVARID = 6,                     /* tVARID  */
  YYSYMBOL_tSTRING = 7,                    /* tSTRING  */
  YYSYMBOL_tSYMBOL = 8,                    /* tSYMBOL  */
  YYSYMBOL_tENDCLAUSE = 9,                 /* tENDCLAUSE  */
  YYSYMBOL_tCAST = 10,                     /* tCAST  */
  YYSYMBOL_tFIELD = 11,                    /* tFIELD  */
  YYSYMBOL_tSCRIPT = 12,                   /* tSCRIPT  */
  YYSYMBOL_tWINDOW = 13,                   /* tWINDOW  */
  YYSYMBOL_tMEMBER = 14,                   /* tMEMBER  */
  YYSYMBOL_tCASTLIB = 15,                  /* tCASTLIB  */
  YYSYMBOL_tDELETE = 16,                   /* tDELETE  */
  YYSYMBOL_tDOWN = 17,                     /* tDOWN  */
  YYSYMBOL_tELSE = 18,                     /* tELSE  */
  YYSYMBOL_tEXIT = 19,                     /* tEXIT  */
  YYSYMBOL_tFRAME = 20,                    /* tFRAME  */
  YYSYMBOL_tGLOBAL = 21,                   /* tGLOBAL  */
  YYSYMBOL_tGO = 22,                       /* tGO  */
  YYSYMBOL_tHILITE = 23,                   /* tHILITE  */
  YYSYMBOL_tIF = 24,                       /* tIF  */
  YYSYMBOL_tIN = 25,                       /* tIN  */
  YYSYMBOL_tINTO = 26,                     /* tINTO  */
  YYSYMBOL_tMACRO = 27,                    /* tMACRO  */
  YYSYMBOL_tRETURN = 28,                   /* tRETURN  */
  YYSYMBOL_tMOVIE = 29,                    /* tMOVIE  */
  YYSYMBOL_tNEXT = 30,                     /* tNEXT  */
  YYSYMBOL_tOF = 31,                       /* tOF  */
  YYSYMBOL_tPREVIOUS = 32,                 /* tPREVIOUS  */
  YYSYMBOL_tPUT = 33,                      /* tPUT  */
  YYSYMBOL_tREPEAT = 34,                   /* tREPEAT  */
  YYSYMBOL_tSET = 35,                      /* tSET  */
  YYSYMBOL_tTHEN = 36,                     /* tTHEN  */
  YYSYMBOL_tTO = 37,                       /* tTO  */
  YYSYMBOL_tWHEN = 38,                     /* tWHEN  */
  YYSYMBOL_tWITH = 39,                     /* tWITH  */
  YYSYMBOL_tWHILE = 40,                    /* tWHILE  */
  YYSYMBOL_tFACTORY = 41,                  /* tFACTORY  */
  YYSYMBOL_tOPEN = 42,                     /* tOPEN  */
  YYSYMBOL_tPLAY = 43,                     /* tPLAY  */
  YYSYMBOL_tINSTANCE = 44,                 /* tINSTANCE  */
  YYSYMBOL_tGE = 45,                       /* tGE  */
  YYSYMBOL_tLE = 46,                       /* tLE  */
  YYSYMBOL_tEQ = 47,                       /* tEQ  */
  YYSYMBOL_tNEQ = 48,                      /* tNEQ  */
  YYSYMBOL_tAND = 49,                      /* tAND  */
  YYSYMBOL_tOR = 50,                       /* tOR  */
  YYSYMBOL_tNOT = 51,                      /* tNOT  */
  YYSYMBOL_tMOD = 52,                      /* tMOD  */
  YYSYMBOL_tAFTER = 53,                    /* tAFTER  */
  YYSYMBOL_tBEFORE = 54,                   /* tBEFORE  */
  YYSYMBOL_tCONCAT = 55,                   /* tCONCAT  */
  YYSYMBOL_tCONTAINS = 56,                 /* tCONTAINS  */
  YYSYMBOL_tSTARTS = 57,                   /* tSTARTS  */
  YYSYMBOL_tCHAR = 58,                     /* tCHAR  */
  YYSYMBOL_tCHARS = 59,                    /* tCHARS  */
  YYSYMBOL_tITEM = 60,                     /* tITEM  */
  YYSYMBOL_tITEMS = 61,                    /* tITEMS  */
  YYSYMBOL_tLINE = 62,                     /* tLINE  */
  YYSYMBOL_tLINES = 63,                    /* tLINES  */
  YYSYMBOL_tWORD = 64,                     /* tWORD  */
  YYSYMBOL_tWORDS = 65,                    /* tWORDS  */
  YYSYMBOL_tABBREVIATED = 66,              /* tABBREVIATED  */
  YYSYMBOL_tABBREV = 67,                   /* tABBREV  */
  YYSYMBOL_tABBR = 68,                     /* tABBR  */
  YYSYMBOL_tLONG = 69,                     /* tLONG  */
  YYSYMBOL_tSHORT = 70,                    /* tSHORT  */
  YYSYMBOL_tDATE = 71,                     /* tDATE  */
  YYSYMBOL_tLAST = 72,                     /* tLAST  */
  YYSYMBOL_tMENU = 73,                     /* tMENU  */
  YYSYMBOL_tMENUS = 74,                    /* tMENUS  */
  YYSYMBOL_tMENUITEM = 75,                 /* tMENUITEM  */
  YYSYMBOL_tMENUITEMS = 76,                /* tMENUITEMS  */
  YYSYMBOL_tNUMBER = 77,                   /* tNUMBER  */
  YYSYMBOL_tTHE = 78,                      /* tTHE  */
  YYSYMBOL_tTIME = 79,                     /* tTIME  */
  YYSYMBOL_tXTRAS = 80,                    /* tXTRAS  */
  YYSYMBOL_tCASTLIBS = 81,                 /* tCASTLIBS  */
  YYSYMBOL_tSOUND = 82,                    /* tSOUND  */
  YYSYMBOL_tSPRITE = 83,                   /* tSPRITE  */
  YYSYMBOL_tINTERSECTS = 84,               /* tINTERSECTS  */
  YYSYMBOL_tWITHIN = 85,                   /* tWITHIN  */
  YYSYMBOL_tTELL = 86,                     /* tTELL  */
  YYSYMBOL_tPROPERTY = 87,                 /* tPROPERTY  */
  YYSYMBOL_tON = 88,                       /* tON  */
  YYSYMBOL_tMETHOD = 89,                   /* tMETHOD  */
  YYSYMBOL_tENDIF = 90,                    /* tENDIF  */
  YYSYMBOL_tENDREPEAT = 91,                /* tENDREPEAT  */
  YYSYMBOL_tENDTELL = 92,                  /* tENDTELL  */
  YYSYMBOL_tASSERTERROR = 93,              /* tASSERTERROR  */
  YYSYMBOL_tDOT = 94,                      /* tDOT  */
  YYSYMBOL_tINDEX = 95,                    /* tINDEX  */
  YYSYMBOL_tREFPAREN = 96,                 /* tREFPAREN  */
  YYSYMBOL_tRANGE = 97,                    /* tRANGE  */
  YYSYMBOL_tCMDTHE = 98,                   /* tCMDTHE  */
  YYSYMBOL_tCASE = 99,                     /* tCASE  */
  YYSYMBOL_tCASEOF = 100,                  /* tCASEOF  */
  YYSYMBOL_tCASELABEL = 101,               /* tCASELABEL  */
  YYSYMBOL_tOTHERWISE = 102,               /* tOTHERWISE  */
  YYSYMBOL_tENDCASE = 103,                 /* tENDCASE  */
  YYSYMBOL_104_ = 104,                     /* '<'  */
  YYSYMBOL_105_ = 105,                     /* '>'  */
  YYSYMBOL_106_ = 106,                     /* '&'  */
  YYSYMBOL_107_ = 107,                     /* '+'  */
  YYSYMBOL_108_ = 108,                     /* '-'  */
  YYSYMBOL_109_ = 109,                     /* '*'  */
  YYSYMBOL_110_ = 110,                     /* '/'  */
  YYSYMBOL_111_n_ = 111,                   /* '\n'  */
  YYSYMBOL_112_ = 112,                     /* ','  */
  YYSYMBOL_113_ = 113,                     /* '('  */
  YYSYMBOL_114_ = 114,                     /* ')'  */
  YYSYMBOL_115_ = 115,                     /* ':'  */
  YYSYMBOL_116_ = 116,                     /* ']'  */
  YYSYMBOL_117_ = 117,                     /* '['  */
  YYSYMBOL_YYACCEPT = 118,                 /* $accept  */
  YYSYMBOL_script = 119,                   /* script  */
  YYSYMBOL_scriptpartlist = 120,           /* scriptpartlist  */
  YYSYMBOL_scriptpart = 121,               /* scriptpart  */
  YYSYMBOL_macro = 122,                    /* macro  */
  YYSYMBOL_factory = 123,                  /* factory  */
  YYSYMBOL_method = 124,                   /* method  */
  YYSYMBOL_methodlist = 125,               /* methodlist  */
  YYSYMBOL_nonemptymethodlist = 126,       /* nonemptymethodlist  */
  YYSYMBOL_methodlistline = 127,           /* methodlistline  */
  YYSYMBOL_handler = 128,                  /* handler  */
  YYSYMBOL_endargdef = 129,                /* endargdef  */
  YYSYMBOL_CMDID = 130,                    /* CMDID  */
  YYSYMBOL_ID = 131,                       /* ID  */
  YYSYMBOL_idlist = 132,                   /* idlist  */
  YYSYMBOL_nonemptyidlist = 133,           /* nonemptyidlist  */
  YYSYMBOL_stmt = 134,                     /* stmt  */
  YYSYMBOL_stmt_insideif = 135,            /* stmt_insideif  */
  YYSYMBOL_stmtoneliner = 136,             /* stmtoneliner  */
  YYSYMBOL_proc = 137,                     /* proc  */
  YYSYMBOL_cmdargs = 138,                  /* cmdargs  */
  YYSYMBOL_trailingcomma = 139,            /* trailingcomma  */
  YYSYMBOL_frameargs = 140,                /* frameargs  */
  YYSYMBOL_asgn = 141,                     /* asgn  */
  YYSYMBOL_to = 142,                       /* to  */
  YYSYMBOL_definevars = 143,               /* definevars  */
  YYSYMBOL_ifstmt = 144,                   /* ifstmt  */
  YYSYMBOL_ifelsestmt = 145,               /* ifelsestmt  */
  YYSYMBOL_endif = 146,                    /* endif  */
  YYSYMBOL_case = 147,                     /* case  */
  YYSYMBOL_caselist = 148,                 /* caselist  */
  YYSYMBOL_otherwise = 149,                /* otherwise  */
  YYSYMBOL_loop = 150,                     /* loop  */
  YYSYMBOL_tell = 151,                     /* tell  */
  YYSYMBOL_when = 152,                     /* when  */
  YYSYMBOL_stmtlist = 153,                 /* stmtlist  */
  YYSYMBOL_nonemptystmtlist = 154,         /* nonemptystmtlist  */
  YYSYMBOL_stmtlistline = 155,             /* stmtlistline  */
  YYSYMBOL_stmtlist_insideif = 156,        /* stmtlist_insideif  */
  YYSYMBOL_nonemptystmtlist_insideif = 157, /* nonemptystmtlist_insideif  */
  YYSYMBOL_stmtlistline_insideif = 158,    /* stmtlistline_insideif  */
  YYSYMBOL_simpleexpr_nounarymath = 159,   /* simpleexpr_nounarymath  */
  YYSYMBOL_primary = 160,                  /* primary  */
  YYSYMBOL_dotbase = 161,                  /* dotbase  */
  YYSYMBOL_dotted = 162,                   /* dotted  */
  YYSYMBOL_dotargs = 163,                  /* dotargs  */
  YYSYMBOL_cmdbase = 164,                  /* cmdbase  */
  YYSYMBOL_cmddotted = 165,                /* cmddotted  */
  YYSYMBOL_var = 166,                      /* var  */
  YYSYMBOL_varorchunk = 167,               /* varorchunk  */
  YYSYMBOL_varorthe = 168,                 /* varorthe  */
  YYSYMBOL_chunk = 169,                    /* chunk  */
  YYSYMBOL_chunktype = 170,                /* chunktype  */
  YYSYMBOL_object = 171,                   /* object  */
  YYSYMBOL_refargs = 172,                  /* refargs  */
  YYSYMBOL_the = 173,                      /* the  */
  YYSYMBOL_theobj = 174,                   /* theobj  */
  YYSYMBOL_menu = 175,                     /* menu  */
  YYSYMBOL_thedatetime = 176,              /* thedatetime  */
  YYSYMBOL_thenumberof = 177,              /* thenumberof  */
  YYSYMBOL_inof = 178,                     /* inof  */
  YYSYMBOL_writablethe = 179,              /* writablethe  */
  YYSYMBOL_writabletheobj = 180,           /* writabletheobj  */
  YYSYMBOL_list = 181,                     /* list  */
  YYSYMBOL_proplist = 182,                 /* proplist  */
  YYSYMBOL_proppair = 183,                 /* proppair  */
  YYSYMBOL_unarymath = 184,                /* unarymath  */
  YYSYMBOL_simpleexpr = 185,               /* simpleexpr  */
  YYSYMBOL_expr = 186,                     /* expr  */
  YYSYMBOL_expr_nounarymath = 187,         /* expr_nounarymath  */
  YYSYMBOL_expr_noeq = 188,                /* expr_noeq  */
  YYSYMBOL_sprite = 189,                   /* sprite  */
  YYSYMBOL_exprlist = 190,                 /* exprlist  */
  YYSYMBOL_nonemptyexprlist = 191          /* nonemptyexprlist  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;




#ifdef short
# undef short
#endif

/* On compilers that do not define __PTRDIFF_MAX__ etc., make sure
   <limits.h> and (if available) <stdint.h> are included
   so that the code can choose integer types of a good width.  */

#ifndef __PTRDIFF_MAX__
# include <limits.h> /* INFRINGES ON USER NAME SPACE */
# if defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stdint.h> /* INFRINGES ON USER NAME SPACE */
#  define YY_STDINT_H
# endif
#endif

/* Narrow types that promote to a signed type and that can represent a
   signed or unsigned integer of at least N bits.  In tables they can
   save space and decrease cache pressure.  Promoting to a signed type
   helps avoid bugs in integer arithmetic.  */

#ifdef __INT_LEAST8_MAX__
typedef __INT_LEAST8_TYPE__ yytype_int8;
#elif defined YY_STDINT_H
typedef int_least8_t yytype_int8;
#else
typedef signed char yytype_int8;
#endif

#ifdef __INT_LEAST16_MAX__
typedef __INT_LEAST16_TYPE__ yytype_int16;
#elif defined YY_STDINT_H
typedef int_least16_t yytype_int16;
#else
typedef short yytype_int16;
#endif

/* Work around bug in HP-UX 11.23, which defines these macros
   incorrectly for preprocessor constants.  This workaround can likely
   be removed in 2023, as HPE has promised support for HP-UX 11.23
   (aka HP-UX 11i v2) only through the end of 2022; see Table 2 of
   <https://h20195.www2.hpe.com/V2/getpdf.aspx/4AA4-7673ENW.pdf>.  */
#ifdef __hpux
# undef UINT_LEAST8_MAX
# undef UINT_LEAST16_MAX
# define UINT_LEAST8_MAX 255
# define UINT_LEAST16_MAX 65535
#endif

#if defined __UINT_LEAST8_MAX__ && __UINT_LEAST8_MAX__ <= __INT_MAX__
typedef __UINT_LEAST8_TYPE__ yytype_uint8;
#elif (!defined __UINT_LEAST8_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST8_MAX <= INT_MAX)
typedef uint_least8_t yytype_uint8;
#elif !defined __UINT_LEAST8_MAX__ && UCHAR_MAX <= INT_MAX
typedef unsigned char yytype_uint8;
#else
typedef short yytype_uint8;
#endif

#if defined __UINT_LEAST16_MAX__ && __UINT_LEAST16_MAX__ <= __INT_MAX__
typedef __UINT_LEAST16_TYPE__ yytype_uint16;
#elif (!defined __UINT_LEAST16_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST16_MAX <= INT_MAX)
typedef uint_least16_t yytype_uint16;
#elif !defined __UINT_LEAST16_MAX__ && USHRT_MAX <= INT_MAX
typedef unsigned short yytype_uint16;
#else
typedef int yytype_uint16;
#endif

#ifndef YYPTRDIFF_T
# if defined __PTRDIFF_TYPE__ && defined __PTRDIFF_MAX__
#  define YYPTRDIFF_T __PTRDIFF_TYPE__
#  define YYPTRDIFF_MAXIMUM __PTRDIFF_MAX__
# elif defined PTRDIFF_MAX
#  ifndef ptrdiff_t
#   include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  endif
#  define YYPTRDIFF_T ptrdiff_t
#  define YYPTRDIFF_MAXIMUM PTRDIFF_MAX
# else
#  define YYPTRDIFF_T long
#  define YYPTRDIFF_MAXIMUM LONG_MAX
# endif
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned
# endif
#endif

#define YYSIZE_MAXIMUM                                  \
  YY_CAST (YYPTRDIFF_T,                                 \
           (YYPTRDIFF_MAXIMUM < YY_CAST (YYSIZE_T, -1)  \
            ? YYPTRDIFF_MAXIMUM                         \
            : YY_CAST (YYSIZE_T, -1)))

#define YYSIZEOF(X) YY_CAST (YYPTRDIFF_T, sizeof (X))


/* Stored state numbers (used for stacks). */
typedef yytype_int16 yy_state_t;

/* State numbers in computations.  */
typedef int yy_state_fast_t;

#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(Msgid) dgettext ("bison-runtime", Msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(Msgid) Msgid
# endif
#endif


#ifndef YY_ATTRIBUTE_PURE
# if defined __GNUC__ && 2 < __GNUC__ + (96 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_PURE __attribute__ ((__pure__))
# else
#  define YY_ATTRIBUTE_PURE
# endif
#endif

#ifndef YY_ATTRIBUTE_UNUSED
# if defined __GNUC__ && 2 < __GNUC__ + (7 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_UNUSED __attribute__ ((__unused__))
# else
#  define YY_ATTRIBUTE_UNUSED
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YY_USE(E) ((void) (E))
#else
# define YY_USE(E) /* empty */
#endif

/* Suppress an incorrect diagnostic about yylval being uninitialized.  */
#if defined __GNUC__ && ! defined __ICC && 406 <= __GNUC__ * 100 + __GNUC_MINOR__
# if __GNUC__ * 100 + __GNUC_MINOR__ < 407
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")
# else
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")              \
    _Pragma ("GCC diagnostic ignored \"-Wmaybe-uninitialized\"")
# endif
# define YY_IGNORE_MAYBE_UNINITIALIZED_END      \
    _Pragma ("GCC diagnostic pop")
#else
# define YY_INITIAL_VALUE(Value) Value
#endif
#ifndef YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_END
#endif
#ifndef YY_INITIAL_VALUE
# define YY_INITIAL_VALUE(Value) /* Nothing. */
#endif

#if defined __cplusplus && defined __GNUC__ && ! defined __ICC && 6 <= __GNUC__
# define YY_IGNORE_USELESS_CAST_BEGIN                          \
    _Pragma ("GCC diagnostic push")                            \
    _Pragma ("GCC diagnostic ignored \"-Wuseless-cast\"")
# define YY_IGNORE_USELESS_CAST_END            \
    _Pragma ("GCC diagnostic pop")
#endif
#ifndef YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_END
#endif


#define YY_ASSERT(E) ((void) (0 && (E)))

#if 1

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined EXIT_SUCCESS
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
      /* Use EXIT_SUCCESS as a witness for stdlib.h.  */
#     ifndef EXIT_SUCCESS
#      define EXIT_SUCCESS 0
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's 'empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (0)
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined EXIT_SUCCESS \
       && ! ((defined YYMALLOC || defined malloc) \
             && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef EXIT_SUCCESS
#    define EXIT_SUCCESS 0
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined EXIT_SUCCESS
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined EXIT_SUCCESS
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* 1 */

#if (! defined yyoverflow \
     && (! defined __cplusplus \
         || (defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE)) \
      + YYSTACK_GAP_MAXIMUM)

# define YYCOPY_NEEDED 1

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack_alloc, Stack)                           \
    do                                                                  \
      {                                                                 \
        YYPTRDIFF_T yynewbytes;                                         \
        YYCOPY (&yyptr->Stack_alloc, Stack, yysize);                    \
        Stack = &yyptr->Stack_alloc;                                    \
        yynewbytes = yystacksize * YYSIZEOF (*Stack) + YYSTACK_GAP_MAXIMUM; \
        yyptr += yynewbytes / YYSIZEOF (*yyptr);                        \
      }                                                                 \
    while (0)

#endif

#if defined YYCOPY_NEEDED && YYCOPY_NEEDED
/* Copy COUNT objects from SRC to DST.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(Dst, Src, Count) \
      __builtin_memcpy (Dst, Src, YY_CAST (YYSIZE_T, (Count)) * sizeof (*(Src)))
#  else
#   define YYCOPY(Dst, Src, Count)              \
      do                                        \
        {                                       \
          YYPTRDIFF_T yyi;                      \
          for (yyi = 0; yyi < (Count); yyi++)   \
            (Dst)[yyi] = (Src)[yyi];            \
        }                                       \
      while (0)
#  endif
# endif
#endif /* !YYCOPY_NEEDED */

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  204
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   5874

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  118
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  74
/* YYNRULES -- Number of rules.  */
#define YYNRULES  411
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  809

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   358


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_int8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     111,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   106,     2,
     113,   114,   109,   107,   112,   108,     2,   110,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   115,     2,
     104,     2,   105,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   117,     2,   116,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
      55,    56,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      75,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      85,    86,    87,    88,    89,    90,    91,    92,    93,    94,
      95,    96,    97,    98,    99,   100,   101,   102,   103
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   349,   349,   351,   357,   364,   365,   366,   367,   368,
     369,   398,   399,   404,   405,   408,   409,   412,   413,   416,
     422,   429,   430,   431,   436,   440,   444,   446,   450,   451,
     452,   459,   460,   461,   462,   463,   464,   465,   466,   467,
     468,   469,   470,   471,   472,   473,   474,   475,   476,   477,
     478,   479,   480,   481,   482,   483,   484,   485,   486,   487,
     488,   489,   490,   491,   492,   493,   494,   495,   496,   497,
     498,   499,   500,   501,   502,   503,   504,   505,   506,   507,
     510,   511,   512,   513,   514,   515,   516,   517,   518,   519,
     520,   521,   522,   523,   524,   525,   526,   527,   528,   529,
     532,   533,   534,   537,   541,   551,   552,   555,   556,   557,
     558,   559,   560,   561,   564,   565,   566,   569,   570,   571,
     572,   573,   574,   575,   576,   577,   578,   579,   580,   581,
     582,   583,   588,   589,   590,   591,   592,   593,   594,   595,
     596,   597,   598,   599,   600,   601,   602,   603,   604,   605,
     608,   611,   616,   620,   626,   631,   634,   639,   643,   649,
     656,   656,   662,   667,   673,   679,   685,   693,   694,   695,
     696,   697,   698,   699,   700,   701,   709,   710,   711,   712,
     713,   714,   715,   718,   718,   720,   721,   722,   723,   724,
     725,   728,   732,   734,   738,   744,   748,   752,   756,   763,
     767,   769,   770,   771,   777,   778,   779,   782,   784,   786,
     788,   790,   792,   794,   796,   800,   804,   806,   810,   812,
     813,   817,   823,   830,   831,   834,   835,   839,   845,   852,
     853,   858,   859,   860,   861,   862,   863,   868,   869,   870,
     871,   872,   873,   874,   880,   885,   886,   887,   888,   889,
     892,   893,   899,   900,   901,   902,   905,   906,   910,   911,
     912,   913,   914,   917,   918,   919,   920,   923,   925,   926,
     929,   930,   933,   938,   939,   944,   945,   950,   951,   952,
     954,   956,   958,   960,   962,   964,   966,   968,   971,   972,
     973,   974,   977,   978,   981,   986,   989,   994,  1000,  1001,
    1002,  1003,  1006,  1007,  1008,  1009,  1010,  1013,  1015,  1016,
    1017,  1018,  1019,  1020,  1021,  1022,  1023,  1024,  1028,  1029,
    1030,  1031,  1032,  1033,  1034,  1035,  1038,  1038,  1040,  1041,
    1044,  1045,  1046,  1047,  1048,  1051,  1052,  1053,  1059,  1063,
    1066,  1071,  1072,  1073,  1074,  1075,  1078,  1079,  1082,  1083,
    1087,  1088,  1089,  1090,  1091,  1092,  1093,  1094,  1095,  1096,
    1097,  1098,  1099,  1100,  1101,  1102,  1103,  1104,  1105,  1112,
    1113,  1114,  1115,  1116,  1117,  1118,  1119,  1120,  1121,  1122,
    1123,  1124,  1125,  1126,  1127,  1128,  1129,  1130,  1133,  1134,
    1135,  1136,  1137,  1138,  1139,  1140,  1141,  1142,  1143,  1144,
    1145,  1146,  1147,  1148,  1149,  1150,  1153,  1154,  1157,  1158,
    1161,  1165
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if 1
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  static const char *const yy_sname[] =
  {
  "end of file", "error", "invalid token", "tUNARY", "tINT", "tFLOAT",
  "tVARID", "tSTRING", "tSYMBOL", "tENDCLAUSE", "tCAST", "tFIELD",
  "tSCRIPT", "tWINDOW", "tMEMBER", "tCASTLIB", "tDELETE", "tDOWN", "tELSE",
  "tEXIT", "tFRAME", "tGLOBAL", "tGO", "tHILITE", "tIF", "tIN", "tINTO",
  "tMACRO", "tRETURN", "tMOVIE", "tNEXT", "tOF", "tPREVIOUS", "tPUT",
  "tREPEAT", "tSET", "tTHEN", "tTO", "tWHEN", "tWITH", "tWHILE",
  "tFACTORY", "tOPEN", "tPLAY", "tINSTANCE", "tGE", "tLE", "tEQ", "tNEQ",
  "tAND", "tOR", "tNOT", "tMOD", "tAFTER", "tBEFORE", "tCONCAT",
  "tCONTAINS", "tSTARTS", "tCHAR", "tCHARS", "tITEM", "tITEMS", "tLINE",
  "tLINES", "tWORD", "tWORDS", "tABBREVIATED", "tABBREV", "tABBR", "tLONG",
  "tSHORT", "tDATE", "tLAST", "tMENU", "tMENUS", "tMENUITEM", "tMENUITEMS",
  "tNUMBER", "tTHE", "tTIME", "tXTRAS", "tCASTLIBS", "tSOUND", "tSPRITE",
  "tINTERSECTS", "tWITHIN", "tTELL", "tPROPERTY", "tON", "tMETHOD",
  "tENDIF", "tENDREPEAT", "tENDTELL", "tASSERTERROR", "tDOT", "tINDEX",
  "tREFPAREN", "tRANGE", "tCMDTHE", "tCASE", "tCASEOF", "tCASELABEL",
  "tOTHERWISE", "tENDCASE", "'<'", "'>'", "'&'", "'+'", "'-'", "'*'",
  "'/'", "'\\n'", "','", "'('", "')'", "':'", "']'", "'['", "$accept",
  "script", "scriptpartlist", "scriptpart", "macro", "factory", "method",
  "methodlist", "nonemptymethodlist", "methodlistline", "handler",
  "endargdef", "CMDID", "ID", "idlist", "nonemptyidlist", "stmt",
  "stmt_insideif", "stmtoneliner", "proc", "cmdargs", "trailingcomma",
  "frameargs", "asgn", "to", "definevars", "ifstmt", "ifelsestmt", "endif",
  "case", "caselist", "otherwise", "loop", "tell", "when", "stmtlist",
  "nonemptystmtlist", "stmtlistline", "stmtlist_insideif",
  "nonemptystmtlist_insideif", "stmtlistline_insideif",
  "simpleexpr_nounarymath", "primary", "dotbase", "dotted", "dotargs",
  "cmdbase", "cmddotted", "var", "varorchunk", "varorthe", "chunk",
  "chunktype", "object", "refargs", "the", "theobj", "menu", "thedatetime",
  "thenumberof", "inof", "writablethe", "writabletheobj", "list",
  "proplist", "proppair", "unarymath", "simpleexpr", "expr",
  "expr_nounarymath", "expr_noeq", "sprite", "exprlist",
  "nonemptyexprlist", YY_NULLPTR
  };
  return yy_sname[yysymbol];
}
#endif

#define YYPACT_NINF (-638)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-329)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    4179,  -638,  4826,  -638,  -638,  -638,  -638,  -638,  -638,  3717,
    -638,    15,  -638,  4826,  2691,  3717,  2805,  -638,  -638,  4826,
     981,  -638,    23,  -638,  -638,  2919,   116,  3831,  -638,   -56,
    -638,  -638,  4826,  2919,  2691,  4826,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  2805,  4826,  4826,   -43,  4699,  4826,  2805,
    -638,  2805,   115,  4179,  -638,  -638,  -638,  -638,  1665,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,   159,   -13,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,   146,  -638,  -638,
    -638,  -638,  -638,  -638,  3033,  3033,  3033,  3033,  2805,  2805,
    2805,  2805,  4911,  2805,  1893,   -57,  -638,   175,   -15,  -638,
       8,  -638,    11,    21,  -638,  -638,    26,    12,  3033,  3033,
    2805,  2805,  3147,  4996,  2805,  3147,  3147,  2007,    30,    31,
    -638,   181,   220,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    1095,  -638,    36,    39,  5187,  4826,    48,  -638,   156,    42,
      49,  1209,  4826,  2805,  4826,    17,   111,    17,  -638,  -638,
      59,    60,  1323,    62,    69,    70,    57,    71,  4826,  -638,
    -638,    87,  5672,  5364,  -638,  -638,  2805,  2121,    73,  1437,
     122,  2805,  2805,  -638,  -638,  4826,  2235,  -638,   148,  -638,
     162,  -638,   178,  -638,  -638,   492,  5055,  5077,  5099,   321,
    -638,  5434,    99,   104,   110,   136,    61,   114,   -21,  -638,
    5685,   143,   173,  2121,  2349,   169,  2805,  -638,   160,  -638,
    -638,   180,  -638,   187,  -638,  4826,  -638,  -638,  1551,  5685,
    -638,    37,   107,   144,   149,   176,   271,   274,  5659,  -638,
    -638,  -638,  3603,  5338,   197,  -638,   213,  -638,   283,  2805,
    2805,  2805,  2805,  2805,  2805,  2805,  2805,  2805,  2805,  2805,
    2805,  2805,  2805,  2805,  2805,  2805,  2805,  -638,  -638,   357,
    -638,  -638,   215,  -638,  3939,    76,  -638,   230,  -638,   252,
    -638,   253,  -638,  3717,  3717,  3717,    63,   602,    80,  -638,
    -638,  2805,  2805,   258,    10,   261,  -638,  2805,   264,  -638,
     265,  -638,   267,  -638,   273,  4699,  4283,   275,  -638,    77,
    3261,  2805,   276,  -638,  5473,  -638,  -638,   279,   281,  -638,
     303,  5209,  5540,  -638,  -638,  5351,   385,   396,   403,  3147,
    2805,  3147,  2805,  3147,  2805,  3147,  2805,  -638,  -638,  -638,
    -638,    16,  -638,  2805,  2805,  2805,  2805,  -638,  2805,  3375,
    -638,  -638,  2805,  -638,  -638,  3603,   279,   328,  5231,  -638,
    -638,  -638,  -638,   399,  5751,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  1779,  3489,  3147,  3147,  5447,
    2463,  -638,  -638,  2805,   222,   222,   222,   222,  4120,  4120,
    -638,   288,   222,   222,   222,   222,   288,   -24,   -24,  -638,
    -638,   279,  2805,  2805,  2805,  2805,  2805,  2805,  2805,  2805,
    2805,  2805,  2805,  2805,  2805,  2805,  2805,  2805,  2805,  2805,
    -638,  -638,   314,  4595,   412,   323,  4283,  -638,  -638,  -638,
     324,    78,    79,  -638,   325,    81,   333,    83,  2805,  2805,
     336,  4283,  3261,  5553,   768,    10,  4826,  4826,  -638,  -638,
    -638,    10,  -638,  -638,  5566,  -638,  -638,  -638,  4283,  -638,
    -638,  -638,   340,  4283,  -638,  -638,   337,  4283,  2805,  2805,
    2805,  2805,   404,  -638,  5579,  -638,  -638,  2805,   338,  -638,
    2121,  2805,  -638,  -638,  2577,  3147,  3147,  3147,  -638,   737,
    -638,  3880,  -638,  5121,  -638,  5143,  -638,  -638,  3147,  5685,
    5685,  5685,  5685,  5685,  -638,  5685,  5685,  5460,   341,  2121,
    2805,  -638,  2805,    16,    16,    16,    16,  3147,  -638,  3147,
      16,  -638,  -638,  3147,  3147,  -638,  -638,  -638,  -638,  -638,
    -638,  2805,   344,  -638,   279,  5685,  -638,   222,   222,   222,
     222,  4120,  4120,  -638,   288,   222,   222,   222,   222,   288,
     -24,   -24,  -638,  -638,   279,  4595,  -638,  -638,    33,  4595,
    -638,  4387,  4283,  -638,  -638,   339,  -638,  -638,   343,  -638,
    -638,   349,  -638,  3658,  4768,  4283,   377,  -638,  -638,   359,
    -638,  -638,   184,  4826,  -638,  -638,   380,   363,  -638,  4283,
     466,  -638,  5764,  -638,  5165,  5764,  5764,  2805,  -638,   -49,
    -638,  -638,  5253,  -638,   279,  -638,  -638,  -638,  3147,  3147,
    3147,  3147,  -638,  2805,   362,  -638,  -638,  5325,  5685,  3147,
    3147,  3147,  3147,  -638,   448,   413,  -638,  -638,   279,  -638,
     371,  -638,   397,  4491,   378,  -638,  -638,  4595,  -638,  -638,
    -638,  -638,  -638,   379,  4283,   454,  2805,   401,   383,  -638,
    -638,    96,   384,  -638,   487,  4826,  2805,  2805,  2805,  2805,
    2805,  2805,  2805,  2805,  2805,  2805,  2805,  2805,  2805,  2805,
    2805,  2805,   425,  5646,  2805,  4071,  -638,   414,  -638,   402,
    -638,  -638,  -638,  -638,   279,  -638,  -638,  -638,  -638,  -638,
    -638,   445,  3147,  -638,   406,  -638,  -638,  4595,  -638,  -638,
     397,  4283,   430,  2805,  3772,   411,  -638,   415,  4283,  -638,
    4826,   211,   313,   313,   313,   616,   616,  -638,   374,   313,
     313,   313,   313,   374,   139,   139,  -638,  -638,  2805,  -638,
     -86,  4283,  -638,   416,  -638,   410,  3147,  -638,   397,  -638,
     434,   417,  4012,   420,  4283,  -638,  4283,  -638,   227,  -638,
    5764,  4283,  -638,  -638,  -638,  -638,  -638,   421,  -638,   422,
    4283,  4283,   443,  -638,  -638,  -638,  -638,  4283,   452,   455,
     439,   460,   441,   442,  -638,   444,  -638,  -638,  -638
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,    31,    28,    37,    44,    66,    75,    56,    38,    42,
      43,     0,    45,   100,   150,    46,     0,    47,    49,     0,
       0,    60,    61,    63,    64,   150,    65,     0,    73,     0,
      76,    74,     0,   150,   150,   100,    35,    36,    39,    40,
      50,    51,    53,    54,    78,    79,    32,    33,    34,    55,
      68,    41,    52,    57,    58,    59,    62,    71,    72,    69,
      70,    48,    77,     0,   100,     0,     0,    67,     0,     0,
       5,     0,     0,     2,     3,     6,     7,     8,   150,     9,
     105,   107,   114,   115,   116,   108,   109,   110,   111,   112,
     113,     0,   262,    82,    42,    81,    83,    85,    86,    46,
      87,    89,    96,    61,    95,    65,    97,    99,    84,    92,
      93,    88,    98,    94,    91,    90,    67,     0,    80,    29,
     237,   238,   240,   239,    37,    44,    56,    38,    39,    50,
      53,    78,    71,     0,   408,   267,   250,     0,   251,   248,
       0,   249,     0,     0,   136,   103,     0,   101,    66,    75,
      45,    60,     0,    71,    70,     0,     0,     0,     0,     0,
     348,   231,   232,   234,   235,   236,   300,   301,   349,   350,
     160,   351,   251,     0,     0,   100,     0,   138,     0,     0,
       0,   160,     0,     0,    71,   251,   248,     0,   271,   218,
       0,     0,   160,     0,     0,     0,     0,     0,   100,   106,
     146,   260,     0,     0,     1,     4,     0,     0,     0,   160,
       0,     0,     0,   147,    10,     0,     0,   275,   294,   273,
     294,   277,   294,   278,   294,     0,     0,     0,     0,    52,
     247,     0,   237,   238,   240,   239,     0,   267,     0,   338,
     410,     0,   409,     0,     0,     0,     0,   148,     0,   142,
     137,     0,   134,     0,   185,   102,   292,   293,   162,   163,
     233,    32,    33,    34,    55,    68,    62,   247,     0,   346,
     347,   155,   248,     0,     0,   121,     0,   123,    63,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   161,   151,   369,   160,
     370,   149,     0,   144,     0,     0,   139,     0,   140,     0,
     132,     0,   119,    49,    35,    36,     0,     0,   247,   183,
     184,     0,     0,     0,    17,     0,   129,    76,     0,   125,
       0,   127,     0,   189,     0,     0,   219,     0,   187,     0,
       0,     0,     0,   261,     0,   256,   259,   160,     0,   117,
     263,     0,     0,    30,   295,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   288,   290,   291,
     289,     0,   246,     0,     0,     0,     0,   336,     0,     0,
     337,   335,     0,   245,   241,   248,   160,   252,     0,   143,
     135,   186,   104,    63,   166,   308,   309,   310,   311,   312,
     313,   314,   315,   316,   317,     0,     0,     0,     0,   160,
       0,   122,   124,     0,   361,   362,   359,   360,   363,   364,
     356,   366,   367,   368,   358,   357,   365,   352,   353,   354,
     355,   160,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   161,
     153,   145,     0,   225,   191,     0,   219,   141,   133,   120,
     251,   248,     0,   269,   251,     0,   251,     0,     0,     0,
       0,   219,     0,     0,     0,    17,    28,     0,    21,    22,
      13,    18,    19,   130,     0,   126,   128,   190,   219,   215,
     223,   224,     0,   220,   221,   188,     0,   219,    57,    58,
      69,    70,     0,   330,     0,   201,   175,   161,     0,   118,
       0,     0,   265,   176,     0,     0,     0,     0,   279,     0,
     283,     0,   285,     0,   281,     0,   326,   327,     0,   344,
     345,   343,   341,   342,   339,   340,   411,   160,     0,     0,
       0,   254,     0,    40,    51,    54,    79,    57,   323,    58,
      59,   324,   325,    69,    70,   299,   303,   302,   298,   406,
     407,   161,     0,   156,   160,   165,   152,   380,   381,   378,
     379,   382,   383,   375,   385,   386,   387,   377,   376,   384,
     371,   372,   373,   374,   160,   225,   229,   230,   198,   226,
     227,     0,   219,    11,   180,     0,   167,   181,     0,   169,
     182,     0,   171,     0,     0,   219,     0,   329,   179,     0,
     173,    14,     0,   100,    20,   131,     0,     0,   222,   219,
      26,   388,   331,   389,     0,   333,   334,     0,   177,   204,
     257,   264,     0,   296,   160,   274,   272,   276,     0,     0,
       0,     0,   287,   161,     0,   242,   253,     0,   164,     0,
       0,     0,     0,   307,     0,     0,   305,   306,   160,   158,
       0,   154,   198,     0,     0,   192,   228,   225,   194,    12,
     168,   170,   172,     0,   219,     0,     0,     0,     0,   174,
      23,     0,     0,   216,    27,    28,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   219,   202,     0,   266,     0,
     280,   284,   286,   282,   160,   243,   255,   318,   320,   321,
     319,     0,     0,   322,     0,   157,   193,   225,   196,   199,
     198,   219,     0,     0,     0,     0,   207,     0,   219,   217,
      28,     0,   398,   399,   397,   400,   401,   394,   403,   404,
     405,   396,   395,   402,   390,   391,   392,   393,     0,   178,
       0,   219,   206,     0,   297,     0,     0,   159,   198,   195,
       0,     0,     0,     0,   219,   208,   219,    15,     0,    24,
     332,   219,   205,   200,   244,   304,   197,     0,   213,     0,
     219,   219,     0,    16,    25,   203,   214,   219,     0,     0,
       0,     0,     0,     0,   209,     0,   211,   210,   212
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -638,  -638,  -638,   481,  -638,  -638,  -638,    82,  -638,    75,
    -638,  -459,     0,     1,   -29,  -638,     2,  -445,   -63,  -638,
     259,  -257,   525,  -638,   373,  -638,  -638,  -638,  -637,  -638,
    -638,  -638,  -638,  -638,  -638,    74,  -638,    68,  -578,  -638,
     -26,  -133,    -4,  -638,     3,  -242,  -638,  -638,   -14,    19,
    -638,     6,  -638,  -638,   290,  -638,   158,   -90,  -638,  -638,
    -256,  -638,    94,  -638,  -638,   188,  -638,   218,    67,  -234,
    -455,   201,  -638,  -124
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,    72,    73,    74,    75,    76,   479,   480,   481,   482,
      77,   117,   118,   135,   146,   147,   491,    80,    81,    82,
     158,   297,   159,    83,   321,    84,    85,    86,   665,    87,
     629,   707,    88,    89,    90,   492,   493,   494,   588,   589,
     590,   160,   161,   137,   162,   346,    91,    92,   139,   462,
     187,   163,   371,   164,   217,   165,   555,   556,   166,   167,
     528,   188,   502,   141,   238,   239,   168,   169,   240,   299,
     622,   171,   241,   347
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      78,   383,    79,   119,   200,   136,   195,   662,   587,   248,
     242,   136,   138,   186,   145,   140,   142,   612,   172,   476,
     175,   173,   251,   136,   394,   726,   382,   253,   285,   781,
     185,   274,   276,   190,   212,   197,   145,   298,   409,   243,
     302,   526,   450,   309,   624,   625,   626,   527,   298,   143,
     311,   663,   704,   705,   319,   189,   244,   179,   334,   298,
     323,   325,   706,   328,   320,   145,   198,    78,   199,   201,
     330,   332,   337,    78,   348,    79,   298,   455,   496,  -268,
     595,   170,   598,   174,   601,   294,   295,   178,   468,   730,
     508,   379,   181,   769,   335,   380,   247,   737,   213,   477,
     192,   170,   279,   280,   281,   282,   283,   284,   395,   285,
     469,   472,   286,   287,   288,   204,   396,  -328,   340,   249,
     386,   478,   250,   664,   255,   298,   144,  -328,   350,   538,
     196,   786,   252,   230,   341,   237,   202,   254,   203,   298,
     587,   275,   277,   272,   587,   209,   305,   301,  -270,   768,
     303,   537,   562,   310,   267,   182,   183,   307,  -270,   306,
     312,   289,   290,   291,   292,   293,   294,   295,   336,   339,
     324,   326,   431,   329,   566,   387,   145,   377,   397,   356,
     331,   333,   338,   316,   349,   318,   398,   456,   497,  -268,
     596,   691,   599,   357,   602,   225,   226,   227,   228,   145,
     231,   279,   280,   281,   282,   283,   284,   738,   285,   358,
     243,   286,   287,   288,   373,   399,   353,   258,   259,   374,
     401,   268,   587,   400,   273,   375,   741,   244,   402,   378,
     385,   742,   743,   744,   745,   746,   747,   748,   749,   750,
     751,   752,   753,   754,   755,   756,   757,   403,   700,   701,
     317,   376,   298,   210,   211,   404,   392,   214,   215,   381,
     289,   290,   291,   292,   293,   294,   295,   308,   631,   245,
     246,   389,   489,   344,   285,  -250,  -250,   286,   351,   352,
     644,   778,   587,   355,   180,   382,   564,   649,   650,   651,
     652,   390,   191,   193,   655,   680,   215,   646,   391,   461,
     461,   461,   405,   780,    78,   406,   454,   660,   411,   136,
     136,   136,   413,   388,  -251,  -251,   460,   464,   466,   463,
     463,   463,   779,   215,   412,   584,   451,   661,   291,   292,
     293,   294,   295,   465,   467,    78,    78,   208,   794,   215,
     285,   457,   218,   220,   222,   224,   414,   415,   416,   417,
     418,   419,   420,   421,   422,   423,   424,   425,   426,   427,
     428,   429,   430,   458,   459,   691,   224,   224,   692,   475,
     260,   300,   483,   269,   270,   485,   486,   709,   487,   367,
     237,   368,   300,   369,   488,   370,   495,   505,   473,   474,
     634,   507,   509,   300,   484,   292,   293,   294,   295,   510,
     515,   724,   432,   433,   434,   435,   436,   437,   504,   438,
     300,   516,   439,   440,   441,   219,   221,   223,   517,   697,
     698,   699,   700,   701,   539,   585,   691,   519,   542,   521,
     591,   523,   617,   525,   592,   594,   597,   658,   256,   257,
     529,   530,   531,   532,   600,   533,   535,   605,   619,   536,
     670,   627,   630,    78,   671,   645,    78,   765,   659,   300,
     672,   442,   443,   444,   445,   446,   447,   448,   678,   449,
     679,    78,   682,   300,   683,   685,   715,   119,   613,   721,
     565,   698,   699,   700,   701,   725,   722,   664,    78,   729,
     731,   733,   735,    78,   736,   739,   740,    78,   758,   567,
     568,   569,   570,   571,   572,   573,   574,   575,   576,   577,
     578,   579,   580,   581,   582,   583,   764,   763,   766,   714,
     767,   771,   775,   359,   784,   787,   776,   783,   788,   360,
     593,   791,   796,   797,   800,   603,   604,   279,   280,   281,
     282,   283,   284,   802,   285,   606,   803,   286,   287,   288,
     804,   805,   806,   807,   205,   808,   614,   611,   503,   194,
     322,   618,   616,   666,   558,   723,   607,   534,     0,     0,
       0,   620,     0,     0,   536,     0,     0,   518,   632,   520,
     760,   522,     0,   524,   681,    78,   300,     0,     0,    78,
       0,    78,    78,   668,     0,     0,   289,   290,   291,   292,
     293,   294,   295,   470,     0,    78,     0,   647,     0,   648,
       0,     0,     0,     0,   145,     0,     0,     0,     0,    78,
       0,     0,     0,   557,   557,   559,   560,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   279,   280,   281,
     282,   283,   284,     0,   285,     0,     0,   286,   287,   288,
       0,   686,   687,    78,   688,   728,   669,    78,   691,     0,
       0,   692,   693,   694,    78,     0,     0,     0,     0,   677,
       0,     0,     0,     0,     0,     0,   119,     0,     0,     0,
     503,     0,     0,   684,   703,     0,     0,     0,     0,   623,
     623,   623,   623,     0,     0,    78,   289,   290,   291,   292,
     293,   294,   295,   471,     0,     0,   621,   621,   621,   621,
     695,   696,   697,   698,   699,   700,   701,    78,     0,     0,
       0,    78,     0,   635,   636,   637,     0,     0,    78,     0,
       0,   119,     0,   734,     0,     0,   642,     0,   732,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,    78,     0,     0,     0,   653,     0,   654,   638,   609,
       0,   656,   657,     0,    78,     0,    78,     0,     0,   762,
       0,    78,   279,   280,   281,   282,   283,   284,     0,   285,
      78,    78,   286,   287,   288,     0,     0,    78,     0,     0,
     772,     0,     0,     0,     0,   770,     0,     0,     0,     0,
       0,     0,   777,   279,   280,   281,   282,   283,   284,     0,
     285,     0,     0,   286,   287,   288,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   782,     0,     0,     0,     0,
       0,   289,   290,   291,   292,   293,   294,   295,   792,     0,
     793,     0,     0,     0,     0,   795,   710,   711,   712,   713,
       0,     0,     0,     0,   798,   799,     0,   717,   718,   719,
     720,   801,   289,   290,   291,   292,   293,   294,   295,   610,
       0,     0,     0,     0,     0,     0,     0,   623,   623,   623,
     623,   623,   623,   623,   623,   623,   623,   623,   623,   623,
     623,   623,   623,     0,   621,   621,   621,   621,   621,   621,
     621,   621,   621,   621,   621,   621,   621,   621,   621,   621,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     653,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   623,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   621,     0,     0,     0,
       0,     0,   176,     0,   785,   120,   121,     1,   122,   123,
      93,   124,   125,   148,   149,   126,   127,    94,    10,    95,
      96,    12,    97,    98,    99,   100,    17,    18,   101,   102,
      21,   103,    23,    24,   104,   105,   106,   107,    28,     0,
      30,    31,   108,   109,   110,   111,     0,     0,     0,     0,
       0,     0,   152,     0,    36,    37,     0,     0,     0,   128,
      39,   129,    41,   130,    43,   131,    45,    46,    47,    48,
      49,    50,    51,    52,    53,     0,    54,    55,    56,   153,
      58,     0,     0,    59,   154,    61,    62,   112,   113,   114,
     115,     0,     0,     0,   116,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   155,   156,
       0,     0,   177,     0,   133,     0,     0,     0,   134,   120,
     121,     1,   122,   123,    93,   124,   125,   148,   149,   126,
     127,    94,    10,    95,    96,    12,    97,    98,    99,   100,
      17,    18,   101,   102,    21,   103,   278,    24,   104,   105,
     106,   107,    28,     0,    30,    31,   108,   109,   110,   111,
     279,   280,   281,   282,   283,   284,   152,   285,    36,    37,
     286,   287,   288,   128,    39,   129,    41,   130,    43,   131,
      45,    46,    47,    48,    49,    50,    51,    52,    53,     0,
      54,    55,    56,   153,    58,     0,     0,    59,   154,    61,
      62,   112,   113,   114,   115,     0,     0,     0,   116,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   289,
     290,   291,   292,   293,   294,   295,     0,   296,   133,     0,
       0,     0,   134,   120,   121,     1,   122,   123,    93,   124,
     125,   148,   149,   126,   127,    94,    10,    95,    96,    12,
      97,    98,    99,   100,    17,   313,   101,   102,    21,   103,
      23,    24,   104,   105,   106,   107,    28,     0,    30,    31,
     108,   109,   110,   111,   279,   280,   281,   282,   283,   284,
     152,   285,   314,   315,   286,   287,   288,   128,    39,   129,
      41,   130,    43,   131,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,   153,    58,     0,
       0,    59,   154,    61,    62,   112,   113,   114,   115,     0,
       0,     0,   116,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   289,   290,   291,   292,   293,   294,   295,
       0,   296,   133,     0,     0,     0,   134,   120,   121,     1,
     122,   123,    93,   124,   125,   148,   149,   126,   127,    94,
      10,    95,    96,    12,    97,    98,    99,   100,    17,    18,
     101,   102,    21,   103,    23,    24,   104,   105,   106,   107,
      28,     0,   327,    31,   108,   109,   110,   111,   279,   280,
     281,   282,   283,   284,   152,   285,    36,    37,   286,   287,
     288,   128,    39,   129,    41,   130,    43,   131,    45,    46,
      47,    48,    49,    50,    51,    52,    53,     0,    54,    55,
      56,   153,    58,     0,     0,    59,   154,    61,    62,   112,
     113,   114,   115,     0,     0,     0,   116,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   289,   290,   291,
     292,   293,   294,   295,     0,   296,   133,     0,     0,     0,
     134,   120,   121,     1,   122,   123,    93,   124,   125,   148,
     149,   126,   127,    94,    10,    95,    96,    12,    97,    98,
      99,   100,    17,    18,   101,   102,    21,   103,    23,    24,
     104,   105,   106,   107,    28,     0,    30,    31,   108,   109,
     110,   111,   279,   280,   281,   282,   283,   284,   152,   285,
      36,    37,   286,   287,   288,   128,    39,   129,    41,   130,
      43,   131,    45,    46,    47,    48,    49,    50,    51,    52,
      53,     0,    54,    55,    56,   153,    58,     0,     0,    59,
     154,    61,    62,   112,   113,   114,   115,     0,     0,     0,
     116,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   289,   290,   291,   292,   293,   294,   295,     0,   296,
     133,     0,     0,     0,   134,   120,   121,     1,   122,   123,
      93,   124,   125,   148,   149,   126,   127,    94,    10,    95,
      96,    12,    97,    98,    99,   100,    17,    18,   101,   102,
      21,   103,   393,    24,   104,   105,   106,   107,    28,     0,
      30,    31,   108,   109,   110,   111,   279,   280,   281,   282,
     283,   284,   152,   285,    36,    37,   286,   287,   288,   128,
      39,   129,    41,   130,    43,   131,    45,    46,    47,    48,
      49,    50,    51,    52,    53,     0,    54,    55,    56,   153,
      58,     0,     0,    59,   154,    61,    62,   112,   113,   114,
     115,     0,     0,     0,   116,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   289,   290,   291,   292,   293,
     294,   295,     0,     0,   133,     0,     0,     0,   134,   120,
     121,     1,   122,   123,    93,   124,   125,   148,   149,   126,
     127,    94,    10,    95,    96,    12,    97,    98,    99,   100,
      17,    18,   101,   102,    21,   103,    23,    24,   104,   105,
     106,   107,    28,     0,    30,    31,   108,   109,   110,   111,
       0,     0,   206,     0,     0,     0,   152,     0,    36,    37,
       0,     0,     0,   128,    39,   129,    41,   130,    43,   131,
      45,    46,    47,    48,    49,    50,    51,    52,    53,     0,
      54,    55,    56,   153,    58,     0,     0,    59,   154,    61,
      62,   112,   113,   114,   115,     0,     0,     0,   116,  -258,
    -258,   207,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   155,   156,     0,     0,     0,     0,   157,     0,
       0,     0,   134,   120,   121,     1,   122,   123,    93,   124,
     125,   148,   149,   126,   127,    94,    10,    95,    96,    12,
      97,    98,    99,   100,    17,    18,   101,   102,    21,   103,
      23,    24,   104,   105,   106,   107,    28,     0,    30,    31,
     108,   109,   110,   111,     0,     0,     0,     0,     0,     0,
     152,     0,    36,    37,     0,     0,     0,   128,   543,   129,
     544,   130,   545,   131,   546,    46,    47,    48,    49,    50,
      51,    52,   547,   548,   549,   550,    56,   153,    58,   551,
     552,   553,   554,    61,    62,   112,   113,   114,   115,     0,
       0,     0,   116,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   155,   156,     0,     0,
       0,     0,   133,     0,     0,     0,   134,   232,   233,     1,
     234,   235,    93,   124,   125,   148,   149,   126,   127,    94,
      10,    95,    96,    12,    97,    98,    99,   100,    17,    18,
     101,   102,    21,   103,    23,    24,   104,   105,   106,   107,
      28,     0,    30,    31,   108,   109,   110,   111,     0,     0,
       0,     0,     0,     0,   152,     0,    36,    37,     0,     0,
       0,   128,    39,   129,    41,   130,    43,   131,    45,    46,
      47,    48,    49,    50,    51,    52,    53,     0,    54,    55,
      56,   153,    58,     0,     0,    59,   154,    61,    62,   112,
     113,   114,   115,     0,     0,     0,   116,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     155,   156,     0,     0,     0,     0,   133,     0,   236,     0,
     134,   120,   121,     1,   122,   123,    93,   124,   125,   148,
     149,   126,   127,    94,    10,    95,    96,    12,    97,    98,
      99,   100,    17,    18,   101,   102,    21,   103,    23,    24,
     104,   105,   106,   107,    28,     0,    30,    31,   108,   109,
     110,   111,     0,     0,     0,     0,     0,     0,   152,     0,
      36,    37,     0,     0,     0,   128,    39,   129,    41,   130,
      43,   131,    45,    46,    47,    48,    49,    50,    51,    52,
      53,     0,    54,    55,    56,   153,    58,     0,     0,    59,
     154,    61,    62,   112,   113,   114,   115,     0,     0,     0,
     116,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   155,   156,     0,     0,     0,     0,
     133,   271,     0,     0,   134,   120,   121,     1,   122,   123,
      93,   124,   125,   148,   149,   126,   127,    94,    10,    95,
      96,    12,    97,    98,    99,   100,    17,    18,   101,   102,
      21,   103,    23,    24,   104,   105,   106,   107,    28,     0,
      30,    31,   108,   109,   110,   111,     0,     0,     0,     0,
       0,     0,   152,     0,    36,    37,     0,     0,     0,   128,
      39,   129,    41,   130,    43,   131,    45,    46,    47,    48,
      49,    50,    51,    52,    53,     0,    54,    55,    56,   153,
      58,     0,     0,    59,   154,    61,    62,   112,   113,   114,
     115,     0,     0,     0,   116,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   155,   156,
       0,     0,     0,     0,   133,   345,     0,     0,   134,   120,
     121,     1,   122,   123,    93,   124,   125,   148,   149,   126,
     127,    94,    10,    95,    96,    12,    97,    98,    99,   100,
      17,    18,   101,   102,    21,   103,    23,    24,   104,   105,
     106,   107,    28,     0,    30,    31,   108,   109,   110,   111,
       0,     0,     0,     0,     0,     0,   152,     0,    36,    37,
       0,     0,     0,   128,    39,   129,    41,   130,    43,   131,
      45,    46,    47,    48,    49,    50,    51,    52,    53,     0,
      54,    55,    56,   153,    58,     0,     0,    59,   154,    61,
      62,   112,   113,   114,   115,     0,     0,     0,   116,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   155,   156,     0,     0,     0,     0,   133,   354,
       0,     0,   134,   120,   121,     1,   122,   123,    93,   124,
     125,   148,   149,   126,   127,    94,    10,    95,    96,    12,
      97,    98,    99,   100,    17,    18,   101,   102,    21,   103,
      23,    24,   104,   105,   106,   107,    28,     0,    30,    31,
     108,   109,   110,   111,     0,     0,     0,     0,     0,     0,
     152,     0,    36,    37,     0,     0,     0,   128,    39,   129,
      41,   130,    43,   131,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,   153,    58,     0,
       0,    59,   154,    61,    62,   112,   113,   114,   115,     0,
       0,     0,   116,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   155,   156,     0,     0,
       0,     0,   133,   384,     0,     0,   134,   120,   121,     1,
     122,   123,    93,   124,   125,   148,   149,   126,   127,    94,
      10,    95,    96,    12,    97,    98,    99,   100,    17,    18,
     101,   102,    21,   103,    23,    24,   104,   105,   106,   107,
      28,     0,    30,    31,   108,   109,   110,   111,     0,     0,
       0,     0,     0,     0,   152,     0,    36,    37,     0,     0,
       0,   128,    39,   129,    41,   130,    43,   131,    45,    46,
      47,    48,    49,    50,    51,    52,    53,     0,    54,    55,
      56,   153,    58,     0,     0,    59,   154,    61,    62,   112,
     113,   114,   115,     0,     0,     0,   116,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     155,   156,     0,     0,     0,     0,   133,   563,     0,     0,
     134,   120,   121,     1,   122,   123,    93,   124,   125,   148,
     149,   126,   127,    94,    10,    95,    96,    12,    97,    98,
      99,   100,    17,    18,   101,   102,    21,   103,    23,    24,
     104,   105,   106,   107,    28,     0,    30,    31,   108,   109,
     110,   111,     0,     0,     0,     0,     0,     0,   152,     0,
      36,    37,     0,     0,     0,   128,    39,   129,    41,   130,
      43,   131,    45,    46,    47,    48,    49,    50,    51,    52,
      53,     0,    54,    55,    56,   153,    58,     0,     0,    59,
     154,    61,    62,   112,   113,   114,   115,     0,     0,     0,
     116,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   155,   156,     0,     0,     0,     0,
     133,   633,     0,     0,   134,   120,   121,     1,   122,   123,
      93,   124,   125,   148,   149,   126,   127,    94,    10,    95,
      96,   150,    97,    98,    99,   100,    17,    18,   101,   102,
     151,   103,    23,    24,   104,   105,   106,   107,    28,     0,
      30,    31,   108,   109,   110,   111,     0,     0,     0,     0,
       0,     0,   152,     0,    36,    37,     0,     0,     0,   128,
      39,   129,    41,   130,    43,   131,    45,    46,    47,    48,
      49,    50,    51,    52,    53,     0,    54,    55,    56,   153,
      58,     0,     0,    59,   154,    61,    62,   112,   113,   114,
     115,     0,     0,     0,   116,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   155,   156,
       0,     0,     0,     0,   157,     0,     0,     0,   134,   120,
     121,     1,   122,   123,    93,   124,   125,   148,   149,   126,
     127,    94,    10,    95,    96,    12,    97,    98,    99,   100,
      17,    18,   101,   102,    21,   103,    23,    24,   104,   105,
     106,   107,    28,     0,    30,    31,   108,   109,   110,   111,
       0,     0,     0,     0,     0,     0,   152,     0,    36,    37,
       0,     0,     0,   128,    39,   129,    41,   130,    43,   131,
      45,    46,    47,    48,    49,    50,    51,    52,    53,     0,
      54,    55,    56,   153,    58,     0,     0,    59,   154,    61,
      62,   112,   113,   114,   115,     0,     0,     0,   116,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   155,   156,     0,     0,     0,     0,   133,     0,
       0,     0,   134,   120,   121,     1,   122,   123,    93,   124,
     125,   148,   149,   126,   127,    94,    10,    95,    96,    12,
      97,    98,    99,   100,    17,    18,   101,   102,    21,   103,
      23,    24,   104,   105,   106,   107,    28,     0,    30,    31,
     108,   109,   110,   111,     0,     0,     0,     0,     0,     0,
     152,     0,    36,    37,     0,     0,     0,   128,    39,   129,
      41,   130,    43,   131,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,   153,    58,     0,
       0,    59,   154,    61,    62,   112,   113,   114,   115,     0,
       0,     0,   116,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   155,   156,     0,     0,
       0,     0,   157,     0,     0,     0,   134,   120,   121,     1,
     122,   123,    93,   124,   125,   148,   149,   126,   127,    94,
      10,    95,    96,    12,    97,    98,    99,   100,    17,    18,
     101,   102,    21,   103,    23,    24,   104,   105,   106,   107,
      28,     0,    30,    31,   108,   109,   110,   111,     0,     0,
       0,     0,     0,     0,   152,     0,    36,    37,     0,     0,
       0,   128,    39,   129,    41,   130,    43,   131,    45,    46,
      47,    48,    49,    50,    51,    52,    53,     0,    54,    55,
      56,   153,    58,     0,     0,    59,    60,    61,    62,   112,
     113,   114,   115,     0,     0,     0,   116,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     155,   156,     0,     0,     0,     0,   216,     0,     0,     0,
     134,   120,   121,     1,   122,   123,    93,   124,   125,   148,
     149,   126,   127,    94,    10,    95,    96,    12,    97,    98,
      99,   100,    17,    18,   101,   102,    21,   103,    23,    24,
     104,   105,   106,   107,    28,     0,    30,    31,   108,   109,
     110,   111,     0,     0,     0,     0,     0,     0,   152,     0,
      36,    37,     0,     0,     0,   128,    39,   129,    41,   130,
      43,   131,    45,    46,    47,    48,    49,    50,    51,    52,
      53,     0,    54,    55,    56,   153,    58,     0,     0,    59,
      60,    61,    62,   112,   113,   114,   115,     0,     0,     0,
     116,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   155,   156,     0,     0,     0,     0,
     133,     0,     0,     0,   134,   120,   121,     1,   122,   123,
      93,   124,   125,   148,   149,   126,   127,    94,    10,    95,
      96,    12,    97,    98,    99,   100,    17,    18,   101,   102,
      21,   103,    23,    24,   104,   105,   106,   107,    28,     0,
      30,    31,   108,   109,   110,   111,     0,     0,     0,     0,
       0,     0,   152,     0,    36,    37,     0,     0,     0,   128,
      39,   129,    41,   130,    43,   131,    45,    46,    47,    48,
      49,    50,    51,    52,   498,     0,   499,    55,    56,   153,
      58,     0,     0,   500,   501,    61,    62,   112,   113,   114,
     115,     0,     0,     0,   116,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   155,   156,
       0,     0,     0,     0,   133,     0,     0,     0,   134,   232,
     233,     1,   234,   235,    93,   124,   125,   148,   149,   126,
     127,    94,    10,    95,    96,    12,    97,    98,    99,   100,
      17,    18,   101,   102,    21,   103,    23,    24,   104,   105,
     106,   107,    28,     0,    30,    31,   108,   109,   110,   111,
       0,     0,     0,     0,     0,     0,   152,     0,    36,    37,
       0,     0,     0,   128,    39,   129,    41,   130,    43,   131,
      45,    46,    47,    48,    49,    50,    51,    52,    53,     0,
      54,    55,    56,   153,    58,     0,     0,    59,   154,    61,
      62,   112,   113,   114,   115,     0,     0,     0,   116,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   155,   156,     0,     0,     0,     0,   133,     0,
       0,     0,   134,   120,   121,     1,   122,   123,    93,   124,
     125,   148,   149,   126,   127,    94,    10,    95,    96,    12,
      97,    98,    99,   100,    17,    18,   101,   102,    21,   103,
      23,    24,   104,   105,   106,   107,    28,     0,    30,    31,
     108,   109,   110,   111,     0,     0,     0,     0,     0,     0,
     152,     0,    36,    37,     0,     0,     0,   128,    39,   129,
      41,   130,    43,   131,    45,    46,    47,    48,    49,    50,
      51,    52,   547,     0,   549,    55,    56,   153,    58,     0,
       0,   553,   554,    61,    62,   112,   113,   114,   115,     0,
       0,     0,   116,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   155,   156,     0,     0,
       0,     0,   133,     0,     0,     0,   134,   120,   121,     1,
     122,   123,    93,   124,   125,   148,   149,   126,   127,    94,
      10,    95,    96,    12,    97,    98,    99,   100,    17,    18,
     101,   102,    21,   103,    23,    24,   104,   105,   106,   107,
      28,     0,    30,    31,   108,   109,   110,   111,     0,     0,
       0,     0,     0,     0,   152,     0,    36,    37,     0,   673,
       0,   128,    39,   129,    41,   130,    43,   131,    45,    46,
      47,    48,    49,    50,    51,    52,    53,     0,    54,    55,
      56,   153,    58,     0,     0,    59,   154,    61,    62,   112,
     113,   114,   115,     0,     0,     0,   116,     0,     0,     0,
       0,     0,     0,   279,   280,   281,   282,   283,   284,     0,
     285,     0,     0,   286,   287,   288,   133,     0,     0,     0,
     134,   120,   121,     1,   122,   123,    93,   124,   125,     5,
       6,   126,   127,    94,    10,    95,    96,    12,    97,    98,
      99,   100,    17,    18,   101,   102,    21,   103,    23,    24,
     104,   105,   106,   107,    28,     0,    30,    31,   108,   109,
     110,   111,   289,   290,   291,   292,   293,   294,   295,   674,
      36,    37,     0,   773,     0,   128,    39,   129,    41,   130,
      43,   131,    45,    46,    47,    48,    49,    50,    51,    52,
      53,     0,    54,    55,    56,   132,    58,     0,     0,    59,
      60,    61,    62,   112,   113,   114,   115,     0,     0,     0,
     116,     0,     0,     0,     0,     0,     0,   279,   280,   281,
     282,   283,   284,     0,   285,     0,     0,   286,   287,   288,
     133,     0,     0,     0,   134,   120,   121,     1,   122,   123,
      93,     3,     4,     5,     6,     7,     8,    94,    10,    95,
      96,    12,    97,    98,    99,   100,    17,    18,   101,   102,
      21,   103,    23,    24,   104,   105,   106,   107,    28,     0,
      30,    31,   108,   109,   110,   111,   289,   290,   291,   292,
     293,   294,   295,   774,    36,    37,     0,     0,     0,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,     0,    54,    55,    56,   184,
      58,   639,     0,    59,    60,    61,    62,   112,   113,   114,
     115,     0,     0,     0,   116,   279,   280,   281,   282,   283,
     284,     0,   285,     0,     0,   286,   287,   288,     0,     0,
     452,     0,     0,     0,   133,     1,     0,     0,   134,     3,
       4,     5,     6,     7,     8,     9,    10,     0,    11,    12,
      13,    14,    15,    16,    17,    18,     0,    20,    21,    22,
      23,    24,    25,    26,    27,     0,    28,    29,    30,    31,
       0,    33,    34,    35,   289,   290,   291,   292,   293,   294,
     295,     0,    36,    37,     0,     0,     0,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,   789,    54,    55,    56,    57,    58,     0,
       0,    59,    60,    61,    62,    63,    64,     0,     0,    66,
       0,     0,    67,     0,     0,     0,     0,    68,    69,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     453,     0,    71,     0,     0,     0,     0,   279,   280,   281,
     282,   283,   284,     0,   285,     0,     0,   286,   287,   288,
       0,     0,     0,     0,     0,     0,     0,     1,     0,     0,
       0,     3,     4,     5,     6,     7,     8,     9,    10,     0,
      11,    12,    13,    14,    15,    16,    17,    18,     0,    20,
      21,    22,    23,    24,    25,    26,    27,     0,    28,    29,
      30,    31,     0,    33,    34,    35,   289,   290,   291,   292,
     293,   294,   295,   790,    36,    37,     0,     0,     0,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,     0,    54,    55,    56,    57,
      58,     0,     0,    59,    60,    61,    62,    63,    64,     0,
       0,    66,     0,     0,    67,   279,   280,   281,   282,    68,
      69,     0,   285,     0,     0,   286,   287,   288,     0,     0,
       0,     0,   490,     0,    71,     1,   761,     0,     2,     3,
       4,     5,     6,     7,     8,     9,    10,     0,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,     0,    28,    29,    30,    31,
      32,    33,    34,    35,   289,   290,   291,   292,   293,   294,
     295,     0,    36,    37,     0,     0,     0,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,    57,    58,     0,
       0,    59,    60,    61,    62,    63,    64,    65,     0,    66,
       0,     0,    67,     0,     0,     0,     0,    68,    69,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     1,
      70,     0,    71,     3,     4,     5,     6,     7,     8,     9,
      10,     0,    11,    12,    13,    14,    15,    16,    17,    18,
       0,    20,    21,    22,    23,    24,    25,    26,    27,     0,
      28,    29,    30,    31,     0,    33,    34,    35,     0,     0,
       0,     0,     0,     0,     0,     0,    36,    37,     0,     0,
       0,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    53,     0,    54,    55,
      56,    57,    58,     0,     0,    59,    60,    61,    62,    63,
      64,     0,     0,    66,     0,     0,    67,     0,     0,     0,
       0,    68,    69,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     1,   490,     0,    71,     3,     4,     5,
       6,     7,     8,     9,    10,     0,    11,    12,    13,    14,
      15,    16,    17,    18,     0,    20,    21,    22,    23,    24,
      25,    26,    27,     0,    28,    29,    30,    31,     0,    33,
      34,    35,     0,     0,     0,     0,     0,     0,     0,     0,
      36,    37,     0,     0,     0,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      53,     0,    54,    55,    56,    57,    58,     0,     0,    59,
      60,    61,    62,    63,    64,     0,     0,    66,     0,     0,
      67,     0,     0,     0,     0,    68,    69,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     1,   667,     0,
      71,     3,     4,     5,     6,     7,     8,     9,    10,     0,
      11,    12,    13,    14,    15,    16,    17,    18,     0,    20,
      21,    22,    23,    24,    25,    26,    27,     0,    28,    29,
      30,    31,     0,    33,    34,    35,     0,     0,     0,     0,
       0,     0,     0,     0,    36,    37,     0,     0,     0,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,     0,    54,    55,    56,    57,
      58,     0,     0,    59,    60,    61,    62,    63,    64,     0,
       0,    66,     0,     0,    67,     0,     0,     0,     0,    68,
      69,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     1,   727,     0,    71,     3,     4,     5,     6,     7,
       8,     9,    10,     0,    11,    12,    13,    14,    15,    16,
      17,    18,     0,    20,    21,    22,    23,    24,    25,    26,
      27,     0,    28,    29,    30,    31,     0,    33,    34,    35,
       0,     0,     0,     0,     0,     0,     0,     0,    36,    37,
       0,     0,     0,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,     0,
      54,    55,    56,    57,    58,     0,     0,    59,    60,    61,
      62,    63,    64,     0,     0,     0,     0,     0,    67,     0,
       0,     0,     0,    68,    69,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     1,   586,     0,    71,     3,
       4,     5,     6,     7,     8,     9,    10,     0,    11,    12,
      13,    14,    15,     0,    17,    18,     0,    20,    21,    22,
      23,    24,    25,   105,    27,     0,    28,     0,    30,    31,
       0,    33,    34,    35,     0,     0,     0,     0,     0,     0,
       0,     0,    36,    37,     0,     0,     0,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,    57,    58,     0,
       0,    59,    60,    61,    62,   675,    64,     0,     0,     0,
       0,     0,    67,     0,     0,     0,     0,    68,     0,     0,
       0,     0,     0,     0,     0,   676,     0,     0,     0,     0,
       0,     0,    71,   279,   280,   281,   282,   283,   284,     0,
     285,     0,     0,   286,   287,   288,     0,     0,     0,     0,
       0,     0,     1,     0,     0,    93,     3,     4,     5,     6,
       7,     8,    94,    10,    95,    96,    12,    97,    98,    99,
     100,    17,    18,   101,   102,    21,   103,    23,    24,   104,
     105,   106,   107,    28,     0,    30,    31,   108,   109,   110,
     111,     0,   289,   290,   291,   292,   293,   294,   295,    36,
      37,     0,     0,     0,    38,    39,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    53,
       0,    54,    55,    56,    57,    58,     0,     0,    59,    60,
      61,    62,   112,   113,   114,   115,     0,     1,     0,   116,
      93,     3,     4,     5,     6,     7,     8,    94,    10,    95,
      96,    12,    97,    98,    99,   100,    17,    18,   101,   102,
      21,   103,    23,    24,   104,   105,   106,   107,    28,     0,
      30,    31,   108,   109,   110,   111,     0,     0,     0,     0,
       0,     0,     0,     0,    36,    37,     0,     0,     0,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,   229,    53,     0,    54,    55,    56,    57,
      58,     0,     0,    59,    60,    61,    62,   112,   113,   114,
     115,     0,     1,     0,   116,    93,     3,     4,     5,     6,
       7,     8,    94,    10,    95,    96,    12,    97,    98,    99,
     100,    17,    18,   101,   102,    21,   103,    23,    24,   104,
     105,   106,   107,    28,     0,    30,    31,   108,   109,   110,
     111,     0,     0,     0,     0,     0,     0,     0,     0,    36,
      37,     0,     0,     0,    38,    39,    40,    41,    42,    43,
      44,    45,   261,   262,   263,   264,   265,    51,   229,    53,
       0,    54,    55,   266,    57,    58,     0,     0,    59,    60,
      61,    62,   112,   113,   114,   115,   361,     0,     0,   116,
       0,     0,   362,     0,     0,     0,     0,     0,     0,     0,
     279,   280,   281,   282,   283,   284,     0,   285,   363,     0,
     286,   287,   288,     0,   364,     0,     0,     0,     0,     0,
       0,     0,   279,   280,   281,   282,   283,   284,     0,   285,
     365,     0,   286,   287,   288,     0,   366,     0,     0,     0,
       0,     0,     0,     0,   279,   280,   281,   282,   283,   284,
       0,   285,   640,     0,   286,   287,   288,     0,     0,   289,
     290,   291,   292,   293,   294,   295,   279,   280,   281,   282,
     283,   284,     0,   285,   641,     0,   286,   287,   288,     0,
       0,   289,   290,   291,   292,   293,   294,   295,   279,   280,
     281,   282,   283,   284,     0,   285,   702,     0,   286,   287,
     288,     0,     0,   289,   290,   291,   292,   293,   294,   295,
     686,   687,     0,   688,   689,   690,     0,   691,     0,     0,
     692,   693,   694,   304,     0,   289,   290,   291,   292,   293,
     294,   295,   279,   280,   281,   282,   283,   284,     0,   285,
       0,     0,   286,   287,   288,     0,     0,   289,   290,   291,
     292,   293,   294,   295,   279,   280,   281,   282,   283,   284,
       0,   285,     0,     0,   286,   287,   288,     0,     0,   695,
     696,   697,   698,   699,   700,   701,   279,   280,   281,   282,
     283,   284,     0,   285,     0,     0,   286,   287,   288,     0,
       0,   289,   290,   291,   292,   293,   294,   295,   279,   280,
     281,   282,   283,   284,     0,   285,   511,     0,   286,   287,
     288,     0,     0,   289,   290,   291,   292,   293,   294,   295,
       0,     0,     0,     0,     0,   512,     0,     0,   540,     0,
       0,     0,     0,     0,     0,   289,   290,   291,   292,   293,
     294,   295,     0,     0,     0,     0,     0,   541,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   289,   290,   291,
     292,   293,   294,   295,     0,     0,     0,     0,     0,   708,
     279,   280,   281,   282,   283,   284,     0,   285,     0,     0,
     286,   287,   288,   279,   280,   281,   282,   283,   284,     0,
     285,     0,     0,   286,   287,   288,   279,   280,   281,   282,
     283,   284,     0,   285,     0,     0,   286,   287,   288,   279,
     280,   281,   282,   283,   284,     0,   285,     0,     0,   286,
     287,   288,     0,     0,     0,     0,     0,     0,     0,   289,
     290,   291,   292,   293,   294,   295,     0,     0,     0,     0,
       0,   716,   289,   290,   291,   292,   293,   294,   295,     0,
     410,     0,   372,     0,     0,   289,   290,   291,   292,   293,
     294,   295,     0,   514,     0,   372,     0,     0,   289,   290,
     291,   292,   293,   294,   295,     0,     0,     0,   343,   279,
     280,   281,   282,   283,   284,     0,   285,     0,     0,   286,
     287,   288,   432,   433,   434,   435,   436,   437,     0,   438,
       0,     0,   439,   440,   441,   432,   433,   434,   435,   436,
     437,     0,   438,     0,     0,   439,   440,   441,   279,   280,
     281,   282,   283,   284,     0,   285,     0,     0,   286,   287,
     288,     0,     0,     0,     0,     0,     0,     0,   289,   290,
     291,   292,   293,   294,   295,     0,     0,     0,   372,     0,
       0,   442,   443,   444,   445,   446,   447,   448,     0,   561,
       0,     0,     0,     0,   442,   443,   444,   445,   446,   447,
     448,     0,   643,     0,     0,     0,     0,   289,   290,   291,
     292,   293,   294,   295,   506,   279,   280,   281,   282,   283,
     284,     0,   285,     0,     0,   286,   287,   288,   279,   280,
     281,   282,   283,   284,     0,   285,     0,     0,   286,   287,
     288,   279,   280,   281,   282,   283,   284,     0,   285,     0,
       0,   286,   287,   288,   279,   280,   281,   282,   283,   284,
       0,   285,     0,     0,   286,   287,   288,     0,     0,     0,
       0,     0,     0,     0,   289,   290,   291,   292,   293,   294,
     295,   513,     0,     0,     0,     0,     0,   289,   290,   291,
     292,   293,   294,   295,   608,     0,     0,     0,     0,     0,
     289,   290,   291,   292,   293,   294,   295,   615,     0,     0,
       0,     0,     0,   289,   290,   291,   292,   293,   294,   295,
     628,   279,   280,   281,   282,   283,   284,     0,   285,     0,
       0,   286,   287,   288,   279,   280,   281,   282,   283,   284,
       0,   285,     0,     0,   286,   287,   288,   279,   280,   281,
     282,   283,   284,     0,   285,     0,     0,   286,   287,   288,
     279,   280,   281,   282,   283,   284,     0,   285,     0,     0,
     286,   287,   288,   407,   408,     0,     0,     0,     0,     0,
     289,   290,   291,   292,   293,   294,   295,   759,     0,     0,
       0,     0,     0,   289,   290,   291,   292,   293,   294,   295,
       0,     0,   342,     0,     0,     0,   289,   290,   291,   292,
     293,   294,   295,     0,     0,     0,     0,     0,     0,   289,
     290,   291,   292,   293,   294,   295,   432,   433,   434,   435,
     436,   437,     0,   438,     0,     0,   439,   440,   441,   686,
     687,     0,   688,   689,   690,     0,   691,     0,     0,   692,
     693,   694,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   442,   443,   444,   445,   446,
     447,   448,     0,     0,     0,     0,     0,     0,   695,   696,
     697,   698,   699,   700,   701
};

static const yytype_int16 yycheck[] =
{
       0,   243,     0,     2,    67,     9,    35,   585,   453,     1,
     134,    15,     9,    27,    13,     9,     1,   476,    15,     9,
      19,    15,     1,    27,   258,   662,   112,     1,    52,   115,
      27,     1,     1,    32,    47,    64,    35,   170,   272,    96,
       1,    25,   299,     1,   499,   500,   501,    31,   181,    34,
       1,    18,   101,   102,    37,   111,   113,    34,     1,   192,
       1,     1,   111,     1,    47,    64,    65,    67,   111,    68,
       1,     1,     1,    73,     1,    73,   209,     1,     1,     1,
       1,    14,     1,    16,     1,   109,   110,    20,    25,   667,
     347,   112,    25,   730,    37,   116,   111,     1,   111,    89,
      33,    34,    45,    46,    47,    48,    49,    50,    71,    52,
      47,    31,    55,    56,    57,     0,    79,    37,    31,   111,
     244,   111,   111,    90,   112,   258,   111,    47,     6,   386,
      63,   768,   111,   132,    47,   134,    69,   111,    71,   272,
     585,   111,   111,   157,   589,    78,   175,   111,    37,   727,
     111,   385,   409,   111,   153,    39,    40,     1,    47,   111,
     111,   104,   105,   106,   107,   108,   109,   110,   111,   198,
     111,   111,   296,   111,   431,     6,   175,   116,    71,    31,
     111,   111,   111,   182,   111,   184,    79,   111,   111,   111,
     111,    52,   111,    31,   111,   128,   129,   130,   131,   198,
     133,    45,    46,    47,    48,    49,    50,   111,    52,    31,
      96,    55,    56,    57,   115,    71,   215,   150,   151,   115,
      71,   154,   667,    79,   157,   115,   685,   113,    79,   115,
     244,   686,   687,   688,   689,   690,   691,   692,   693,   694,
     695,   696,   697,   698,   699,   700,   701,    71,   109,   110,
     183,   115,   385,    94,    95,    79,   255,   111,   112,   116,
     104,   105,   106,   107,   108,   109,   110,   111,   510,    94,
      95,   111,   335,   206,    52,    94,    95,    55,   211,   212,
     537,   740,   727,   216,    25,   112,   410,   543,   544,   545,
     546,   111,    33,    34,   550,   111,   112,   539,   111,   313,
     314,   315,    31,   758,   304,    31,   304,   564,   111,   313,
     314,   315,    29,   246,    94,    95,   313,   314,   315,   313,
     314,   315,   111,   112,   111,   449,   111,   584,   106,   107,
     108,   109,   110,   314,   315,   335,   336,    78,   111,   112,
      52,   111,   124,   125,   126,   127,   279,   280,   281,   282,
     283,   284,   285,   286,   287,   288,   289,   290,   291,   292,
     293,   294,   295,   111,   111,    52,   148,   149,    55,   111,
     152,   170,   111,   155,   156,   111,   111,   634,   111,    58,
     379,    60,   181,    62,   111,    64,   111,   111,   321,   322,
     514,   112,   111,   192,   327,   107,   108,   109,   110,    96,
      15,   658,    45,    46,    47,    48,    49,    50,   341,    52,
     209,    15,    55,    56,    57,   125,   126,   127,    15,   106,
     107,   108,   109,   110,    96,   111,    52,   360,    29,   362,
      18,   364,    92,   366,   111,   111,   111,   561,   148,   149,
     373,   374,   375,   376,   111,   378,   379,   111,   111,   382,
     111,    47,   114,   453,   111,   114,   456,   714,   114,   258,
     111,   104,   105,   106,   107,   108,   109,   110,    91,   112,
     111,   471,    92,   272,   111,     9,   114,   476,   477,    31,
     413,   107,   108,   109,   110,   114,    73,    90,   488,   111,
     111,    37,    91,   493,   111,   111,     9,   497,    73,   432,
     433,   434,   435,   436,   437,   438,   439,   440,   441,   442,
     443,   444,   445,   446,   447,   448,   114,   103,    73,   643,
     114,    91,   111,    31,   114,    91,   111,   111,   111,    37,
     456,   111,   111,   111,    91,   468,   469,    45,    46,    47,
      48,    49,    50,    91,    52,   471,    91,    55,    56,    57,
     111,    91,   111,   111,    73,   111,   481,   475,   340,    34,
     187,   493,   488,   589,   406,   655,   472,   379,    -1,    -1,
      -1,   497,    -1,    -1,   507,    -1,    -1,   359,   511,   361,
     704,   363,    -1,   365,   613,   585,   385,    -1,    -1,   589,
      -1,   591,   592,   591,    -1,    -1,   104,   105,   106,   107,
     108,   109,   110,     1,    -1,   605,    -1,   540,    -1,   542,
      -1,    -1,    -1,    -1,   613,    -1,    -1,    -1,    -1,   619,
      -1,    -1,    -1,   405,   406,   407,   408,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    45,    46,    47,
      48,    49,    50,    -1,    52,    -1,    -1,    55,    56,    57,
      -1,    45,    46,   663,    48,   663,   592,   667,    52,    -1,
      -1,    55,    56,    57,   674,    -1,    -1,    -1,    -1,   605,
      -1,    -1,    -1,    -1,    -1,    -1,   685,    -1,    -1,    -1,
     472,    -1,    -1,   619,   627,    -1,    -1,    -1,    -1,   498,
     499,   500,   501,    -1,    -1,   705,   104,   105,   106,   107,
     108,   109,   110,   111,    -1,    -1,   498,   499,   500,   501,
     104,   105,   106,   107,   108,   109,   110,   727,    -1,    -1,
      -1,   731,    -1,   515,   516,   517,    -1,    -1,   738,    -1,
      -1,   740,    -1,   676,    -1,    -1,   528,    -1,   674,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   761,    -1,    -1,    -1,   547,    -1,   549,    31,     1,
      -1,   553,   554,    -1,   774,    -1,   776,    -1,    -1,   705,
      -1,   781,    45,    46,    47,    48,    49,    50,    -1,    52,
     790,   791,    55,    56,    57,    -1,    -1,   797,    -1,    -1,
     733,    -1,    -1,    -1,    -1,   731,    -1,    -1,    -1,    -1,
      -1,    -1,   738,    45,    46,    47,    48,    49,    50,    -1,
      52,    -1,    -1,    55,    56,    57,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   761,    -1,    -1,    -1,    -1,
      -1,   104,   105,   106,   107,   108,   109,   110,   774,    -1,
     776,    -1,    -1,    -1,    -1,   781,   638,   639,   640,   641,
      -1,    -1,    -1,    -1,   790,   791,    -1,   649,   650,   651,
     652,   797,   104,   105,   106,   107,   108,   109,   110,   111,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   686,   687,   688,
     689,   690,   691,   692,   693,   694,   695,   696,   697,   698,
     699,   700,   701,    -1,   686,   687,   688,   689,   690,   691,
     692,   693,   694,   695,   696,   697,   698,   699,   700,   701,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     722,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   758,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   758,    -1,    -1,    -1,
      -1,    -1,     1,    -1,   766,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    -1,
      39,    40,    41,    42,    43,    44,    -1,    -1,    -1,    -1,
      -1,    -1,    51,    -1,    53,    54,    -1,    -1,    -1,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    -1,    75,    76,    77,    78,
      79,    -1,    -1,    82,    83,    84,    85,    86,    87,    88,
      89,    -1,    -1,    -1,    93,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   107,   108,
      -1,    -1,   111,    -1,   113,    -1,    -1,    -1,   117,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    -1,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
      55,    56,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    -1,
      75,    76,    77,    78,    79,    -1,    -1,    82,    83,    84,
      85,    86,    87,    88,    89,    -1,    -1,    -1,    93,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   104,
     105,   106,   107,   108,   109,   110,    -1,   112,   113,    -1,
      -1,    -1,   117,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,    54,    55,    56,    57,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    82,    83,    84,    85,    86,    87,    88,    89,    -1,
      -1,    -1,    93,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   104,   105,   106,   107,   108,   109,   110,
      -1,   112,   113,    -1,    -1,    -1,   117,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    -1,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    53,    54,    55,    56,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    -1,    75,    76,
      77,    78,    79,    -1,    -1,    82,    83,    84,    85,    86,
      87,    88,    89,    -1,    -1,    -1,    93,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   104,   105,   106,
     107,   108,   109,   110,    -1,   112,   113,    -1,    -1,    -1,
     117,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    -1,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      53,    54,    55,    56,    57,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    -1,    75,    76,    77,    78,    79,    -1,    -1,    82,
      83,    84,    85,    86,    87,    88,    89,    -1,    -1,    -1,
      93,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   104,   105,   106,   107,   108,   109,   110,    -1,   112,
     113,    -1,    -1,    -1,   117,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    -1,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,    54,    55,    56,    57,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    -1,    75,    76,    77,    78,
      79,    -1,    -1,    82,    83,    84,    85,    86,    87,    88,
      89,    -1,    -1,    -1,    93,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   104,   105,   106,   107,   108,
     109,   110,    -1,    -1,   113,    -1,    -1,    -1,   117,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    -1,    39,    40,    41,    42,    43,    44,
      -1,    -1,    47,    -1,    -1,    -1,    51,    -1,    53,    54,
      -1,    -1,    -1,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    -1,
      75,    76,    77,    78,    79,    -1,    -1,    82,    83,    84,
      85,    86,    87,    88,    89,    -1,    -1,    -1,    93,    94,
      95,    96,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   107,   108,    -1,    -1,    -1,    -1,   113,    -1,
      -1,    -1,   117,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,
      51,    -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    75,    76,    77,    78,    79,    80,
      81,    82,    83,    84,    85,    86,    87,    88,    89,    -1,
      -1,    -1,    93,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   107,   108,    -1,    -1,
      -1,    -1,   113,    -1,    -1,    -1,   117,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    -1,    39,    40,    41,    42,    43,    44,    -1,    -1,
      -1,    -1,    -1,    -1,    51,    -1,    53,    54,    -1,    -1,
      -1,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    -1,    75,    76,
      77,    78,    79,    -1,    -1,    82,    83,    84,    85,    86,
      87,    88,    89,    -1,    -1,    -1,    93,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     107,   108,    -1,    -1,    -1,    -1,   113,    -1,   115,    -1,
     117,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    -1,    39,    40,    41,    42,
      43,    44,    -1,    -1,    -1,    -1,    -1,    -1,    51,    -1,
      53,    54,    -1,    -1,    -1,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    -1,    75,    76,    77,    78,    79,    -1,    -1,    82,
      83,    84,    85,    86,    87,    88,    89,    -1,    -1,    -1,
      93,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   107,   108,    -1,    -1,    -1,    -1,
     113,   114,    -1,    -1,   117,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    -1,
      39,    40,    41,    42,    43,    44,    -1,    -1,    -1,    -1,
      -1,    -1,    51,    -1,    53,    54,    -1,    -1,    -1,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    -1,    75,    76,    77,    78,
      79,    -1,    -1,    82,    83,    84,    85,    86,    87,    88,
      89,    -1,    -1,    -1,    93,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   107,   108,
      -1,    -1,    -1,    -1,   113,   114,    -1,    -1,   117,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    -1,    39,    40,    41,    42,    43,    44,
      -1,    -1,    -1,    -1,    -1,    -1,    51,    -1,    53,    54,
      -1,    -1,    -1,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    -1,
      75,    76,    77,    78,    79,    -1,    -1,    82,    83,    84,
      85,    86,    87,    88,    89,    -1,    -1,    -1,    93,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   107,   108,    -1,    -1,    -1,    -1,   113,   114,
      -1,    -1,   117,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,
      51,    -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    82,    83,    84,    85,    86,    87,    88,    89,    -1,
      -1,    -1,    93,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   107,   108,    -1,    -1,
      -1,    -1,   113,   114,    -1,    -1,   117,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    -1,    39,    40,    41,    42,    43,    44,    -1,    -1,
      -1,    -1,    -1,    -1,    51,    -1,    53,    54,    -1,    -1,
      -1,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    -1,    75,    76,
      77,    78,    79,    -1,    -1,    82,    83,    84,    85,    86,
      87,    88,    89,    -1,    -1,    -1,    93,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     107,   108,    -1,    -1,    -1,    -1,   113,   114,    -1,    -1,
     117,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    -1,    39,    40,    41,    42,
      43,    44,    -1,    -1,    -1,    -1,    -1,    -1,    51,    -1,
      53,    54,    -1,    -1,    -1,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    -1,    75,    76,    77,    78,    79,    -1,    -1,    82,
      83,    84,    85,    86,    87,    88,    89,    -1,    -1,    -1,
      93,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   107,   108,    -1,    -1,    -1,    -1,
     113,   114,    -1,    -1,   117,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    -1,
      39,    40,    41,    42,    43,    44,    -1,    -1,    -1,    -1,
      -1,    -1,    51,    -1,    53,    54,    -1,    -1,    -1,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    -1,    75,    76,    77,    78,
      79,    -1,    -1,    82,    83,    84,    85,    86,    87,    88,
      89,    -1,    -1,    -1,    93,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   107,   108,
      -1,    -1,    -1,    -1,   113,    -1,    -1,    -1,   117,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    -1,    39,    40,    41,    42,    43,    44,
      -1,    -1,    -1,    -1,    -1,    -1,    51,    -1,    53,    54,
      -1,    -1,    -1,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    -1,
      75,    76,    77,    78,    79,    -1,    -1,    82,    83,    84,
      85,    86,    87,    88,    89,    -1,    -1,    -1,    93,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   107,   108,    -1,    -1,    -1,    -1,   113,    -1,
      -1,    -1,   117,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,
      51,    -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    82,    83,    84,    85,    86,    87,    88,    89,    -1,
      -1,    -1,    93,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   107,   108,    -1,    -1,
      -1,    -1,   113,    -1,    -1,    -1,   117,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    -1,    39,    40,    41,    42,    43,    44,    -1,    -1,
      -1,    -1,    -1,    -1,    51,    -1,    53,    54,    -1,    -1,
      -1,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    -1,    75,    76,
      77,    78,    79,    -1,    -1,    82,    83,    84,    85,    86,
      87,    88,    89,    -1,    -1,    -1,    93,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     107,   108,    -1,    -1,    -1,    -1,   113,    -1,    -1,    -1,
     117,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    -1,    39,    40,    41,    42,
      43,    44,    -1,    -1,    -1,    -1,    -1,    -1,    51,    -1,
      53,    54,    -1,    -1,    -1,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    -1,    75,    76,    77,    78,    79,    -1,    -1,    82,
      83,    84,    85,    86,    87,    88,    89,    -1,    -1,    -1,
      93,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   107,   108,    -1,    -1,    -1,    -1,
     113,    -1,    -1,    -1,   117,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    -1,
      39,    40,    41,    42,    43,    44,    -1,    -1,    -1,    -1,
      -1,    -1,    51,    -1,    53,    54,    -1,    -1,    -1,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    -1,    75,    76,    77,    78,
      79,    -1,    -1,    82,    83,    84,    85,    86,    87,    88,
      89,    -1,    -1,    -1,    93,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   107,   108,
      -1,    -1,    -1,    -1,   113,    -1,    -1,    -1,   117,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    -1,    39,    40,    41,    42,    43,    44,
      -1,    -1,    -1,    -1,    -1,    -1,    51,    -1,    53,    54,
      -1,    -1,    -1,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    -1,
      75,    76,    77,    78,    79,    -1,    -1,    82,    83,    84,
      85,    86,    87,    88,    89,    -1,    -1,    -1,    93,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   107,   108,    -1,    -1,    -1,    -1,   113,    -1,
      -1,    -1,   117,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,
      51,    -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    82,    83,    84,    85,    86,    87,    88,    89,    -1,
      -1,    -1,    93,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   107,   108,    -1,    -1,
      -1,    -1,   113,    -1,    -1,    -1,   117,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    -1,    39,    40,    41,    42,    43,    44,    -1,    -1,
      -1,    -1,    -1,    -1,    51,    -1,    53,    54,    -1,     1,
      -1,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    -1,    75,    76,
      77,    78,    79,    -1,    -1,    82,    83,    84,    85,    86,
      87,    88,    89,    -1,    -1,    -1,    93,    -1,    -1,    -1,
      -1,    -1,    -1,    45,    46,    47,    48,    49,    50,    -1,
      52,    -1,    -1,    55,    56,    57,   113,    -1,    -1,    -1,
     117,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    -1,    39,    40,    41,    42,
      43,    44,   104,   105,   106,   107,   108,   109,   110,   111,
      53,    54,    -1,     1,    -1,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    -1,    75,    76,    77,    78,    79,    -1,    -1,    82,
      83,    84,    85,    86,    87,    88,    89,    -1,    -1,    -1,
      93,    -1,    -1,    -1,    -1,    -1,    -1,    45,    46,    47,
      48,    49,    50,    -1,    52,    -1,    -1,    55,    56,    57,
     113,    -1,    -1,    -1,   117,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    -1,
      39,    40,    41,    42,    43,    44,   104,   105,   106,   107,
     108,   109,   110,   111,    53,    54,    -1,    -1,    -1,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    -1,    75,    76,    77,    78,
      79,    31,    -1,    82,    83,    84,    85,    86,    87,    88,
      89,    -1,    -1,    -1,    93,    45,    46,    47,    48,    49,
      50,    -1,    52,    -1,    -1,    55,    56,    57,    -1,    -1,
       1,    -1,    -1,    -1,   113,     6,    -1,    -1,   117,    10,
      11,    12,    13,    14,    15,    16,    17,    -1,    19,    20,
      21,    22,    23,    24,    25,    26,    -1,    28,    29,    30,
      31,    32,    33,    34,    35,    -1,    37,    38,    39,    40,
      -1,    42,    43,    44,   104,   105,   106,   107,   108,   109,
     110,    -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,     1,    75,    76,    77,    78,    79,    -1,
      -1,    82,    83,    84,    85,    86,    87,    -1,    -1,    90,
      -1,    -1,    93,    -1,    -1,    -1,    -1,    98,    99,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     111,    -1,   113,    -1,    -1,    -1,    -1,    45,    46,    47,
      48,    49,    50,    -1,    52,    -1,    -1,    55,    56,    57,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,     6,    -1,    -1,
      -1,    10,    11,    12,    13,    14,    15,    16,    17,    -1,
      19,    20,    21,    22,    23,    24,    25,    26,    -1,    28,
      29,    30,    31,    32,    33,    34,    35,    -1,    37,    38,
      39,    40,    -1,    42,    43,    44,   104,   105,   106,   107,
     108,   109,   110,   111,    53,    54,    -1,    -1,    -1,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    -1,    75,    76,    77,    78,
      79,    -1,    -1,    82,    83,    84,    85,    86,    87,    -1,
      -1,    90,    -1,    -1,    93,    45,    46,    47,    48,    98,
      99,    -1,    52,    -1,    -1,    55,    56,    57,    -1,    -1,
      -1,    -1,   111,    -1,   113,     6,   115,    -1,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    -1,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    -1,    37,    38,    39,    40,
      41,    42,    43,    44,   104,   105,   106,   107,   108,   109,
     110,    -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    82,    83,    84,    85,    86,    87,    88,    -1,    90,
      -1,    -1,    93,    -1,    -1,    -1,    -1,    98,    99,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,     6,
     111,    -1,   113,    10,    11,    12,    13,    14,    15,    16,
      17,    -1,    19,    20,    21,    22,    23,    24,    25,    26,
      -1,    28,    29,    30,    31,    32,    33,    34,    35,    -1,
      37,    38,    39,    40,    -1,    42,    43,    44,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    53,    54,    -1,    -1,
      -1,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    -1,    75,    76,
      77,    78,    79,    -1,    -1,    82,    83,    84,    85,    86,
      87,    -1,    -1,    90,    -1,    -1,    93,    -1,    -1,    -1,
      -1,    98,    99,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,     6,   111,    -1,   113,    10,    11,    12,
      13,    14,    15,    16,    17,    -1,    19,    20,    21,    22,
      23,    24,    25,    26,    -1,    28,    29,    30,    31,    32,
      33,    34,    35,    -1,    37,    38,    39,    40,    -1,    42,
      43,    44,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      53,    54,    -1,    -1,    -1,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    -1,    75,    76,    77,    78,    79,    -1,    -1,    82,
      83,    84,    85,    86,    87,    -1,    -1,    90,    -1,    -1,
      93,    -1,    -1,    -1,    -1,    98,    99,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,     6,   111,    -1,
     113,    10,    11,    12,    13,    14,    15,    16,    17,    -1,
      19,    20,    21,    22,    23,    24,    25,    26,    -1,    28,
      29,    30,    31,    32,    33,    34,    35,    -1,    37,    38,
      39,    40,    -1,    42,    43,    44,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    53,    54,    -1,    -1,    -1,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    -1,    75,    76,    77,    78,
      79,    -1,    -1,    82,    83,    84,    85,    86,    87,    -1,
      -1,    90,    -1,    -1,    93,    -1,    -1,    -1,    -1,    98,
      99,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,     6,   111,    -1,   113,    10,    11,    12,    13,    14,
      15,    16,    17,    -1,    19,    20,    21,    22,    23,    24,
      25,    26,    -1,    28,    29,    30,    31,    32,    33,    34,
      35,    -1,    37,    38,    39,    40,    -1,    42,    43,    44,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    53,    54,
      -1,    -1,    -1,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    -1,
      75,    76,    77,    78,    79,    -1,    -1,    82,    83,    84,
      85,    86,    87,    -1,    -1,    -1,    -1,    -1,    93,    -1,
      -1,    -1,    -1,    98,    99,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,     6,   111,    -1,   113,    10,
      11,    12,    13,    14,    15,    16,    17,    -1,    19,    20,
      21,    22,    23,    -1,    25,    26,    -1,    28,    29,    30,
      31,    32,    33,    34,    35,    -1,    37,    -1,    39,    40,
      -1,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    82,    83,    84,    85,    17,    87,    -1,    -1,    -1,
      -1,    -1,    93,    -1,    -1,    -1,    -1,    98,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    37,    -1,    -1,    -1,    -1,
      -1,    -1,   113,    45,    46,    47,    48,    49,    50,    -1,
      52,    -1,    -1,    55,    56,    57,    -1,    -1,    -1,    -1,
      -1,    -1,     6,    -1,    -1,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,    19,    20,    21,    22,    23,
      24,    25,    26,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    36,    37,    -1,    39,    40,    41,    42,    43,
      44,    -1,   104,   105,   106,   107,   108,   109,   110,    53,
      54,    -1,    -1,    -1,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      -1,    75,    76,    77,    78,    79,    -1,    -1,    82,    83,
      84,    85,    86,    87,    88,    89,    -1,     6,    -1,    93,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    -1,
      39,    40,    41,    42,    43,    44,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    53,    54,    -1,    -1,    -1,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    -1,    75,    76,    77,    78,
      79,    -1,    -1,    82,    83,    84,    85,    86,    87,    88,
      89,    -1,     6,    -1,    93,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,    19,    20,    21,    22,    23,
      24,    25,    26,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    36,    37,    -1,    39,    40,    41,    42,    43,
      44,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    53,
      54,    -1,    -1,    -1,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      -1,    75,    76,    77,    78,    79,    -1,    -1,    82,    83,
      84,    85,    86,    87,    88,    89,    31,    -1,    -1,    93,
      -1,    -1,    37,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      45,    46,    47,    48,    49,    50,    -1,    52,    31,    -1,
      55,    56,    57,    -1,    37,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    45,    46,    47,    48,    49,    50,    -1,    52,
      31,    -1,    55,    56,    57,    -1,    37,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    45,    46,    47,    48,    49,    50,
      -1,    52,    31,    -1,    55,    56,    57,    -1,    -1,   104,
     105,   106,   107,   108,   109,   110,    45,    46,    47,    48,
      49,    50,    -1,    52,    31,    -1,    55,    56,    57,    -1,
      -1,   104,   105,   106,   107,   108,   109,   110,    45,    46,
      47,    48,    49,    50,    -1,    52,    31,    -1,    55,    56,
      57,    -1,    -1,   104,   105,   106,   107,   108,   109,   110,
      45,    46,    -1,    48,    49,    50,    -1,    52,    -1,    -1,
      55,    56,    57,    36,    -1,   104,   105,   106,   107,   108,
     109,   110,    45,    46,    47,    48,    49,    50,    -1,    52,
      -1,    -1,    55,    56,    57,    -1,    -1,   104,   105,   106,
     107,   108,   109,   110,    45,    46,    47,    48,    49,    50,
      -1,    52,    -1,    -1,    55,    56,    57,    -1,    -1,   104,
     105,   106,   107,   108,   109,   110,    45,    46,    47,    48,
      49,    50,    -1,    52,    -1,    -1,    55,    56,    57,    -1,
      -1,   104,   105,   106,   107,   108,   109,   110,    45,    46,
      47,    48,    49,    50,    -1,    52,    97,    -1,    55,    56,
      57,    -1,    -1,   104,   105,   106,   107,   108,   109,   110,
      -1,    -1,    -1,    -1,    -1,   116,    -1,    -1,    97,    -1,
      -1,    -1,    -1,    -1,    -1,   104,   105,   106,   107,   108,
     109,   110,    -1,    -1,    -1,    -1,    -1,   116,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   104,   105,   106,
     107,   108,   109,   110,    -1,    -1,    -1,    -1,    -1,   116,
      45,    46,    47,    48,    49,    50,    -1,    52,    -1,    -1,
      55,    56,    57,    45,    46,    47,    48,    49,    50,    -1,
      52,    -1,    -1,    55,    56,    57,    45,    46,    47,    48,
      49,    50,    -1,    52,    -1,    -1,    55,    56,    57,    45,
      46,    47,    48,    49,    50,    -1,    52,    -1,    -1,    55,
      56,    57,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   104,
     105,   106,   107,   108,   109,   110,    -1,    -1,    -1,    -1,
      -1,   116,   104,   105,   106,   107,   108,   109,   110,    -1,
     112,    -1,   114,    -1,    -1,   104,   105,   106,   107,   108,
     109,   110,    -1,   112,    -1,   114,    -1,    -1,   104,   105,
     106,   107,   108,   109,   110,    -1,    -1,    -1,   114,    45,
      46,    47,    48,    49,    50,    -1,    52,    -1,    -1,    55,
      56,    57,    45,    46,    47,    48,    49,    50,    -1,    52,
      -1,    -1,    55,    56,    57,    45,    46,    47,    48,    49,
      50,    -1,    52,    -1,    -1,    55,    56,    57,    45,    46,
      47,    48,    49,    50,    -1,    52,    -1,    -1,    55,    56,
      57,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   104,   105,
     106,   107,   108,   109,   110,    -1,    -1,    -1,   114,    -1,
      -1,   104,   105,   106,   107,   108,   109,   110,    -1,   112,
      -1,    -1,    -1,    -1,   104,   105,   106,   107,   108,   109,
     110,    -1,   112,    -1,    -1,    -1,    -1,   104,   105,   106,
     107,   108,   109,   110,   111,    45,    46,    47,    48,    49,
      50,    -1,    52,    -1,    -1,    55,    56,    57,    45,    46,
      47,    48,    49,    50,    -1,    52,    -1,    -1,    55,    56,
      57,    45,    46,    47,    48,    49,    50,    -1,    52,    -1,
      -1,    55,    56,    57,    45,    46,    47,    48,    49,    50,
      -1,    52,    -1,    -1,    55,    56,    57,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   104,   105,   106,   107,   108,   109,
     110,   111,    -1,    -1,    -1,    -1,    -1,   104,   105,   106,
     107,   108,   109,   110,   111,    -1,    -1,    -1,    -1,    -1,
     104,   105,   106,   107,   108,   109,   110,   111,    -1,    -1,
      -1,    -1,    -1,   104,   105,   106,   107,   108,   109,   110,
     111,    45,    46,    47,    48,    49,    50,    -1,    52,    -1,
      -1,    55,    56,    57,    45,    46,    47,    48,    49,    50,
      -1,    52,    -1,    -1,    55,    56,    57,    45,    46,    47,
      48,    49,    50,    -1,    52,    -1,    -1,    55,    56,    57,
      45,    46,    47,    48,    49,    50,    -1,    52,    -1,    -1,
      55,    56,    57,    84,    85,    -1,    -1,    -1,    -1,    -1,
     104,   105,   106,   107,   108,   109,   110,   111,    -1,    -1,
      -1,    -1,    -1,   104,   105,   106,   107,   108,   109,   110,
      -1,    -1,   100,    -1,    -1,    -1,   104,   105,   106,   107,
     108,   109,   110,    -1,    -1,    -1,    -1,    -1,    -1,   104,
     105,   106,   107,   108,   109,   110,    45,    46,    47,    48,
      49,    50,    -1,    52,    -1,    -1,    55,    56,    57,    45,
      46,    -1,    48,    49,    50,    -1,    52,    -1,    -1,    55,
      56,    57,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   104,   105,   106,   107,   108,
     109,   110,    -1,    -1,    -1,    -1,    -1,    -1,   104,   105,
     106,   107,   108,   109,   110
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_uint8 yystos[] =
{
       0,     6,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    19,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    37,    38,
      39,    40,    41,    42,    43,    44,    53,    54,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    75,    76,    77,    78,    79,    82,
      83,    84,    85,    86,    87,    88,    90,    93,    98,    99,
     111,   113,   119,   120,   121,   122,   123,   128,   130,   134,
     135,   136,   137,   141,   143,   144,   145,   147,   150,   151,
     152,   164,   165,     9,    16,    18,    19,    21,    22,    23,
      24,    27,    28,    30,    33,    34,    35,    36,    41,    42,
      43,    44,    86,    87,    88,    89,    93,   129,   130,   131,
       4,     5,     7,     8,    10,    11,    14,    15,    58,    60,
      62,    64,    78,   113,   117,   131,   160,   161,   162,   166,
     169,   181,     1,    34,   111,   131,   132,   133,    12,    13,
      20,    29,    51,    78,    83,   107,   108,   113,   138,   140,
     159,   160,   162,   169,   171,   173,   176,   177,   184,   185,
     186,   189,   162,   169,   186,   131,     1,   111,   186,    34,
     138,   186,    39,    40,    78,   162,   166,   168,   179,   111,
     131,   138,   186,   138,   140,   132,   186,   132,   131,   111,
     136,   131,   186,   186,     0,   121,    47,    96,   138,   186,
      94,    95,    47,   111,   111,   112,   113,   172,   185,   172,
     185,   172,   185,   172,   185,   186,   186,   186,   186,    72,
     131,   186,     4,     5,     7,     8,   115,   131,   182,   183,
     186,   190,   191,    96,   113,    94,    95,   111,     1,   111,
     111,     1,   111,     1,   111,   112,   172,   172,   186,   186,
     185,    66,    67,    68,    69,    70,    77,   131,   186,   185,
     185,   114,   166,   186,     1,   111,     1,   111,    31,    45,
      46,    47,    48,    49,    50,    52,    55,    56,    57,   104,
     105,   106,   107,   108,   109,   110,   112,   139,   159,   187,
     189,   111,     1,   111,    36,   132,   111,     1,   111,     1,
     111,     1,   111,    26,    53,    54,   131,   186,   131,    37,
      47,   142,   142,     1,   111,     1,   111,    39,     1,   111,
       1,   111,     1,   111,     1,    37,   111,     1,   111,   132,
      31,    47,   100,   114,   186,   114,   163,   191,     1,   111,
       6,   186,   186,   131,   114,   186,    31,    31,    31,    31,
      37,    31,    37,    31,    37,    31,    37,    58,    60,    62,
      64,   170,   114,   115,   115,   115,   115,   116,   115,   112,
     116,   116,   112,   163,   114,   166,   191,     6,   186,   111,
     111,   111,   131,    31,   187,    71,    79,    71,    79,    71,
      79,    71,    79,    71,    79,    31,    31,    84,    85,   187,
     112,   111,   111,    29,   186,   186,   186,   186,   186,   186,
     186,   186,   186,   186,   186,   186,   186,   186,   186,   186,
     186,   191,    45,    46,    47,    48,    49,    50,    52,    55,
      56,    57,   104,   105,   106,   107,   108,   109,   110,   112,
     139,   111,     1,   111,   134,     1,   111,   111,   111,   111,
     162,   166,   167,   169,   162,   167,   162,   167,    25,    47,
       1,   111,    31,   186,   186,   111,     9,    89,   111,   124,
     125,   126,   127,   111,   186,   111,   111,   111,   111,   136,
     111,   134,   153,   154,   155,   111,     1,   111,    73,    75,
      82,    83,   180,   185,   186,   111,   111,   112,   139,   111,
      96,    97,   116,   111,   112,    15,    15,    15,   185,   186,
     185,   186,   185,   186,   185,   186,    25,    31,   178,   186,
     186,   186,   186,   186,   183,   186,   186,   187,   139,    96,
      97,   116,    29,    59,    61,    63,    65,    73,    74,    75,
      76,    80,    81,    82,    83,   174,   175,   185,   174,   185,
     185,   112,   139,   114,   191,   186,   139,   186,   186,   186,
     186,   186,   186,   186,   186,   186,   186,   186,   186,   186,
     186,   186,   186,   186,   191,   111,   111,   135,   156,   157,
     158,    18,   111,   153,   111,     1,   111,   111,     1,   111,
     111,     1,   111,   186,   186,   111,   153,   180,   111,     1,
     111,   125,   129,   131,   127,   111,   153,    92,   155,   111,
     153,   185,   188,   189,   188,   188,   188,    47,   111,   148,
     114,   163,   186,   114,   191,   185,   185,   185,    31,    31,
      31,    31,   185,   112,   139,   114,   163,   186,   186,   178,
     178,   178,   178,   185,   185,   178,   185,   185,   191,   114,
     139,   139,   156,    18,    90,   146,   158,   111,   134,   153,
     111,   111,   111,     1,   111,    17,    37,   153,    91,   111,
     111,   132,    92,   111,   153,     9,    45,    46,    48,    49,
      50,    52,    55,    56,    57,   104,   105,   106,   107,   108,
     109,   110,    31,   186,   101,   102,   111,   149,   116,   139,
     185,   185,   185,   185,   191,   114,   116,   185,   185,   185,
     185,    31,    73,   175,   139,   114,   146,   111,   134,   111,
     156,   111,   153,    37,   186,    91,   111,     1,   111,   111,
       9,   129,   188,   188,   188,   188,   188,   188,   188,   188,
     188,   188,   188,   188,   188,   188,   188,   188,    73,   111,
     191,   115,   153,   103,   114,   139,    73,   114,   156,   146,
     153,    91,   186,     1,   111,   111,   111,   153,   129,   111,
     188,   115,   153,   111,   114,   185,   146,    91,   111,     1,
     111,   111,   153,   153,   111,   153,   111,   111,   153,   153,
      91,   153,    91,    91,   111,    91,   111,   111,   111
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_uint8 yyr1[] =
{
       0,   118,   119,   120,   120,   121,   121,   121,   121,   121,
     121,   122,   122,   123,   123,   124,   124,   125,   125,   126,
     126,   127,   127,   127,   128,   128,   128,   128,   129,   129,
     129,   130,   130,   130,   130,   130,   130,   130,   130,   130,
     130,   130,   130,   130,   130,   130,   130,   130,   130,   130,
     130,   130,   130,   130,   130,   130,   130,   130,   130,   130,
     130,   130,   130,   130,   130,   130,   130,   130,   130,   130,
     130,   130,   130,   130,   130,   130,   130,   130,   130,   130,
     131,   131,   131,   131,   131,   131,   131,   131,   131,   131,
     131,   131,   131,   131,   131,   131,   131,   131,   131,   131,
     132,   132,   132,   133,   133,   134,   134,   135,   135,   135,
     135,   135,   135,   135,   136,   136,   136,   137,   137,   137,
     137,   137,   137,   137,   137,   137,   137,   137,   137,   137,
     137,   137,   137,   137,   137,   137,   137,   137,   137,   137,
     137,   137,   137,   137,   137,   137,   137,   137,   137,   137,
     138,   138,   138,   138,   138,   138,   138,   138,   138,   138,
     139,   139,   140,   140,   140,   140,   140,   141,   141,   141,
     141,   141,   141,   141,   141,   141,   141,   141,   141,   141,
     141,   141,   141,   142,   142,   143,   143,   143,   143,   143,
     143,   144,   144,   144,   145,   145,   145,   145,   146,   146,
     147,   148,   148,   148,   149,   149,   149,   150,   150,   150,
     150,   150,   150,   150,   150,   151,   151,   151,   152,   153,
     153,   154,   154,   155,   155,   156,   156,   157,   157,   158,
     158,   159,   159,   159,   159,   159,   159,   160,   160,   160,
     160,   160,   160,   160,   160,   160,   160,   160,   160,   160,
     161,   161,   162,   162,   162,   162,   163,   163,   164,   164,
     164,   164,   164,   165,   165,   165,   165,   166,   167,   167,
     168,   168,   169,   169,   169,   169,   169,   169,   169,   169,
     169,   169,   169,   169,   169,   169,   169,   169,   170,   170,
     170,   170,   171,   171,   172,   172,   172,   172,   173,   173,
     173,   173,   174,   174,   174,   174,   174,   175,   176,   176,
     176,   176,   176,   176,   176,   176,   176,   176,   177,   177,
     177,   177,   177,   177,   177,   177,   178,   178,   179,   179,
     180,   180,   180,   180,   180,   181,   181,   181,   182,   182,
     182,   183,   183,   183,   183,   183,   184,   184,   185,   185,
     186,   186,   186,   186,   186,   186,   186,   186,   186,   186,
     186,   186,   186,   186,   186,   186,   186,   186,   186,   187,
     187,   187,   187,   187,   187,   187,   187,   187,   187,   187,
     187,   187,   187,   187,   187,   187,   187,   187,   188,   188,
     188,   188,   188,   188,   188,   188,   188,   188,   188,   188,
     188,   188,   188,   188,   188,   188,   189,   189,   190,   190,
     191,   191
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     1,     1,     2,     1,     1,     1,     1,     1,
       3,     5,     6,     4,     5,     5,     6,     0,     1,     1,
       2,     1,     1,     3,     8,     9,     5,     6,     0,     1,
       3,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       0,     1,     2,     1,     3,     1,     2,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     3,     4,     3,
       4,     3,     4,     3,     4,     3,     4,     3,     4,     3,
       4,     5,     3,     4,     3,     4,     2,     3,     2,     3,
       3,     4,     3,     4,     3,     4,     2,     2,     3,     3,
       0,     2,     4,     3,     5,     2,     4,     6,     5,     7,
       0,     1,     2,     2,     5,     4,     3,     5,     6,     5,
       6,     5,     6,     5,     6,     4,     4,     5,     7,     5,
       5,     5,     5,     1,     1,     3,     4,     3,     4,     3,
       4,     4,     6,     7,     6,     8,     7,     9,     0,     2,
       8,     0,     2,     5,     0,     3,     2,     7,     8,    11,
      12,    12,    13,     9,    10,     4,     6,     7,     2,     0,
       1,     1,     2,     1,     1,     0,     1,     1,     2,     1,
       1,     1,     1,     2,     1,     1,     1,     1,     1,     1,
       1,     3,     5,     6,     8,     3,     3,     2,     1,     1,
       1,     1,     3,     5,     4,     6,     1,     3,     1,     3,
       2,     3,     1,     3,     5,     4,     6,     1,     1,     1,
       1,     1,     5,     2,     5,     2,     5,     2,     2,     4,
       6,     4,     6,     4,     6,     4,     6,     5,     1,     1,
       1,     1,     2,     2,     1,     2,     4,     6,     4,     4,
       1,     1,     1,     1,     5,     2,     2,     2,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     6,     6,
       6,     6,     6,     4,     4,     4,     1,     1,     2,     4,
       1,     2,     5,     2,     2,     3,     3,     3,     1,     3,
       3,     3,     3,     3,     3,     3,     2,     2,     1,     1,
       1,     1,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     1,
       1,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     1,     1,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     4,     4,     0,     1,
       1,     3
};


enum { YYENOMEM = -2 };

#define yyerrok         (yyerrstatus = 0)
#define yyclearin       (yychar = YYEMPTY)

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab
#define YYNOMEM         goto yyexhaustedlab


#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)                                    \
  do                                                              \
    if (yychar == YYEMPTY)                                        \
      {                                                           \
        yychar = (Token);                                         \
        yylval = (Value);                                         \
        YYPOPSTACK (yylen);                                       \
        yystate = *yyssp;                                         \
        goto yybackup;                                            \
      }                                                           \
    else                                                          \
      {                                                           \
        yyerror (YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Backward compatibility with an undocumented macro.
   Use YYerror or YYUNDEF. */
#define YYERRCODE YYUNDEF


/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)                        \
do {                                            \
  if (yydebug)                                  \
    YYFPRINTF Args;                             \
} while (0)




# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  if (!yyvaluep)
    return;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/*---------------------------.
| Print this symbol on YYO.  |
`---------------------------*/

static void
yy_symbol_print (FILE *yyo,
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  yy_symbol_value_print (yyo, yykind, yyvaluep);
  YYFPRINTF (yyo, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

static void
yy_stack_print (yy_state_t *yybottom, yy_state_t *yytop)
{
  YYFPRINTF (stderr, "Stack now");
  for (; yybottom <= yytop; yybottom++)
    {
      int yybot = *yybottom;
      YYFPRINTF (stderr, " %d", yybot);
    }
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)                            \
do {                                                            \
  if (yydebug)                                                  \
    yy_stack_print ((Bottom), (Top));                           \
} while (0)


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

static void
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp,
                 int yyrule)
{
  int yylno = yyrline[yyrule];
  int yynrhs = yyr2[yyrule];
  int yyi;
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %d):\n",
             yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      YYFPRINTF (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr,
                       YY_ACCESSING_SYMBOL (+yyssp[yyi + 1 - yynrhs]),
                       &yyvsp[(yyi + 1) - (yynrhs)]);
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, Rule); \
} while (0)

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args) ((void) 0)
# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif


/* Context of a parse error.  */
typedef struct
{
  yy_state_t *yyssp;
  yysymbol_kind_t yytoken;
} yypcontext_t;

/* Put in YYARG at most YYARGN of the expected tokens given the
   current YYCTX, and return the number of tokens stored in YYARG.  If
   YYARG is null, return the number of expected tokens (guaranteed to
   be less than YYNTOKENS).  Return YYENOMEM on memory exhaustion.
   Return 0 if there are more than YYARGN expected tokens, yet fill
   YYARG up to YYARGN. */
static int
yypcontext_expected_tokens (const yypcontext_t *yyctx,
                            yysymbol_kind_t yyarg[], int yyargn)
{
  /* Actual size of YYARG. */
  int yycount = 0;
  int yyn = yypact[+*yyctx->yyssp];
  if (!yypact_value_is_default (yyn))
    {
      /* Start YYX at -YYN if negative to avoid negative indexes in
         YYCHECK.  In other words, skip the first -YYN actions for
         this state because they are default actions.  */
      int yyxbegin = yyn < 0 ? -yyn : 0;
      /* Stay within bounds of both yycheck and yytname.  */
      int yychecklim = YYLAST - yyn + 1;
      int yyxend = yychecklim < YYNTOKENS ? yychecklim : YYNTOKENS;
      int yyx;
      for (yyx = yyxbegin; yyx < yyxend; ++yyx)
        if (yycheck[yyx + yyn] == yyx && yyx != YYSYMBOL_YYerror
            && !yytable_value_is_error (yytable[yyx + yyn]))
          {
            if (!yyarg)
              ++yycount;
            else if (yycount == yyargn)
              return 0;
            else
              yyarg[yycount++] = YY_CAST (yysymbol_kind_t, yyx);
          }
    }
  if (yyarg && yycount == 0 && 0 < yyargn)
    yyarg[0] = YYSYMBOL_YYEMPTY;
  return yycount;
}




/* The kind of the lookahead of this context.  */
static yysymbol_kind_t
yypcontext_token (const yypcontext_t *yyctx) YY_ATTRIBUTE_UNUSED;

static yysymbol_kind_t
yypcontext_token (const yypcontext_t *yyctx)
{
  return yyctx->yytoken;
}



/* User defined function to report a syntax error.  */
static int
yyreport_syntax_error (const yypcontext_t *yyctx);

/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

static void
yydestruct (const char *yymsg,
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep)
{
  YY_USE (yyvaluep);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  switch (yykind)
    {
    case YYSYMBOL_tVARID: /* tVARID  */
#line 342 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2823 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tSTRING: /* tSTRING  */
#line 342 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2829 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tSYMBOL: /* tSYMBOL  */
#line 342 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2835 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tENDCLAUSE: /* tENDCLAUSE  */
#line 342 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2841 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_script: /* script  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2847 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_scriptpart: /* scriptpart  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2853 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_macro: /* macro  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2859 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_factory: /* factory  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2865 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_method: /* method  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2871 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_methodlistline: /* methodlistline  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2877 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_handler: /* handler  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2883 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_CMDID: /* CMDID  */
#line 342 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2889 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_ID: /* ID  */
#line 342 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2895 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmt: /* stmt  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2901 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmt_insideif: /* stmt_insideif  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2907 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtoneliner: /* stmtoneliner  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2913 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_proc: /* proc  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2919 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_asgn: /* asgn  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2925 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_definevars: /* definevars  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2931 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_ifstmt: /* ifstmt  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2937 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_ifelsestmt: /* ifelsestmt  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2943 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_case: /* case  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2949 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_loop: /* loop  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2955 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tell: /* tell  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2961 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_when: /* when  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2967 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtlistline: /* stmtlistline  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2973 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtlistline_insideif: /* stmtlistline_insideif  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2979 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_simpleexpr_nounarymath: /* simpleexpr_nounarymath  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2985 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_primary: /* primary  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2991 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_dotbase: /* dotbase  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2997 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_dotted: /* dotted  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3003 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_cmdbase: /* cmdbase  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3009 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_cmddotted: /* cmddotted  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3015 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_var: /* var  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3021 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_varorchunk: /* varorchunk  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3027 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_varorthe: /* varorthe  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3033 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_chunk: /* chunk  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3039 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_object: /* object  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3045 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_the: /* the  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3051 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_theobj: /* theobj  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3057 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_menu: /* menu  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3063 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_thedatetime: /* thedatetime  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3069 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_thenumberof: /* thenumberof  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3075 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_writablethe: /* writablethe  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3081 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_writabletheobj: /* writabletheobj  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3087 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_list: /* list  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3093 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_proppair: /* proppair  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3099 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_unarymath: /* unarymath  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3105 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_simpleexpr: /* simpleexpr  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3111 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_expr: /* expr  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3117 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_expr_nounarymath: /* expr_nounarymath  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3123 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_expr_noeq: /* expr_noeq  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3129 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_sprite: /* sprite  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3135 "engines/director/lingo/lingo-gr.cpp"
        break;

      default:
        break;
    }
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/* Lookahead token kind.  */
int yychar;

/* The semantic value of the lookahead symbol.  */
YYSTYPE yylval;
/* Number of syntax errors so far.  */
int yynerrs;




/*----------.
| yyparse.  |
`----------*/

int
yyparse (void)
{
    yy_state_fast_t yystate = 0;
    /* Number of tokens to shift before error messages enabled.  */
    int yyerrstatus = 0;

    /* Refer to the stacks through separate pointers, to allow yyoverflow
       to reallocate them elsewhere.  */

    /* Their size.  */
    YYPTRDIFF_T yystacksize = YYINITDEPTH;

    /* The state stack: array, bottom, top.  */
    yy_state_t yyssa[YYINITDEPTH];
    yy_state_t *yyss = yyssa;
    yy_state_t *yyssp = yyss;

    /* The semantic value stack: array, bottom, top.  */
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs = yyvsa;
    YYSTYPE *yyvsp = yyvs;

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;



#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY; /* Cause a token to be read.  */

  goto yysetstate;


/*------------------------------------------------------------.
| yynewstate -- push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
yynewstate:
  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;


/*--------------------------------------------------------------------.
| yysetstate -- set current state (the top of the stack) to yystate.  |
`--------------------------------------------------------------------*/
yysetstate:
  YYDPRINTF ((stderr, "Entering state %d\n", yystate));
  YY_ASSERT (0 <= yystate && yystate < YYNSTATES);
  YY_IGNORE_USELESS_CAST_BEGIN
  *yyssp = YY_CAST (yy_state_t, yystate);
  YY_IGNORE_USELESS_CAST_END
  YY_STACK_PRINT (yyss, yyssp);

  if (yyss + yystacksize - 1 <= yyssp)
#if !defined yyoverflow && !defined YYSTACK_RELOCATE
    YYNOMEM;
#else
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYPTRDIFF_T yysize = yyssp - yyss + 1;

# if defined yyoverflow
      {
        /* Give user a chance to reallocate the stack.  Use copies of
           these so that the &'s don't force the real ones into
           memory.  */
        yy_state_t *yyss1 = yyss;
        YYSTYPE *yyvs1 = yyvs;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
      }
# else /* defined YYSTACK_RELOCATE */
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
        YYNOMEM;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
        yystacksize = YYMAXDEPTH;

      {
        yy_state_t *yyss1 = yyss;
        union yyalloc *yyptr =
          YY_CAST (union yyalloc *,
                   YYSTACK_ALLOC (YY_CAST (YYSIZE_T, YYSTACK_BYTES (yystacksize))));
        if (! yyptr)
          YYNOMEM;
        YYSTACK_RELOCATE (yyss_alloc, yyss);
        YYSTACK_RELOCATE (yyvs_alloc, yyvs);
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;

      YY_IGNORE_USELESS_CAST_BEGIN
      YYDPRINTF ((stderr, "Stack size increased to %ld\n",
                  YY_CAST (long, yystacksize)));
      YY_IGNORE_USELESS_CAST_END

      if (yyss + yystacksize - 1 <= yyssp)
        YYABORT;
    }
#endif /* !defined yyoverflow && !defined YYSTACK_RELOCATE */


  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;


/*-----------.
| yybackup.  |
`-----------*/
yybackup:
  /* Do appropriate processing given the current state.  Read a
     lookahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to lookahead token.  */
  yyn = yypact[yystate];
  if (yypact_value_is_default (yyn))
    goto yydefault;

  /* Not known => get a lookahead token if don't already have one.  */

  /* YYCHAR is either empty, or end-of-input, or a valid lookahead.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token\n"));
      yychar = yylex ();
    }

  if (yychar <= YYEOF)
    {
      yychar = YYEOF;
      yytoken = YYSYMBOL_YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else if (yychar == YYerror)
    {
      /* The scanner already issued an error message, process directly
         to error recovery.  But do not keep the error token as
         lookahead, it is too special and may lead us to an endless
         loop in error recovery. */
      yychar = YYUNDEF;
      yytoken = YYSYMBOL_YYerror;
      goto yyerrlab1;
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yytable_value_is_error (yyn))
        goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the lookahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);
  yystate = yyn;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  /* Discard the shifted token.  */
  yychar = YYEMPTY;
  goto yynewstate;


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     '$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];


  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 2: /* script: scriptpartlist  */
#line 349 "engines/director/lingo/lingo-gr.y"
                                                        { g_lingo->_compiler->_assemblyAST = Common::SharedPtr<Node>(new ScriptNode((yyvsp[0].nodelist))); (yyval.node) = nullptr; }
#line 3405 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 3: /* scriptpartlist: scriptpart  */
#line 351 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 3416 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 4: /* scriptpartlist: scriptpartlist scriptpart  */
#line 357 "engines/director/lingo/lingo-gr.y"
                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 3426 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 5: /* scriptpart: '\n'  */
#line 364 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = nullptr; }
#line 3432 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 10: /* scriptpart: tENDCLAUSE endargdef '\n'  */
#line 369 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = nullptr; delete (yyvsp[-2].s); }
#line 3438 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 11: /* macro: tMACRO ID idlist '\n' stmtlist  */
#line 398 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new HandlerNode((yyvsp[-3].s), (yyvsp[-2].idlist), (yyvsp[0].nodelist)); }
#line 3444 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 12: /* macro: tMACRO ID idlist error '\n' stmtlist  */
#line 399 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-4].s), (yyvsp[-3].idlist), (yyvsp[0].nodelist))); }
#line 3450 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 13: /* factory: tFACTORY ID '\n' methodlist  */
#line 404 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FactoryNode((yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 3456 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 14: /* factory: tFACTORY ID error '\n' methodlist  */
#line 405 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new FactoryNode((yyvsp[-3].s), (yyvsp[0].nodelist))); }
#line 3462 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 15: /* method: tMETHOD ID idlist '\n' stmtlist  */
#line 408 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new HandlerNode((yyvsp[-3].s), (yyvsp[-2].idlist), (yyvsp[0].nodelist)); }
#line 3468 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 16: /* method: tMETHOD ID idlist error '\n' stmtlist  */
#line 409 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-4].s), (yyvsp[-3].idlist), (yyvsp[0].nodelist))); }
#line 3474 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 17: /* methodlist: %empty  */
#line 412 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = new NodeList; }
#line 3480 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 19: /* nonemptymethodlist: methodlistline  */
#line 416 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 3491 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 20: /* nonemptymethodlist: nonemptymethodlist methodlistline  */
#line 422 "engines/director/lingo/lingo-gr.y"
                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 3501 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 21: /* methodlistline: '\n'  */
#line 429 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = nullptr; }
#line 3507 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 23: /* methodlistline: tENDCLAUSE endargdef '\n'  */
#line 431 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = nullptr; delete (yyvsp[-2].s); }
#line 3513 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 24: /* handler: tON ID idlist '\n' stmtlist tENDCLAUSE endargdef '\n'  */
#line 436 "engines/director/lingo/lingo-gr.y"
                                                               {	// D3
		(yyval.node) = new HandlerNode((yyvsp[-6].s), (yyvsp[-5].idlist), (yyvsp[-3].nodelist));
		checkEnd((yyvsp[-2].s), (yyvsp[-6].s), false);
		delete (yyvsp[-2].s); }
#line 3522 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 25: /* handler: tON ID idlist error '\n' stmtlist tENDCLAUSE endargdef '\n'  */
#line 440 "engines/director/lingo/lingo-gr.y"
                                                                      {	// D3
		TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-7].s), (yyvsp[-6].idlist), (yyvsp[-3].nodelist)));
		checkEnd((yyvsp[-2].s), (yyvsp[-7].s), false);
		delete (yyvsp[-2].s); }
#line 3531 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 26: /* handler: tON ID idlist '\n' stmtlist  */
#line 444 "engines/director/lingo/lingo-gr.y"
                                      {	// D4. No 'end' clause
		(yyval.node) = new HandlerNode((yyvsp[-3].s), (yyvsp[-2].idlist), (yyvsp[0].nodelist)); }
#line 3538 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 27: /* handler: tON ID idlist error '\n' stmtlist  */
#line 446 "engines/director/lingo/lingo-gr.y"
                                            {	// D4. No 'end' clause
		TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-4].s), (yyvsp[-3].idlist), (yyvsp[0].nodelist))); }
#line 3545 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 29: /* endargdef: ID  */
#line 451 "engines/director/lingo/lingo-gr.y"
                                                        { delete (yyvsp[0].s); }
#line 3551 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 30: /* endargdef: endargdef ',' ID  */
#line 452 "engines/director/lingo/lingo-gr.y"
                                                { delete (yyvsp[0].s); }
#line 3557 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 32: /* CMDID: tABBREVIATED  */
#line 460 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("abbreviated"); }
#line 3563 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 33: /* CMDID: tABBREV  */
#line 461 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("abbrev"); }
#line 3569 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 34: /* CMDID: tABBR  */
#line 462 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("abbr"); }
#line 3575 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 35: /* CMDID: tAFTER  */
#line 463 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("after"); }
#line 3581 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 36: /* CMDID: tBEFORE  */
#line 464 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("before"); }
#line 3587 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 37: /* CMDID: tCAST  */
#line 465 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("cast"); }
#line 3593 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 38: /* CMDID: tCASTLIB  */
#line 466 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("castLib"); }
#line 3599 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 39: /* CMDID: tCHAR  */
#line 467 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("char"); }
#line 3605 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 40: /* CMDID: tCHARS  */
#line 468 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("chars"); }
#line 3611 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 41: /* CMDID: tDATE  */
#line 469 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("date"); }
#line 3617 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 42: /* CMDID: tDELETE  */
#line 470 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("delete"); }
#line 3623 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 43: /* CMDID: tDOWN  */
#line 471 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("down"); }
#line 3629 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 44: /* CMDID: tFIELD  */
#line 472 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("field"); }
#line 3635 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 45: /* CMDID: tFRAME  */
#line 473 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("frame"); }
#line 3641 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 46: /* CMDID: tHILITE  */
#line 474 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("hilite"); }
#line 3647 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 47: /* CMDID: tIN  */
#line 475 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("in"); }
#line 3653 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 48: /* CMDID: tINTERSECTS  */
#line 476 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("intersects"); }
#line 3659 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 49: /* CMDID: tINTO  */
#line 477 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("into"); }
#line 3665 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 50: /* CMDID: tITEM  */
#line 478 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("item"); }
#line 3671 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 51: /* CMDID: tITEMS  */
#line 479 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("items"); }
#line 3677 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 52: /* CMDID: tLAST  */
#line 480 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("last"); }
#line 3683 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 53: /* CMDID: tLINE  */
#line 481 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("line"); }
#line 3689 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 54: /* CMDID: tLINES  */
#line 482 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("lines"); }
#line 3695 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 55: /* CMDID: tLONG  */
#line 483 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("long"); }
#line 3701 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 56: /* CMDID: tMEMBER  */
#line 484 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("member"); }
#line 3707 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 57: /* CMDID: tMENU  */
#line 485 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("menu"); }
#line 3713 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 58: /* CMDID: tMENUITEM  */
#line 486 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("menuItem"); }
#line 3719 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 59: /* CMDID: tMENUITEMS  */
#line 487 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("menuItems"); }
#line 3725 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 60: /* CMDID: tMOVIE  */
#line 488 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("movie"); }
#line 3731 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 61: /* CMDID: tNEXT  */
#line 489 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("next"); }
#line 3737 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 62: /* CMDID: tNUMBER  */
#line 490 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("number"); }
#line 3743 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 63: /* CMDID: tOF  */
#line 491 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("of"); }
#line 3749 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 64: /* CMDID: tPREVIOUS  */
#line 492 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("previous"); }
#line 3755 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 65: /* CMDID: tREPEAT  */
#line 493 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("repeat"); }
#line 3761 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 66: /* CMDID: tSCRIPT  */
#line 494 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("script"); }
#line 3767 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 67: /* CMDID: tASSERTERROR  */
#line 495 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("scummvmAssertError"); }
#line 3773 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 68: /* CMDID: tSHORT  */
#line 496 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("short"); }
#line 3779 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 69: /* CMDID: tSOUND  */
#line 497 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("sound"); }
#line 3785 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 70: /* CMDID: tSPRITE  */
#line 498 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("sprite"); }
#line 3791 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 71: /* CMDID: tTHE  */
#line 499 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("the"); }
#line 3797 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 72: /* CMDID: tTIME  */
#line 500 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("time"); }
#line 3803 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 73: /* CMDID: tTO  */
#line 501 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("to"); }
#line 3809 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 74: /* CMDID: tWHILE  */
#line 502 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("while"); }
#line 3815 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 75: /* CMDID: tWINDOW  */
#line 503 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("window"); }
#line 3821 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 76: /* CMDID: tWITH  */
#line 504 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("with"); }
#line 3827 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 77: /* CMDID: tWITHIN  */
#line 505 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("within"); }
#line 3833 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 78: /* CMDID: tWORD  */
#line 506 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("word"); }
#line 3839 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 79: /* CMDID: tWORDS  */
#line 507 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("words"); }
#line 3845 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 81: /* ID: tELSE  */
#line 511 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("else"); }
#line 3851 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 82: /* ID: tENDCLAUSE  */
#line 512 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("end"); delete (yyvsp[0].s); }
#line 3857 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 83: /* ID: tEXIT  */
#line 513 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("exit"); }
#line 3863 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 84: /* ID: tFACTORY  */
#line 514 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("factory"); }
#line 3869 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 85: /* ID: tGLOBAL  */
#line 515 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("global"); }
#line 3875 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 86: /* ID: tGO  */
#line 516 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("go"); }
#line 3881 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 87: /* ID: tIF  */
#line 517 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("if"); }
#line 3887 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 88: /* ID: tINSTANCE  */
#line 518 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("instance"); }
#line 3893 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 89: /* ID: tMACRO  */
#line 519 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("macro"); }
#line 3899 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 90: /* ID: tMETHOD  */
#line 520 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("method"); }
#line 3905 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 91: /* ID: tON  */
#line 521 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("on"); }
#line 3911 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 92: /* ID: tOPEN  */
#line 522 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("open"); }
#line 3917 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 93: /* ID: tPLAY  */
#line 523 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("play"); }
#line 3923 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 94: /* ID: tPROPERTY  */
#line 524 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("property"); }
#line 3929 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 95: /* ID: tPUT  */
#line 525 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("put"); }
#line 3935 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 96: /* ID: tRETURN  */
#line 526 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("return"); }
#line 3941 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 97: /* ID: tSET  */
#line 527 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("set"); }
#line 3947 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 98: /* ID: tTELL  */
#line 528 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("tell"); }
#line 3953 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 99: /* ID: tTHEN  */
#line 529 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("then"); }
#line 3959 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 100: /* idlist: %empty  */
#line 532 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.idlist) = new IDList; }
#line 3965 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 103: /* nonemptyidlist: ID  */
#line 537 "engines/director/lingo/lingo-gr.y"
                                                                {
		Common::Array<Common::String *> *list = new IDList;
		list->push_back((yyvsp[0].s));
		(yyval.idlist) = list; }
#line 3974 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 104: /* nonemptyidlist: nonemptyidlist ',' ID  */
#line 541 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyvsp[-2].idlist)->push_back((yyvsp[0].s));
		(yyval.idlist) = (yyvsp[-2].idlist); }
#line 3982 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 106: /* stmt: tENDIF '\n'  */
#line 552 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = nullptr; }
#line 3988 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 117: /* proc: CMDID cmdargs '\n'  */
#line 569 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode((yyvsp[-2].s), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 3994 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 118: /* proc: CMDID cmdargs error '\n'  */
#line 570 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new CmdNode((yyvsp[-3].s), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4000 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 119: /* proc: tPUT cmdargs '\n'  */
#line 571 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new CmdNode(new Common::String("put"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4006 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 120: /* proc: tPUT cmdargs error '\n'  */
#line 572 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("put"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4012 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 121: /* proc: tGO cmdargs '\n'  */
#line 573 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new CmdNode(new Common::String("go"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4018 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 122: /* proc: tGO cmdargs error '\n'  */
#line 574 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("go"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4024 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 123: /* proc: tGO frameargs '\n'  */
#line 575 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("go"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4030 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 124: /* proc: tGO frameargs error '\n'  */
#line 576 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("go"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4036 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 125: /* proc: tPLAY cmdargs '\n'  */
#line 577 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("play"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4042 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 126: /* proc: tPLAY cmdargs error '\n'  */
#line 578 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("play"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4048 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 127: /* proc: tPLAY frameargs '\n'  */
#line 579 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("play"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4054 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 128: /* proc: tPLAY frameargs error '\n'  */
#line 580 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("play"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4060 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 129: /* proc: tOPEN cmdargs '\n'  */
#line 581 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("open"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4066 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 130: /* proc: tOPEN cmdargs error '\n'  */
#line 582 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("open"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4072 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 131: /* proc: tOPEN expr tWITH expr '\n'  */
#line 583 "engines/director/lingo/lingo-gr.y"
                                                 {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[-1].node));
		(yyval.node) = new CmdNode(new Common::String("open"), args, g_lingo->_compiler->_linenumber - 1); }
#line 4082 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 132: /* proc: tNEXT tREPEAT '\n'  */
#line 588 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new NextRepeatNode(); }
#line 4088 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 133: /* proc: tNEXT tREPEAT error '\n'  */
#line 589 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new NextRepeatNode()); }
#line 4094 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 134: /* proc: tEXIT tREPEAT '\n'  */
#line 590 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new ExitRepeatNode(); }
#line 4100 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 135: /* proc: tEXIT tREPEAT error '\n'  */
#line 591 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new ExitRepeatNode()); }
#line 4106 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 136: /* proc: tEXIT '\n'  */
#line 592 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new ExitNode(); }
#line 4112 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 137: /* proc: tEXIT error '\n'  */
#line 593 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new ExitNode()); }
#line 4118 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 138: /* proc: tRETURN '\n'  */
#line 594 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new ReturnNode(nullptr); }
#line 4124 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 139: /* proc: tRETURN error '\n'  */
#line 595 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new ReturnNode(nullptr)); }
#line 4130 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 140: /* proc: tRETURN expr '\n'  */
#line 596 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new ReturnNode((yyvsp[-1].node)); }
#line 4136 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 141: /* proc: tRETURN expr error '\n'  */
#line 597 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new ReturnNode((yyvsp[-2].node))); }
#line 4142 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 142: /* proc: tDELETE chunk '\n'  */
#line 598 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new DeleteNode((yyvsp[-1].node)); }
#line 4148 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 143: /* proc: tDELETE chunk error '\n'  */
#line 599 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new DeleteNode((yyvsp[-2].node))); }
#line 4154 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 144: /* proc: tHILITE chunk '\n'  */
#line 600 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new HiliteNode((yyvsp[-1].node)); }
#line 4160 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 145: /* proc: tHILITE chunk error '\n'  */
#line 601 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new HiliteNode((yyvsp[-2].node))); }
#line 4166 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 146: /* proc: tASSERTERROR stmtoneliner  */
#line 602 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new AssertErrorNode((yyvsp[0].node)); }
#line 4172 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 147: /* proc: cmddotted '\n'  */
#line 603 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = dotCmd((yyvsp[-1].node)); if (!(yyval.node)) YYABORT; }
#line 4178 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 148: /* proc: tDELETE dotted '\n'  */
#line 604 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new DeleteNode(dotTarget((yyvsp[-1].node))); }
#line 4184 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 149: /* proc: tHILITE dotted '\n'  */
#line 605 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new HiliteNode(dotTarget((yyvsp[-1].node))); }
#line 4190 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 150: /* cmdargs: %empty  */
#line 608 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `cmd`
		(yyval.nodelist) = new NodeList; }
#line 4198 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 151: /* cmdargs: expr trailingcomma  */
#line 611 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `cmd arg` and `cmd(arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-1].node));
		(yyval.nodelist) = args; }
#line 4208 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 152: /* cmdargs: expr ',' nonemptyexprlist trailingcomma  */
#line 616 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `cmd arg, ...)
		(yyvsp[-1].nodelist)->insert_at(0, (yyvsp[-3].node));
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4217 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 153: /* cmdargs: expr expr_nounarymath trailingcomma  */
#line 620 "engines/director/lingo/lingo-gr.y"
                                                                        {
		// This matches `cmd arg arg`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-2].node));
		args->push_back((yyvsp[-1].node));
		(yyval.nodelist) = args; }
#line 4228 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 154: /* cmdargs: expr expr_nounarymath ',' nonemptyexprlist trailingcomma  */
#line 626 "engines/director/lingo/lingo-gr.y"
                                                                                {
		// This matches `cmd arg arg, ...`
		(yyvsp[-1].nodelist)->insert_at(0, (yyvsp[-3].node));
		(yyvsp[-1].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4238 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 155: /* cmdargs: '(' ')'  */
#line 631 "engines/director/lingo/lingo-gr.y"
                                                                        {
		// This matches `cmd()`
		(yyval.nodelist) = new NodeList; }
#line 4246 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 156: /* cmdargs: '(' expr ',' ')'  */
#line 634 "engines/director/lingo/lingo-gr.y"
                           {
		// This matches `cmd(arg,)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-2].node));
		(yyval.nodelist) = args; }
#line 4256 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 157: /* cmdargs: '(' expr ',' nonemptyexprlist trailingcomma ')'  */
#line 639 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `cmd(arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4265 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 158: /* cmdargs: '(' var expr_nounarymath trailingcomma ')'  */
#line 643 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `obj(method arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[-2].node));
		(yyval.nodelist) = args; }
#line 4276 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 159: /* cmdargs: '(' var expr_nounarymath ',' nonemptyexprlist trailingcomma ')'  */
#line 649 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `obj(method arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-5].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4286 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 162: /* frameargs: tFRAME expr  */
#line 662 "engines/director/lingo/lingo-gr.y"
                                                                        {
		// This matches `play frame arg`
		NodeList *args = new NodeList;
		args->push_back(new FrameNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4296 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 163: /* frameargs: tMOVIE expr  */
#line 667 "engines/director/lingo/lingo-gr.y"
                                                                                {
		// This matches `play movie arg`
		NodeList *args = new NodeList;
		args->push_back(new IntNode(1));
		args->push_back(new MovieNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4307 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 164: /* frameargs: tFRAME expr tOF tMOVIE expr  */
#line 673 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `play frame arg of movie arg`
		NodeList *args = new NodeList;
		args->push_back(new FrameNode((yyvsp[-3].node)));
		args->push_back(new MovieNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4318 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 165: /* frameargs: expr tOF tMOVIE expr  */
#line 679 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `play arg of movie arg` (weird but valid)
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back(new MovieNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4329 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 166: /* frameargs: tFRAME expr expr_nounarymath  */
#line 685 "engines/director/lingo/lingo-gr.y"
                                                        {
		// This matches `play frame arg arg` (also weird but valid)
		NodeList *args = new NodeList;
		args->push_back(new FrameNode((yyvsp[-1].node)));
		args->push_back((yyvsp[0].node));
		(yyval.nodelist) = args; }
#line 4340 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 167: /* asgn: tPUT expr tINTO varorchunk '\n'  */
#line 693 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new PutIntoNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4346 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 168: /* asgn: tPUT expr tINTO varorchunk error '\n'  */
#line 694 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new PutIntoNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4352 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 169: /* asgn: tPUT expr tAFTER varorchunk '\n'  */
#line 695 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutAfterNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4358 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 170: /* asgn: tPUT expr tAFTER varorchunk error '\n'  */
#line 696 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new PutAfterNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4364 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 171: /* asgn: tPUT expr tBEFORE varorchunk '\n'  */
#line 697 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutBeforeNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4370 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 172: /* asgn: tPUT expr tBEFORE varorchunk error '\n'  */
#line 698 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new PutBeforeNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4376 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 173: /* asgn: tSET varorthe to expr '\n'  */
#line 699 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new SetNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4382 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 174: /* asgn: tSET varorthe to expr error '\n'  */
#line 700 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new SetNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4388 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 175: /* asgn: CMDID tEQ expr '\n'  */
#line 701 "engines/director/lingo/lingo-gr.y"
                                                        { // D7
		if (g_director->getVersion() >= 700) {
			(yyval.node) = new SetNode(new VarNode((yyvsp[-3].s)), (yyvsp[-1].node));
		} else {
			yyerror("syntax error, unexpected tEQ");
			delete (yyvsp[-1].node);
			TRIM_GARBAGE((yyval.node), new CmdNode((yyvsp[-3].s), new NodeList, g_lingo->_compiler->_linenumber - 1));
		} }
#line 4401 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 176: /* asgn: cmddotted tEQ expr '\n'  */
#line 709 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = dotAssign((yyvsp[-3].node), (yyvsp[-1].node)); if (!(yyval.node)) YYABORT; }
#line 4407 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 177: /* asgn: tCMDTHE ID tEQ expr '\n'  */
#line 710 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SetNode(new TheNode((yyvsp[-3].s)), (yyvsp[-1].node)); }
#line 4413 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 178: /* asgn: tCMDTHE ID tOF writabletheobj tEQ expr '\n'  */
#line 711 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SetNode(new TheOfNode((yyvsp[-5].s), (yyvsp[-3].node)), (yyvsp[-1].node)); }
#line 4419 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 179: /* asgn: tSET dotted to expr '\n'  */
#line 712 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = dotAssign((yyvsp[-3].node), (yyvsp[-1].node)); if (!(yyval.node)) YYABORT; }
#line 4425 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 180: /* asgn: tPUT expr tINTO dotted '\n'  */
#line 713 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutIntoNode((yyvsp[-3].node), dotTarget((yyvsp[-1].node))); }
#line 4431 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 181: /* asgn: tPUT expr tAFTER dotted '\n'  */
#line 714 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutAfterNode((yyvsp[-3].node), dotTarget((yyvsp[-1].node))); }
#line 4437 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 182: /* asgn: tPUT expr tBEFORE dotted '\n'  */
#line 715 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutBeforeNode((yyvsp[-3].node), dotTarget((yyvsp[-1].node))); }
#line 4443 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 185: /* definevars: tGLOBAL idlist '\n'  */
#line 720 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new GlobalNode((yyvsp[-1].idlist)); }
#line 4449 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 186: /* definevars: tGLOBAL idlist error '\n'  */
#line 721 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new GlobalNode((yyvsp[-2].idlist))); }
#line 4455 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 187: /* definevars: tPROPERTY idlist '\n'  */
#line 722 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new PropertyNode((yyvsp[-1].idlist)); }
#line 4461 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 188: /* definevars: tPROPERTY idlist error '\n'  */
#line 723 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new PropertyNode((yyvsp[-2].idlist))); }
#line 4467 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 189: /* definevars: tINSTANCE idlist '\n'  */
#line 724 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new InstanceNode((yyvsp[-1].idlist)); }
#line 4473 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 190: /* definevars: tINSTANCE idlist error '\n'  */
#line 725 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new InstanceNode((yyvsp[-2].idlist))); }
#line 4479 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 191: /* ifstmt: tIF expr tTHEN stmt  */
#line 728 "engines/director/lingo/lingo-gr.y"
                            {
		NodeList *stmtlist = new NodeList;
		stmtlist->push_back((yyvsp[0].node));
		(yyval.node) = new IfStmtNode((yyvsp[-2].node), stmtlist); }
#line 4488 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 192: /* ifstmt: tIF expr tTHEN '\n' stmtlist_insideif endif  */
#line 732 "engines/director/lingo/lingo-gr.y"
                                                      {
		(yyval.node) = new IfStmtNode((yyvsp[-4].node), (yyvsp[-1].nodelist)); }
#line 4495 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 193: /* ifstmt: tIF expr tTHEN error '\n' stmtlist_insideif endif  */
#line 734 "engines/director/lingo/lingo-gr.y"
                                                            {
		TRIM_GARBAGE((yyval.node), new IfStmtNode((yyvsp[-5].node), (yyvsp[-1].nodelist))); }
#line 4502 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 194: /* ifelsestmt: tIF expr tTHEN stmt tELSE stmt  */
#line 738 "engines/director/lingo/lingo-gr.y"
                                                         {
		NodeList *stmtlist1 = new NodeList;
		stmtlist1->push_back((yyvsp[-2].node));
		NodeList *stmtlist2 = new NodeList;
		stmtlist2->push_back((yyvsp[0].node));
		(yyval.node) = new IfElseStmtNode((yyvsp[-4].node), stmtlist1, stmtlist2); }
#line 4513 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 195: /* ifelsestmt: tIF expr tTHEN stmt tELSE '\n' stmtlist_insideif endif  */
#line 744 "engines/director/lingo/lingo-gr.y"
                                                                                   {
		NodeList *stmtlist1 = new NodeList;
		stmtlist1->push_back((yyvsp[-4].node));
		(yyval.node) = new IfElseStmtNode((yyvsp[-6].node), stmtlist1, (yyvsp[-1].nodelist)); }
#line 4522 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 196: /* ifelsestmt: tIF expr tTHEN '\n' stmtlist_insideif tELSE stmt  */
#line 748 "engines/director/lingo/lingo-gr.y"
                                                                             {
		NodeList *stmtlist2 = new NodeList;
		stmtlist2->push_back((yyvsp[0].node));
		(yyval.node) = new IfElseStmtNode((yyvsp[-5].node), (yyvsp[-2].nodelist), stmtlist2); }
#line 4531 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 197: /* ifelsestmt: tIF expr tTHEN '\n' stmtlist_insideif tELSE '\n' stmtlist_insideif endif  */
#line 752 "engines/director/lingo/lingo-gr.y"
                                                                                                         {
		(yyval.node) = new IfElseStmtNode((yyvsp[-7].node), (yyvsp[-4].nodelist), (yyvsp[-1].nodelist)); }
#line 4538 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 198: /* endif: %empty  */
#line 756 "engines/director/lingo/lingo-gr.y"
                        {
		LingoCompiler *compiler = g_lingo->_compiler;
		warning("LingoCompiler::parse: no end if at line %d col %d in %s id: %d",
			compiler->_linenumber, compiler->_colnumber, scriptType2str(compiler->_assemblyContext->_scriptType),
			compiler->_assemblyContext->_id);

		}
#line 4550 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 200: /* case: tCASE expr tCASEOF '\n' caselist otherwise tENDCASE '\n'  */
#line 767 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new CaseNode((yyvsp[-6].node), (yyvsp[-3].branches), (yyvsp[-2].nodelist)); }
#line 4556 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 201: /* caselist: %empty  */
#line 769 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.branches) = new Common::Array<NodeList *>; }
#line 4562 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 202: /* caselist: caselist '\n'  */
#line 770 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.branches) = (yyvsp[-1].branches); }
#line 4568 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 203: /* caselist: caselist tCASELABEL nonemptyexprlist ':' stmtlist  */
#line 771 "engines/director/lingo/lingo-gr.y"
                                                                                {
		(yyvsp[-4].branches)->push_back((yyvsp[-2].nodelist));
		(yyvsp[-4].branches)->push_back((yyvsp[0].nodelist));
		(yyval.branches) = (yyvsp[-4].branches); }
#line 4577 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 204: /* otherwise: %empty  */
#line 777 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = new NodeList; }
#line 4583 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 205: /* otherwise: tOTHERWISE ':' stmtlist  */
#line 778 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = (yyvsp[0].nodelist); }
#line 4589 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 206: /* otherwise: tOTHERWISE stmtlist  */
#line 779 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = (yyvsp[0].nodelist); }
#line 4595 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 207: /* loop: tREPEAT tWHILE expr '\n' stmtlist tENDREPEAT '\n'  */
#line 782 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyval.node) = new RepeatWhileNode((yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4602 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 208: /* loop: tREPEAT tWHILE expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 784 "engines/director/lingo/lingo-gr.y"
                                                                  {
		TRIM_GARBAGE((yyval.node), new RepeatWhileNode((yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4609 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 209: /* loop: tREPEAT tWITH ID tEQ expr tTO expr '\n' stmtlist tENDREPEAT '\n'  */
#line 786 "engines/director/lingo/lingo-gr.y"
                                                                                       {
		(yyval.node) = new RepeatWithToNode((yyvsp[-8].s), (yyvsp[-6].node), false, (yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4616 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 210: /* loop: tREPEAT tWITH ID tEQ expr tTO expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 788 "engines/director/lingo/lingo-gr.y"
                                                                                             {
		TRIM_GARBAGE((yyval.node), new RepeatWithToNode((yyvsp[-9].s), (yyvsp[-7].node), false, (yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4623 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 211: /* loop: tREPEAT tWITH ID tEQ expr tDOWN tTO expr '\n' stmtlist tENDREPEAT '\n'  */
#line 790 "engines/director/lingo/lingo-gr.y"
                                                                                             {
		(yyval.node) = new RepeatWithToNode((yyvsp[-9].s), (yyvsp[-7].node), true, (yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4630 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 212: /* loop: tREPEAT tWITH ID tEQ expr tDOWN tTO expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 792 "engines/director/lingo/lingo-gr.y"
                                                                                                   {
		TRIM_GARBAGE((yyval.node), new RepeatWithToNode((yyvsp[-10].s), (yyvsp[-8].node), true, (yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4637 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 213: /* loop: tREPEAT tWITH ID tIN expr '\n' stmtlist tENDREPEAT '\n'  */
#line 794 "engines/director/lingo/lingo-gr.y"
                                                                  {
		(yyval.node) = new RepeatWithInNode((yyvsp[-6].s), (yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4644 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 214: /* loop: tREPEAT tWITH ID tIN expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 796 "engines/director/lingo/lingo-gr.y"
                                                                        {
		TRIM_GARBAGE((yyval.node), new RepeatWithInNode((yyvsp[-7].s), (yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4651 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 215: /* tell: tTELL expr tTO stmtoneliner  */
#line 800 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *stmtlist = new NodeList;
		stmtlist->push_back((yyvsp[0].node));
		(yyval.node) = new TellNode((yyvsp[-2].node), stmtlist); }
#line 4660 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 216: /* tell: tTELL expr '\n' stmtlist tENDTELL '\n'  */
#line 804 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyval.node) = new TellNode((yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4667 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 217: /* tell: tTELL expr error '\n' stmtlist tENDTELL '\n'  */
#line 806 "engines/director/lingo/lingo-gr.y"
                                                        {
		TRIM_GARBAGE((yyval.node), new TellNode((yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4674 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 218: /* when: tWHEN '\n'  */
#line 810 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new WhenNode((yyvsp[-1].w).eventName, (yyvsp[-1].w).stmt); }
#line 4680 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 219: /* stmtlist: %empty  */
#line 812 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = new NodeList; }
#line 4686 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 221: /* nonemptystmtlist: stmtlistline  */
#line 817 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 4697 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 222: /* nonemptystmtlist: nonemptystmtlist stmtlistline  */
#line 823 "engines/director/lingo/lingo-gr.y"
                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4707 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 223: /* stmtlistline: '\n'  */
#line 830 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = nullptr; }
#line 4713 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 225: /* stmtlist_insideif: %empty  */
#line 834 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.nodelist) = new NodeList; }
#line 4719 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 227: /* nonemptystmtlist_insideif: stmtlistline_insideif  */
#line 839 "engines/director/lingo/lingo-gr.y"
                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 4730 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 228: /* nonemptystmtlist_insideif: nonemptystmtlist_insideif stmtlistline_insideif  */
#line 845 "engines/director/lingo/lingo-gr.y"
                                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4740 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 229: /* stmtlistline_insideif: '\n'  */
#line 852 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = nullptr; }
#line 4746 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 233: /* simpleexpr_nounarymath: tNOT simpleexpr  */
#line 860 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new UnaryOpNode(LC::c_not, (yyvsp[0].node)); }
#line 4752 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 237: /* primary: tINT  */
#line 868 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new IntNode((yyvsp[0].i)); }
#line 4758 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 238: /* primary: tFLOAT  */
#line 869 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new FloatNode((yyvsp[0].f)); }
#line 4764 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 239: /* primary: tSYMBOL  */
#line 870 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new SymbolNode((yyvsp[0].s)); }
#line 4770 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 240: /* primary: tSTRING  */
#line 871 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new StringNode((yyvsp[0].s)); }
#line 4776 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 241: /* primary: ID '(' ')'  */
#line 872 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new FuncNode((yyvsp[-2].s), new NodeList); }
#line 4782 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 242: /* primary: ID '(' nonemptyexprlist trailingcomma ')'  */
#line 873 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new FuncNode((yyvsp[-4].s), (yyvsp[-2].nodelist)); }
#line 4788 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 243: /* primary: ID '(' var expr_nounarymath trailingcomma ')'  */
#line 874 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `obj(method arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[-2].node));
		(yyval.node) = new FuncNode((yyvsp[-5].s), args); }
#line 4799 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 244: /* primary: ID '(' var expr_nounarymath ',' nonemptyexprlist trailingcomma ')'  */
#line 880 "engines/director/lingo/lingo-gr.y"
                                                                                                {
		// This matches `obj(method arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-5].node));
		(yyval.node) = new FuncNode((yyvsp[-7].s), (yyvsp[-2].nodelist)); }
#line 4809 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 245: /* primary: ID tREFPAREN dotargs  */
#line 885 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode((yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 4815 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 246: /* primary: '(' expr ')'  */
#line 886 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = (yyvsp[-1].node); }
#line 4821 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 247: /* primary: tTHE ID  */
#line 887 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheNode((yyvsp[0].s)); }
#line 4827 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 252: /* dotted: dotbase tDOT tVARID  */
#line 899 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotProp((yyvsp[-2].node), (yyvsp[0].s)); }
#line 4833 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 253: /* dotted: dotbase tDOT tVARID tREFPAREN dotargs  */
#line 900 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotMethod((yyvsp[-4].node), (yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 4839 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 254: /* dotted: dotbase tINDEX expr ']'  */
#line 901 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotIndex((yyvsp[-3].node), (yyvsp[-1].node), nullptr); }
#line 4845 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 255: /* dotted: dotbase tINDEX expr tRANGE expr ']'  */
#line 902 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = dotIndex((yyvsp[-5].node), (yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4851 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 256: /* dotargs: ')'  */
#line 905 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.nodelist) = new NodeList; }
#line 4857 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 257: /* dotargs: nonemptyexprlist trailingcomma ')'  */
#line 906 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4863 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 258: /* cmdbase: CMDID  */
#line 910 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new VarNode((yyvsp[0].s)); }
#line 4869 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 259: /* cmdbase: CMDID tREFPAREN dotargs  */
#line 911 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode((yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 4875 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 260: /* cmdbase: tCMDTHE ID  */
#line 912 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNode((yyvsp[0].s)); }
#line 4881 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 261: /* cmdbase: '(' expr ')'  */
#line 913 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = (yyvsp[-1].node); }
#line 4887 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 263: /* cmddotted: cmdbase tDOT tVARID  */
#line 917 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotProp((yyvsp[-2].node), (yyvsp[0].s)); }
#line 4893 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 264: /* cmddotted: cmdbase tDOT tVARID tREFPAREN dotargs  */
#line 918 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotMethod((yyvsp[-4].node), (yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 4899 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 265: /* cmddotted: cmdbase tINDEX expr ']'  */
#line 919 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotIndex((yyvsp[-3].node), (yyvsp[-1].node), nullptr); }
#line 4905 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 266: /* cmddotted: cmdbase tINDEX expr tRANGE expr ']'  */
#line 920 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = dotIndex((yyvsp[-5].node), (yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4911 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 267: /* var: ID  */
#line 923 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new VarNode((yyvsp[0].s)); }
#line 4917 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 272: /* chunk: tFIELD simpleexpr tOF tCASTLIB simpleexpr  */
#line 933 "engines/director/lingo/lingo-gr.y"
                                                       {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[0].node));
		(yyval.node) = new FuncNode(new Common::String("field"), args);	}
#line 4927 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 273: /* chunk: tFIELD refargs  */
#line 938 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("field"), (yyvsp[0].nodelist)); }
#line 4933 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 274: /* chunk: tCAST simpleexpr tOF tCASTLIB simpleexpr  */
#line 939 "engines/director/lingo/lingo-gr.y"
                                                         {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[0].node));
		(yyval.node) = new FuncNode(new Common::String("cast"), args);	}
#line 4943 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 275: /* chunk: tCAST refargs  */
#line 944 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("cast"), (yyvsp[0].nodelist)); }
#line 4949 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 276: /* chunk: tMEMBER simpleexpr tOF tCASTLIB simpleexpr  */
#line 945 "engines/director/lingo/lingo-gr.y"
                                                           {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[0].node));
		(yyval.node) = new FuncNode(new Common::String("member"), args);	}
#line 4959 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 277: /* chunk: tMEMBER refargs  */
#line 950 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("member"), (yyvsp[0].nodelist)); }
#line 4965 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 278: /* chunk: tCASTLIB refargs  */
#line 951 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("castLib"), (yyvsp[0].nodelist)); }
#line 4971 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 279: /* chunk: tCHAR expr tOF simpleexpr  */
#line 952 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkChar, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 4978 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 280: /* chunk: tCHAR expr tTO expr tOF simpleexpr  */
#line 954 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkChar, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4985 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 281: /* chunk: tWORD expr tOF simpleexpr  */
#line 956 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkWord, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 4992 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 282: /* chunk: tWORD expr tTO expr tOF simpleexpr  */
#line 958 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkWord, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4999 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 283: /* chunk: tITEM expr tOF simpleexpr  */
#line 960 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkItem, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 5006 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 284: /* chunk: tITEM expr tTO expr tOF simpleexpr  */
#line 962 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkItem, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5013 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 285: /* chunk: tLINE expr tOF simpleexpr  */
#line 964 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkLine, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 5020 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 286: /* chunk: tLINE expr tTO expr tOF simpleexpr  */
#line 966 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkLine, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5027 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 287: /* chunk: tTHE tLAST chunktype inof simpleexpr  */
#line 968 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new TheLastNode((yyvsp[-2].chunktype), (yyvsp[0].node)); }
#line 5033 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 288: /* chunktype: tCHAR  */
#line 971 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.chunktype) = kChunkChar; }
#line 5039 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 289: /* chunktype: tWORD  */
#line 972 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.chunktype) = kChunkWord; }
#line 5045 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 290: /* chunktype: tITEM  */
#line 973 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.chunktype) = kChunkItem; }
#line 5051 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 291: /* chunktype: tLINE  */
#line 974 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.chunktype) = kChunkLine; }
#line 5057 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 292: /* object: tSCRIPT refargs  */
#line 977 "engines/director/lingo/lingo-gr.y"
                                { (yyval.node) = new FuncNode(new Common::String("script"), (yyvsp[0].nodelist)); }
#line 5063 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 293: /* object: tWINDOW refargs  */
#line 978 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("window"), (yyvsp[0].nodelist)); }
#line 5069 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 294: /* refargs: simpleexpr  */
#line 981 "engines/director/lingo/lingo-gr.y"
                                                                                {
		// This matches `ref arg` and `ref(arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[0].node));
		(yyval.nodelist) = args; }
#line 5079 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 295: /* refargs: '(' ')'  */
#line 986 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `ref()`
		(yyval.nodelist) = new NodeList; }
#line 5087 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 296: /* refargs: '(' expr ',' ')'  */
#line 989 "engines/director/lingo/lingo-gr.y"
                           {
		// This matches `ref(arg,)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-2].node));
		(yyval.nodelist) = args; }
#line 5097 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 297: /* refargs: '(' expr ',' nonemptyexprlist trailingcomma ')'  */
#line 994 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `ref(arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5106 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 298: /* the: tTHE ID tOF theobj  */
#line 1000 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new TheOfNode((yyvsp[-2].s), (yyvsp[0].node)); }
#line 5112 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 299: /* the: tTHE tNUMBER tOF theobj  */
#line 1001 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheOfNode(new Common::String("number"), (yyvsp[0].node)); }
#line 5118 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 304: /* theobj: tMENUITEM simpleexpr tOF tMENU simpleexpr  */
#line 1008 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new MenuItemNode((yyvsp[-3].node), (yyvsp[0].node)); }
#line 5124 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 305: /* theobj: tSOUND simpleexpr  */
#line 1009 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SoundNode((yyvsp[0].node)); }
#line 5130 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 306: /* theobj: tSPRITE simpleexpr  */
#line 1010 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SpriteNode((yyvsp[0].node)); }
#line 5136 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 307: /* menu: tMENU simpleexpr  */
#line 1013 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new MenuNode((yyvsp[0].node)); }
#line 5142 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 308: /* thedatetime: tTHE tABBREVIATED tDATE  */
#line 1015 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheDate); }
#line 5148 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 309: /* thedatetime: tTHE tABBREVIATED tTIME  */
#line 1016 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheTime); }
#line 5154 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 310: /* thedatetime: tTHE tABBREV tDATE  */
#line 1017 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheDate); }
#line 5160 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 311: /* thedatetime: tTHE tABBREV tTIME  */
#line 1018 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheTime); }
#line 5166 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 312: /* thedatetime: tTHE tABBR tDATE  */
#line 1019 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheDate); }
#line 5172 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 313: /* thedatetime: tTHE tABBR tTIME  */
#line 1020 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheTime); }
#line 5178 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 314: /* thedatetime: tTHE tLONG tDATE  */
#line 1021 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheLong, kTheDate); }
#line 5184 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 315: /* thedatetime: tTHE tLONG tTIME  */
#line 1022 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheLong, kTheTime); }
#line 5190 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 316: /* thedatetime: tTHE tSHORT tDATE  */
#line 1023 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheShort, kTheDate); }
#line 5196 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 317: /* thedatetime: tTHE tSHORT tTIME  */
#line 1024 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheShort, kTheTime); }
#line 5202 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 318: /* thenumberof: tTHE tNUMBER tOF tCHARS inof simpleexpr  */
#line 1028 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfChars, (yyvsp[0].node)); }
#line 5208 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 319: /* thenumberof: tTHE tNUMBER tOF tWORDS inof simpleexpr  */
#line 1029 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfWords, (yyvsp[0].node)); }
#line 5214 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 320: /* thenumberof: tTHE tNUMBER tOF tITEMS inof simpleexpr  */
#line 1030 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfItems, (yyvsp[0].node)); }
#line 5220 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 321: /* thenumberof: tTHE tNUMBER tOF tLINES inof simpleexpr  */
#line 1031 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfLines, (yyvsp[0].node)); }
#line 5226 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 322: /* thenumberof: tTHE tNUMBER tOF tMENUITEMS inof menu  */
#line 1032 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfMenuItems, (yyvsp[0].node)); }
#line 5232 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 323: /* thenumberof: tTHE tNUMBER tOF tMENUS  */
#line 1033 "engines/director/lingo/lingo-gr.y"
                                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfMenus, nullptr); }
#line 5238 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 324: /* thenumberof: tTHE tNUMBER tOF tXTRAS  */
#line 1034 "engines/director/lingo/lingo-gr.y"
                                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfXtras, nullptr); }
#line 5244 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 325: /* thenumberof: tTHE tNUMBER tOF tCASTLIBS  */
#line 1035 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheNumberOfNode(kNumberOfCastlibs, nullptr); }
#line 5250 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 328: /* writablethe: tTHE ID  */
#line 1040 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNode((yyvsp[0].s)); }
#line 5256 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 329: /* writablethe: tTHE ID tOF writabletheobj  */
#line 1041 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new TheOfNode((yyvsp[-2].s), (yyvsp[0].node)); }
#line 5262 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 331: /* writabletheobj: tMENU expr_noeq  */
#line 1045 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new MenuNode((yyvsp[0].node)); }
#line 5268 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 332: /* writabletheobj: tMENUITEM expr_noeq tOF tMENU expr_noeq  */
#line 1046 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new MenuItemNode((yyvsp[-3].node), (yyvsp[0].node)); }
#line 5274 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 333: /* writabletheobj: tSOUND expr_noeq  */
#line 1047 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SoundNode((yyvsp[0].node)); }
#line 5280 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 334: /* writabletheobj: tSPRITE expr_noeq  */
#line 1048 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SpriteNode((yyvsp[0].node)); }
#line 5286 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 335: /* list: '[' exprlist ']'  */
#line 1051 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new ListNode((yyvsp[-1].nodelist)); }
#line 5292 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 336: /* list: '[' ':' ']'  */
#line 1052 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropListNode(new NodeList); }
#line 5298 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 337: /* list: '[' proplist ']'  */
#line 1053 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropListNode((yyvsp[-1].nodelist)); }
#line 5304 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 338: /* proplist: proppair  */
#line 1059 "engines/director/lingo/lingo-gr.y"
                                                        {
		NodeList *list = new NodeList;
		list->push_back((yyvsp[0].node));
		(yyval.nodelist) = list; }
#line 5313 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 339: /* proplist: proplist ',' proppair  */
#line 1063 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5321 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 340: /* proplist: proplist ',' expr  */
#line 1066 "engines/director/lingo/lingo-gr.y"
                                        {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5329 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 341: /* proppair: tSYMBOL ':' expr  */
#line 1071 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new PropPairNode(new SymbolNode((yyvsp[-2].s)), (yyvsp[0].node)); }
#line 5335 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 342: /* proppair: ID ':' expr  */
#line 1072 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropPairNode(new SymbolNode((yyvsp[-2].s)), (yyvsp[0].node)); }
#line 5341 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 343: /* proppair: tSTRING ':' expr  */
#line 1073 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropPairNode(new StringNode((yyvsp[-2].s)), (yyvsp[0].node)); }
#line 5347 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 344: /* proppair: tINT ':' expr  */
#line 1074 "engines/director/lingo/lingo-gr.y"
                                    { (yyval.node) = new PropPairNode(new IntNode((yyvsp[-2].i)), (yyvsp[0].node)); }
#line 5353 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 345: /* proppair: tFLOAT ':' expr  */
#line 1075 "engines/director/lingo/lingo-gr.y"
                                    { (yyval.node) = new PropPairNode(new FloatNode((yyvsp[-2].f)), (yyvsp[0].node)); }
#line 5359 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 346: /* unarymath: '+' simpleexpr  */
#line 1078 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = (yyvsp[0].node); }
#line 5365 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 347: /* unarymath: '-' simpleexpr  */
#line 1079 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new UnaryOpNode(LC::c_negate, (yyvsp[0].node)); }
#line 5371 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 352: /* expr: expr '+' expr  */
#line 1089 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_add, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5377 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 353: /* expr: expr '-' expr  */
#line 1090 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_sub, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5383 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 354: /* expr: expr '*' expr  */
#line 1091 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_mul, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5389 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 355: /* expr: expr '/' expr  */
#line 1092 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_div, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5395 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 356: /* expr: expr tMOD expr  */
#line 1093 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_mod, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5401 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 357: /* expr: expr '>' expr  */
#line 1094 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_gt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5407 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 358: /* expr: expr '<' expr  */
#line 1095 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_lt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5413 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 359: /* expr: expr tEQ expr  */
#line 1096 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_eq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5419 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 360: /* expr: expr tNEQ expr  */
#line 1097 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_neq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5425 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 361: /* expr: expr tGE expr  */
#line 1098 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_ge, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5431 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 362: /* expr: expr tLE expr  */
#line 1099 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_le, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5437 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 363: /* expr: expr tAND expr  */
#line 1100 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_and, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5443 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 364: /* expr: expr tOR expr  */
#line 1101 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_or, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5449 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 365: /* expr: expr '&' expr  */
#line 1102 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_ampersand, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5455 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 366: /* expr: expr tCONCAT expr  */
#line 1103 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_concat, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5461 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 367: /* expr: expr tCONTAINS expr  */
#line 1104 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_contains, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5467 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 368: /* expr: expr tSTARTS expr  */
#line 1105 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_starts, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5473 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 371: /* expr_nounarymath: expr_nounarymath '+' expr  */
#line 1114 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_add, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5479 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 372: /* expr_nounarymath: expr_nounarymath '-' expr  */
#line 1115 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_sub, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5485 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 373: /* expr_nounarymath: expr_nounarymath '*' expr  */
#line 1116 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mul, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5491 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 374: /* expr_nounarymath: expr_nounarymath '/' expr  */
#line 1117 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_div, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5497 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 375: /* expr_nounarymath: expr_nounarymath tMOD expr  */
#line 1118 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mod, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5503 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 376: /* expr_nounarymath: expr_nounarymath '>' expr  */
#line 1119 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_gt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5509 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 377: /* expr_nounarymath: expr_nounarymath '<' expr  */
#line 1120 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_lt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5515 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 378: /* expr_nounarymath: expr_nounarymath tEQ expr  */
#line 1121 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_eq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5521 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 379: /* expr_nounarymath: expr_nounarymath tNEQ expr  */
#line 1122 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_neq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5527 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 380: /* expr_nounarymath: expr_nounarymath tGE expr  */
#line 1123 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ge, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5533 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 381: /* expr_nounarymath: expr_nounarymath tLE expr  */
#line 1124 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_le, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5539 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 382: /* expr_nounarymath: expr_nounarymath tAND expr  */
#line 1125 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_and, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5545 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 383: /* expr_nounarymath: expr_nounarymath tOR expr  */
#line 1126 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_or, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5551 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 384: /* expr_nounarymath: expr_nounarymath '&' expr  */
#line 1127 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ampersand, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5557 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 385: /* expr_nounarymath: expr_nounarymath tCONCAT expr  */
#line 1128 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_concat, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5563 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 386: /* expr_nounarymath: expr_nounarymath tCONTAINS expr  */
#line 1129 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_contains, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5569 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 387: /* expr_nounarymath: expr_nounarymath tSTARTS expr  */
#line 1130 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_starts, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5575 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 390: /* expr_noeq: expr_noeq '+' expr_noeq  */
#line 1135 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_add, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5581 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 391: /* expr_noeq: expr_noeq '-' expr_noeq  */
#line 1136 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_sub, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5587 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 392: /* expr_noeq: expr_noeq '*' expr_noeq  */
#line 1137 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mul, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5593 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 393: /* expr_noeq: expr_noeq '/' expr_noeq  */
#line 1138 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_div, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5599 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 394: /* expr_noeq: expr_noeq tMOD expr_noeq  */
#line 1139 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mod, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5605 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 395: /* expr_noeq: expr_noeq '>' expr_noeq  */
#line 1140 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_gt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5611 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 396: /* expr_noeq: expr_noeq '<' expr_noeq  */
#line 1141 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_lt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5617 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 397: /* expr_noeq: expr_noeq tNEQ expr_noeq  */
#line 1142 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_neq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5623 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 398: /* expr_noeq: expr_noeq tGE expr_noeq  */
#line 1143 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ge, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5629 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 399: /* expr_noeq: expr_noeq tLE expr_noeq  */
#line 1144 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_le, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5635 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 400: /* expr_noeq: expr_noeq tAND expr_noeq  */
#line 1145 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_and, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5641 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 401: /* expr_noeq: expr_noeq tOR expr_noeq  */
#line 1146 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_or, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5647 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 402: /* expr_noeq: expr_noeq '&' expr_noeq  */
#line 1147 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ampersand, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5653 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 403: /* expr_noeq: expr_noeq tCONCAT expr_noeq  */
#line 1148 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_concat, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5659 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 404: /* expr_noeq: expr_noeq tCONTAINS expr_noeq  */
#line 1149 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_contains, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5665 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 405: /* expr_noeq: expr_noeq tSTARTS expr_noeq  */
#line 1150 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_starts, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5671 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 406: /* sprite: tSPRITE expr tINTERSECTS simpleexpr  */
#line 1153 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new IntersectsNode((yyvsp[-2].node), (yyvsp[0].node)); }
#line 5677 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 407: /* sprite: tSPRITE expr tWITHIN simpleexpr  */
#line 1154 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new WithinNode((yyvsp[-2].node), (yyvsp[0].node)); }
#line 5683 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 408: /* exprlist: %empty  */
#line 1157 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.nodelist) = new NodeList; }
#line 5689 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 410: /* nonemptyexprlist: expr  */
#line 1161 "engines/director/lingo/lingo-gr.y"
                                                        {
		NodeList *list = new NodeList;
		list->push_back((yyvsp[0].node));
		(yyval.nodelist) = list; }
#line 5698 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 411: /* nonemptyexprlist: nonemptyexprlist ',' expr  */
#line 1165 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5706 "engines/director/lingo/lingo-gr.cpp"
    break;


#line 5710 "engines/director/lingo/lingo-gr.cpp"

      default: break;
    }
  /* User semantic actions sometimes alter yychar, and that requires
     that yytoken be updated with the new translation.  We take the
     approach of translating immediately before every use of yytoken.
     One alternative is translating here after every semantic action,
     but that translation would be missed if the semantic action invokes
     YYABORT, YYACCEPT, or YYERROR immediately after altering yychar or
     if it invokes YYBACKUP.  In the case of YYABORT or YYACCEPT, an
     incorrect destructor might then be invoked immediately.  In the
     case of YYERROR or YYBACKUP, subsequent parser actions might lead
     to an incorrect destructor call or verbose syntax error message
     before the lookahead is translated.  */
  YY_SYMBOL_PRINT ("-> $$ =", YY_CAST (yysymbol_kind_t, yyr1[yyn]), &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;

  *++yyvsp = yyval;

  /* Now 'shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */
  {
    const int yylhs = yyr1[yyn] - YYNTOKENS;
    const int yyi = yypgoto[yylhs] + *yyssp;
    yystate = (0 <= yyi && yyi <= YYLAST && yycheck[yyi] == *yyssp
               ? yytable[yyi]
               : yydefgoto[yylhs]);
  }

  goto yynewstate;


/*--------------------------------------.
| yyerrlab -- here on detecting error.  |
`--------------------------------------*/
yyerrlab:
  /* Make sure we have latest lookahead translation.  See comments at
     user semantic actions for why this is necessary.  */
  yytoken = yychar == YYEMPTY ? YYSYMBOL_YYEMPTY : YYTRANSLATE (yychar);
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
      {
        yypcontext_t yyctx
          = {yyssp, yytoken};
        if (yyreport_syntax_error (&yyctx) == 2)
          YYNOMEM;
      }
    }

  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
         error, discard it.  */

      if (yychar <= YYEOF)
        {
          /* Return failure if at end of input.  */
          if (yychar == YYEOF)
            YYABORT;
        }
      else
        {
          yydestruct ("Error: discarding",
                      yytoken, &yylval);
          yychar = YYEMPTY;
        }
    }

  /* Else will try to reuse lookahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:
  /* Pacify compilers when the user code never invokes YYERROR and the
     label yyerrorlab therefore never appears in user code.  */
  if (0)
    YYERROR;
  ++yynerrs;

  /* Do not reclaim the symbols of the rule whose action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;      /* Each real token shifted decrements this.  */

  /* Pop stack until we find a state that shifts the error token.  */
  for (;;)
    {
      yyn = yypact[yystate];
      if (!yypact_value_is_default (yyn))
        {
          yyn += YYSYMBOL_YYerror;
          if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYSYMBOL_YYerror)
            {
              yyn = yytable[yyn];
              if (0 < yyn)
                break;
            }
        }

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
        YYABORT;


      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END


  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", YY_ACCESSING_SYMBOL (yyn), yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturnlab;


/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturnlab;


/*-----------------------------------------------------------.
| yyexhaustedlab -- YYNOMEM (memory exhaustion) comes here.  |
`-----------------------------------------------------------*/
yyexhaustedlab:
  yyerror (YY_("memory exhausted"));
  yyresult = 2;
  goto yyreturnlab;


/*----------------------------------------------------------.
| yyreturnlab -- parsing is finished, clean up and return.  |
`----------------------------------------------------------*/
yyreturnlab:
  if (yychar != YYEMPTY)
    {
      /* Make sure we have latest lookahead translation.  See comments at
         user semantic actions for why this is necessary.  */
      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif

  return yyresult;
}

#line 1170 "engines/director/lingo/lingo-gr.y"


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

	yyerror(msg.c_str());

	return res;
}
