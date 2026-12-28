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


#line 270 "engines/director/lingo/lingo-gr.cpp"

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
  YYSYMBOL_tMEMBERS = 82,                  /* tMEMBERS  */
  YYSYMBOL_tSOUND = 83,                    /* tSOUND  */
  YYSYMBOL_tSPRITE = 84,                   /* tSPRITE  */
  YYSYMBOL_tINTERSECTS = 85,               /* tINTERSECTS  */
  YYSYMBOL_tWITHIN = 86,                   /* tWITHIN  */
  YYSYMBOL_tTELL = 87,                     /* tTELL  */
  YYSYMBOL_tPROPERTY = 88,                 /* tPROPERTY  */
  YYSYMBOL_tON = 89,                       /* tON  */
  YYSYMBOL_tMETHOD = 90,                   /* tMETHOD  */
  YYSYMBOL_tENDIF = 91,                    /* tENDIF  */
  YYSYMBOL_tENDREPEAT = 92,                /* tENDREPEAT  */
  YYSYMBOL_tENDTELL = 93,                  /* tENDTELL  */
  YYSYMBOL_tASSERTERROR = 94,              /* tASSERTERROR  */
  YYSYMBOL_tDOT = 95,                      /* tDOT  */
  YYSYMBOL_tINDEX = 96,                    /* tINDEX  */
  YYSYMBOL_tREFPAREN = 97,                 /* tREFPAREN  */
  YYSYMBOL_tRANGE = 98,                    /* tRANGE  */
  YYSYMBOL_tCMDTHE = 99,                   /* tCMDTHE  */
  YYSYMBOL_tCASE = 100,                    /* tCASE  */
  YYSYMBOL_tCASEOF = 101,                  /* tCASEOF  */
  YYSYMBOL_tCASELABEL = 102,               /* tCASELABEL  */
  YYSYMBOL_tOTHERWISE = 103,               /* tOTHERWISE  */
  YYSYMBOL_tENDCASE = 104,                 /* tENDCASE  */
  YYSYMBOL_105_ = 105,                     /* '<'  */
  YYSYMBOL_106_ = 106,                     /* '>'  */
  YYSYMBOL_107_ = 107,                     /* '&'  */
  YYSYMBOL_108_ = 108,                     /* '+'  */
  YYSYMBOL_109_ = 109,                     /* '-'  */
  YYSYMBOL_110_ = 110,                     /* '*'  */
  YYSYMBOL_111_ = 111,                     /* '/'  */
  YYSYMBOL_112_n_ = 112,                   /* '\n'  */
  YYSYMBOL_113_ = 113,                     /* ','  */
  YYSYMBOL_114_ = 114,                     /* '('  */
  YYSYMBOL_115_ = 115,                     /* ')'  */
  YYSYMBOL_116_ = 116,                     /* ':'  */
  YYSYMBOL_117_ = 117,                     /* ']'  */
  YYSYMBOL_118_ = 118,                     /* '['  */
  YYSYMBOL_YYACCEPT = 119,                 /* $accept  */
  YYSYMBOL_script = 120,                   /* script  */
  YYSYMBOL_scriptpartlist = 121,           /* scriptpartlist  */
  YYSYMBOL_scriptpart = 122,               /* scriptpart  */
  YYSYMBOL_macro = 123,                    /* macro  */
  YYSYMBOL_factory = 124,                  /* factory  */
  YYSYMBOL_method = 125,                   /* method  */
  YYSYMBOL_methodlist = 126,               /* methodlist  */
  YYSYMBOL_nonemptymethodlist = 127,       /* nonemptymethodlist  */
  YYSYMBOL_methodlistline = 128,           /* methodlistline  */
  YYSYMBOL_handler = 129,                  /* handler  */
  YYSYMBOL_endargdef = 130,                /* endargdef  */
  YYSYMBOL_CMDID = 131,                    /* CMDID  */
  YYSYMBOL_ID = 132,                       /* ID  */
  YYSYMBOL_idlist = 133,                   /* idlist  */
  YYSYMBOL_nonemptyidlist = 134,           /* nonemptyidlist  */
  YYSYMBOL_stmt = 135,                     /* stmt  */
  YYSYMBOL_stmt_insideif = 136,            /* stmt_insideif  */
  YYSYMBOL_stmtoneliner = 137,             /* stmtoneliner  */
  YYSYMBOL_proc = 138,                     /* proc  */
  YYSYMBOL_cmdargs = 139,                  /* cmdargs  */
  YYSYMBOL_trailingcomma = 140,            /* trailingcomma  */
  YYSYMBOL_frameargs = 141,                /* frameargs  */
  YYSYMBOL_asgn = 142,                     /* asgn  */
  YYSYMBOL_to = 143,                       /* to  */
  YYSYMBOL_definevars = 144,               /* definevars  */
  YYSYMBOL_ifstmt = 145,                   /* ifstmt  */
  YYSYMBOL_ifelsestmt = 146,               /* ifelsestmt  */
  YYSYMBOL_endif = 147,                    /* endif  */
  YYSYMBOL_case = 148,                     /* case  */
  YYSYMBOL_caselist = 149,                 /* caselist  */
  YYSYMBOL_otherwise = 150,                /* otherwise  */
  YYSYMBOL_loop = 151,                     /* loop  */
  YYSYMBOL_tell = 152,                     /* tell  */
  YYSYMBOL_when = 153,                     /* when  */
  YYSYMBOL_stmtlist = 154,                 /* stmtlist  */
  YYSYMBOL_nonemptystmtlist = 155,         /* nonemptystmtlist  */
  YYSYMBOL_stmtlistline = 156,             /* stmtlistline  */
  YYSYMBOL_stmtlist_insideif = 157,        /* stmtlist_insideif  */
  YYSYMBOL_nonemptystmtlist_insideif = 158, /* nonemptystmtlist_insideif  */
  YYSYMBOL_stmtlistline_insideif = 159,    /* stmtlistline_insideif  */
  YYSYMBOL_simpleexpr_nounarymath = 160,   /* simpleexpr_nounarymath  */
  YYSYMBOL_primary = 161,                  /* primary  */
  YYSYMBOL_dotbase = 162,                  /* dotbase  */
  YYSYMBOL_dotted = 163,                   /* dotted  */
  YYSYMBOL_dotargs = 164,                  /* dotargs  */
  YYSYMBOL_cmdbase = 165,                  /* cmdbase  */
  YYSYMBOL_cmddotted = 166,                /* cmddotted  */
  YYSYMBOL_var = 167,                      /* var  */
  YYSYMBOL_varorchunk = 168,               /* varorchunk  */
  YYSYMBOL_varorthe = 169,                 /* varorthe  */
  YYSYMBOL_chunk = 170,                    /* chunk  */
  YYSYMBOL_chunktype = 171,                /* chunktype  */
  YYSYMBOL_object = 172,                   /* object  */
  YYSYMBOL_refargs = 173,                  /* refargs  */
  YYSYMBOL_the = 174,                      /* the  */
  YYSYMBOL_theobj = 175,                   /* theobj  */
  YYSYMBOL_menu = 176,                     /* menu  */
  YYSYMBOL_thedatetime = 177,              /* thedatetime  */
  YYSYMBOL_thenumberof = 178,              /* thenumberof  */
  YYSYMBOL_inof = 179,                     /* inof  */
  YYSYMBOL_writablethe = 180,              /* writablethe  */
  YYSYMBOL_writabletheobj = 181,           /* writabletheobj  */
  YYSYMBOL_list = 182,                     /* list  */
  YYSYMBOL_proplist = 183,                 /* proplist  */
  YYSYMBOL_proppair = 184,                 /* proppair  */
  YYSYMBOL_unarymath = 185,                /* unarymath  */
  YYSYMBOL_simpleexpr = 186,               /* simpleexpr  */
  YYSYMBOL_expr = 187,                     /* expr  */
  YYSYMBOL_expr_nounarymath = 188,         /* expr_nounarymath  */
  YYSYMBOL_expr_noeq = 189,                /* expr_noeq  */
  YYSYMBOL_sprite = 190,                   /* sprite  */
  YYSYMBOL_exprlist = 191,                 /* exprlist  */
  YYSYMBOL_nonemptyexprlist = 192          /* nonemptyexprlist  */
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
#define YYLAST   6038

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  119
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  74
/* YYNRULES -- Number of rules.  */
#define YYNRULES  415
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  814

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   359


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
     112,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   107,     2,
     114,   115,   110,   108,   113,   109,     2,   111,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   116,     2,
     105,     2,   106,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   118,     2,   117,     2,     2,     2,     2,     2,     2,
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
      95,    96,    97,    98,    99,   100,   101,   102,   103,   104
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   350,   350,   352,   358,   365,   366,   367,   368,   369,
     370,   399,   400,   405,   406,   409,   410,   413,   414,   417,
     423,   430,   431,   432,   437,   441,   445,   447,   451,   452,
     453,   460,   461,   462,   463,   464,   465,   466,   467,   468,
     469,   470,   471,   472,   473,   474,   475,   476,   477,   478,
     479,   480,   481,   482,   483,   484,   485,   486,   487,   488,
     489,   490,   491,   492,   493,   494,   495,   496,   497,   498,
     499,   500,   501,   502,   503,   504,   505,   506,   507,   508,
     511,   512,   513,   514,   515,   516,   517,   518,   519,   520,
     521,   522,   523,   524,   525,   526,   527,   528,   529,   530,
     533,   534,   535,   538,   542,   552,   553,   556,   557,   558,
     559,   560,   561,   562,   565,   566,   567,   570,   571,   572,
     573,   574,   575,   576,   577,   578,   579,   580,   581,   582,
     583,   584,   589,   590,   591,   592,   593,   594,   595,   596,
     603,   604,   611,   612,   613,   614,   615,   616,   617,   618,
     621,   624,   629,   633,   639,   644,   647,   652,   656,   662,
     669,   669,   675,   680,   686,   692,   698,   706,   707,   708,
     709,   710,   711,   712,   713,   714,   722,   723,   724,   725,
     726,   727,   728,   731,   731,   733,   734,   735,   736,   737,
     738,   741,   745,   747,   751,   757,   761,   765,   769,   776,
     780,   782,   783,   784,   790,   791,   792,   795,   797,   799,
     801,   803,   805,   807,   809,   813,   817,   819,   823,   825,
     826,   830,   836,   843,   844,   847,   848,   852,   858,   865,
     866,   871,   872,   873,   874,   875,   876,   881,   882,   883,
     884,   885,   886,   887,   893,   898,   899,   900,   901,   902,
     905,   906,   912,   913,   914,   915,   918,   919,   923,   924,
     925,   926,   927,   930,   931,   932,   933,   936,   938,   939,
     942,   943,   946,   951,   952,   957,   958,   963,   964,   965,
     967,   969,   971,   973,   975,   977,   979,   981,   984,   985,
     986,   987,   990,   991,   994,   999,  1002,  1007,  1013,  1014,
    1015,  1016,  1019,  1020,  1021,  1022,  1023,  1026,  1028,  1029,
    1030,  1031,  1032,  1033,  1034,  1035,  1036,  1037,  1041,  1042,
    1043,  1044,  1045,  1046,  1047,  1048,  1049,  1050,  1053,  1053,
    1055,  1056,  1059,  1060,  1061,  1062,  1063,  1064,  1067,  1068,
    1069,  1075,  1079,  1082,  1087,  1088,  1089,  1090,  1091,  1094,
    1095,  1098,  1099,  1103,  1104,  1105,  1106,  1107,  1108,  1109,
    1110,  1111,  1112,  1113,  1114,  1115,  1116,  1117,  1118,  1119,
    1120,  1121,  1128,  1129,  1130,  1131,  1132,  1133,  1134,  1135,
    1136,  1137,  1138,  1139,  1140,  1141,  1142,  1143,  1144,  1145,
    1146,  1149,  1150,  1151,  1152,  1153,  1154,  1155,  1156,  1157,
    1158,  1159,  1160,  1161,  1162,  1163,  1164,  1165,  1166,  1169,
    1170,  1172,  1175,  1176,  1179,  1183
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
  "tNUMBER", "tTHE", "tTIME", "tXTRAS", "tCASTLIBS", "tMEMBERS", "tSOUND",
  "tSPRITE", "tINTERSECTS", "tWITHIN", "tTELL", "tPROPERTY", "tON",
  "tMETHOD", "tENDIF", "tENDREPEAT", "tENDTELL", "tASSERTERROR", "tDOT",
  "tINDEX", "tREFPAREN", "tRANGE", "tCMDTHE", "tCASE", "tCASEOF",
  "tCASELABEL", "tOTHERWISE", "tENDCASE", "'<'", "'>'", "'&'", "'+'",
  "'-'", "'*'", "'/'", "'\\n'", "','", "'('", "')'", "':'", "']'", "'['",
  "$accept", "script", "scriptpartlist", "scriptpart", "macro", "factory",
  "method", "methodlist", "nonemptymethodlist", "methodlistline",
  "handler", "endargdef", "CMDID", "ID", "idlist", "nonemptyidlist",
  "stmt", "stmt_insideif", "stmtoneliner", "proc", "cmdargs",
  "trailingcomma", "frameargs", "asgn", "to", "definevars", "ifstmt",
  "ifelsestmt", "endif", "case", "caselist", "otherwise", "loop", "tell",
  "when", "stmtlist", "nonemptystmtlist", "stmtlistline",
  "stmtlist_insideif", "nonemptystmtlist_insideif",
  "stmtlistline_insideif", "simpleexpr_nounarymath", "primary", "dotbase",
  "dotted", "dotargs", "cmdbase", "cmddotted", "var", "varorchunk",
  "varorthe", "chunk", "chunktype", "object", "refargs", "the", "theobj",
  "menu", "thedatetime", "thenumberof", "inof", "writablethe",
  "writabletheobj", "list", "proplist", "proppair", "unarymath",
  "simpleexpr", "expr", "expr_nounarymath", "expr_noeq", "sprite",
  "exprlist", "nonemptyexprlist", YY_NULLPTR
  };
  return yy_sname[yysymbol];
}
#endif

#define YYPACT_NINF (-659)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-354)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    4322,  -659,  4969,  -659,  -659,  -659,  -659,  -659,  -659,  3884,
    -659,    12,  -659,  4969,  2964,  3884,  3079,  -659,  -659,  4969,
    1124,  -659,    21,  -659,  -659,  3194,    90,  3999,  -659,   -82,
    -659,  -659,  4969,  3194,  2964,  4969,  -659,  -659,  -659,  -659,
    -659,  -659,  -659,  -659,  -659,  -659,  -659,  -659,  -659,  -659,
    -659,  -659,  -659,  -659,  -659,  -659,  -659,  -659,  -659,  -659,
    -659,  -659,  -659,  3079,  4969,  4969,   -55,  4847,  4969,  3079,
    -659,  3079,   113,  4322,  -659,  -659,  -659,  -659,  1814,  -659,
    -659,  -659,  -659,  -659,  -659,  -659,  -659,  -659,  -659,  -659,
    -659,   139,   -38,  -659,  -659,  -659,  -659,  -659,  -659,  -659,
    -659,  -659,  -659,  -659,  -659,  -659,  -659,  -659,  -659,  -659,
    -659,  -659,  -659,  -659,  -659,  -659,  -659,   102,  -659,  -659,
    -659,  -659,  -659,  -659,  3309,  3309,  3309,  3309,  3079,  3079,
    3079,  3079,  5055,  3079,  2044,   -19,  -659,   154,   -50,  -659,
      15,  -659,   -21,    34,  -659,  -659,    37,     3,  3309,  3309,
    3079,  3079,  3424,  5141,  3079,  3424,  3424,  2159,    41,    49,
    -659,   156,   171,  -659,  -659,  -659,  -659,  -659,  -659,  -659,
    1239,  -659,    38,    50,  3824,  4969,    45,  -659,   703,    51,
      53,  1354,  4969,  3079,  4969,    56,   111,    56,  -659,  -659,
      57,    62,  1469,    63,    69,    75,   469,    78,  4969,  -659,
    -659,    91,  5821,  5478,  -659,  -659,  3079,  2274,    79,  1584,
     197,  3079,  3079,  -659,  -659,  4969,  2389,  -659,    94,  -659,
     151,  -659,   190,  -659,  -659,   911,  5201,  5223,  5245,   200,
    -659,  5491,   103,   121,   137,   143,   144,    -5,    -3,  -659,
    5888,   146,   178,  2274,  2504,   288,  3079,  -659,   186,  -659,
    -659,   192,  -659,   194,  -659,  4969,  -659,  -659,  1699,  5888,
    -659,    93,   160,   169,   175,   176,   271,   279,  5789,  5804,
    -659,  -659,  -659,  3769,  5452,   199,  -659,   202,  -659,   286,
    3079,  3079,  3079,  3079,  3079,  3079,  3079,  3079,  3079,  3079,
    3079,  3079,  3079,  3079,  3079,  3079,  3079,  3079,  -659,  -659,
    5562,  -659,  -659,   205,  -659,  4108,    80,  -659,   207,  -659,
     208,  -659,   209,  -659,  3884,  3884,  3884,    47,   771,    95,
    -659,  -659,  3079,  3079,   210,    22,   218,  -659,  3079,   219,
    -659,   222,  -659,   223,  -659,   226,  4847,  4427,   227,  -659,
      81,  2619,  3079,   228,  -659,  5601,  -659,  -659,   234,   229,
    -659,   251,  3939,  5669,  -659,  -659,  5465,   334,   335,   337,
    3424,  3079,  3424,  3079,  3424,  3079,  3424,  3079,  -659,  -659,
    -659,  -659,   -14,  -659,  3079,  3079,  3079,  3079,  -659,  3079,
    3539,  -659,  -659,  3079,  -659,  -659,  3769,   234,   257,  5335,
    -659,  -659,  -659,  -659,   331,  5901,  -659,  -659,  -659,  -659,
    -659,  -659,  -659,  -659,  -659,  -659,  1929,  3654,  3424,  3424,
    5575,  2734,  -659,  -659,  3079,   -11,   -11,   -11,   -11,  4263,
    4263,  -659,   119,   -11,   -11,   -11,   -11,   119,    -9,    -9,
    -659,  -659,   234,  3079,  3079,  3079,  3079,  3079,  3079,  3079,
    3079,  3079,  3079,  3079,  3079,  3079,  3079,  3079,  3079,  3079,
    3079,  -659,  -659,   249,  4742,   344,   256,  4427,  -659,  -659,
    -659,   259,    82,    83,  -659,   260,    85,   262,    86,  3079,
    3079,   263,  4427,  2619,  5682,   786,    22,  4969,  4969,  -659,
    -659,  -659,    22,  -659,  -659,  5695,  -659,  -659,  -659,  4427,
    -659,  -659,  -659,   270,  4427,  -659,  -659,   264,  4427,  3079,
    3079,  -659,  3079,  3079,   330,  -659,  5708,  -659,  -659,  3079,
     265,  -659,  2274,  3079,  -659,  -659,  2849,  3424,  3424,  3424,
    -659,  4049,  -659,  5268,  -659,  5290,  -659,  5312,  -659,  -659,
    3424,  5888,  5888,  5888,  5888,  5888,  -659,  5888,  5888,  5588,
     267,  2274,  3079,  -659,  3079,   -14,   -14,   -14,   -14,  3424,
    -659,  3424,   -14,  -659,  -659,   347,  3424,  3424,  -659,  -659,
    -659,  -659,  -659,  -659,  3079,   268,  -659,   234,  5888,  -659,
     -11,   -11,   -11,   -11,  4263,  4263,  -659,   119,   -11,   -11,
     -11,   -11,   119,    -9,    -9,  -659,  -659,   234,  4742,  -659,
    -659,    -6,  4742,  -659,  4532,  4427,  -659,  -659,   272,  -659,
    -659,   273,  -659,  -659,   274,  -659,   869,  4910,  4427,   287,
    -659,  -659,   275,  -659,  -659,   180,  4969,  -659,  -659,   296,
     278,  -659,  4427,   382,  -659,  5914,  -659,   357,  5914,  5914,
    3079,  -659,   105,  -659,  -659,  5357,  -659,   234,  -659,  -659,
    -659,  3424,  3424,  3424,  3424,  -659,  3079,   277,  -659,  -659,
    5379,  5888,  3424,  3424,  3424,  3424,  -659,   363,   322,  3424,
    -659,  -659,   234,  -659,   281,  -659,   306,  4637,   289,  -659,
    -659,  4742,  -659,  -659,  -659,  -659,  -659,   298,  4427,   361,
    3079,   307,   299,  -659,  -659,    88,   303,  -659,   391,  4969,
    3079,  3079,  3079,  3079,  3079,  3079,  3079,  3079,  3079,  3079,
    3079,  3079,  3079,  3079,  3079,  3079,   343,  5776,  3079,  4213,
    -659,   313,  -659,   304,  -659,  -659,  -659,  -659,   234,  -659,
    -659,  -659,  -659,  -659,  -659,   348,  3424,  -659,  -659,   305,
    -659,  -659,  4742,  -659,  -659,   306,  4427,   349,  3079,   883,
     310,  -659,   328,  4427,  -659,  4969,   188,   115,   115,   115,
    5927,  5927,  -659,   134,   115,   115,   115,   115,   134,    -4,
      -4,  -659,  -659,  3079,  -659,    -8,  4427,  -659,   332,  -659,
     327,  3424,  -659,   306,  -659,   351,   333,   981,   336,  4427,
    -659,  4427,  -659,   196,  -659,  5914,  4427,  -659,  -659,  -659,
    -659,  -659,   339,  -659,   340,  4427,  4427,   366,  -659,  -659,
    -659,  -659,  4427,   377,   379,   341,   381,   365,   372,  -659,
     373,  -659,  -659,  -659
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
      53,    78,    71,     0,   412,   267,   250,     0,   251,   248,
       0,   249,     0,     0,   136,   103,     0,   101,    66,    75,
      45,    60,     0,    71,    70,     0,     0,     0,     0,     0,
     351,   231,   232,   234,   235,   236,   300,   301,   352,   353,
     160,   354,   251,     0,     0,   100,     0,   138,     0,     0,
       0,   160,     0,     0,    71,   251,   248,     0,   271,   218,
       0,     0,   160,     0,     0,     0,     0,     0,   100,   106,
     146,   260,     0,     0,     1,     4,     0,     0,     0,   160,
       0,     0,     0,   147,    10,     0,     0,   275,   294,   273,
     294,   277,   294,   278,   294,     0,     0,     0,     0,    52,
     247,     0,   237,   238,   240,   239,     0,   267,     0,   341,
     414,     0,   413,     0,     0,     0,     0,   148,     0,   142,
     137,     0,   134,     0,   185,   102,   292,   293,   162,   163,
     233,    32,    33,    34,    55,    68,    62,   247,   411,     0,
     349,   350,   155,   248,     0,     0,   121,     0,   123,    63,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   161,   151,   372,
     160,   373,   149,     0,   144,     0,     0,   139,     0,   140,
       0,   132,     0,   119,    49,    35,    36,     0,     0,   247,
     183,   184,     0,     0,     0,    17,     0,   129,    76,     0,
     125,     0,   127,     0,   189,     0,     0,   219,     0,   187,
       0,     0,     0,     0,   261,     0,   256,   259,   160,     0,
     117,   263,     0,     0,    30,   295,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   288,   290,
     291,   289,     0,   246,     0,     0,     0,     0,   339,     0,
       0,   340,   338,     0,   245,   241,   248,   160,   252,     0,
     143,   135,   186,   104,    63,   166,   308,   309,   310,   311,
     312,   313,   314,   315,   316,   317,     0,     0,     0,     0,
     160,     0,   122,   124,     0,   364,   365,   362,   363,   366,
     367,   359,   369,   370,   371,   361,   360,   368,   355,   356,
     357,   358,   160,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     161,   153,   145,     0,   225,   191,     0,   219,   141,   133,
     120,   251,   248,     0,   269,   251,     0,   251,     0,     0,
       0,     0,   219,     0,     0,     0,    17,    28,     0,    21,
      22,    13,    18,    19,   130,     0,   126,   128,   190,   219,
     215,   223,   224,     0,   220,   221,   188,     0,   219,    57,
      58,   337,    69,    70,     0,   332,     0,   201,   175,   161,
       0,   118,     0,     0,   265,   176,     0,     0,     0,     0,
     279,     0,   283,     0,   285,     0,   281,     0,   328,   329,
       0,   347,   348,   346,   344,   345,   342,   343,   415,   160,
       0,     0,     0,   254,     0,    40,    51,    54,    79,    57,
     323,    58,    59,   324,   325,   326,    69,    70,   299,   303,
     302,   298,   409,   410,   161,     0,   156,   160,   165,   152,
     383,   384,   381,   382,   385,   386,   378,   388,   389,   390,
     380,   379,   387,   374,   375,   376,   377,   160,   225,   229,
     230,   198,   226,   227,     0,   219,    11,   180,     0,   167,
     181,     0,   169,   182,     0,   171,     0,     0,   219,     0,
     331,   179,     0,   173,    14,     0,   100,    20,   131,     0,
       0,   222,   219,    26,   391,   333,   392,     0,   335,   336,
       0,   177,   204,   257,   264,     0,   296,   160,   274,   272,
     276,     0,     0,     0,     0,   287,   161,     0,   242,   253,
       0,   164,     0,     0,     0,     0,   307,     0,     0,     0,
     305,   306,   160,   158,     0,   154,   198,     0,     0,   192,
     228,   225,   194,    12,   168,   170,   172,     0,   219,     0,
       0,     0,     0,   174,    23,     0,     0,   216,    27,    28,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   219,
     202,     0,   266,     0,   280,   284,   286,   282,   160,   243,
     255,   318,   320,   321,   319,     0,     0,   322,   327,     0,
     157,   193,   225,   196,   199,   198,   219,     0,     0,     0,
       0,   207,     0,   219,   217,    28,     0,   401,   402,   400,
     403,   404,   397,   406,   407,   408,   399,   398,   405,   393,
     394,   395,   396,     0,   178,     0,   219,   206,     0,   297,
       0,     0,   159,   198,   195,     0,     0,     0,     0,   219,
     208,   219,    15,     0,    24,   334,   219,   205,   200,   244,
     304,   197,     0,   213,     0,   219,   219,     0,    16,    25,
     203,   214,   219,     0,     0,     0,     0,     0,     0,   209,
       0,   211,   210,   212
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -659,  -659,  -659,   402,  -659,  -659,  -659,    11,  -659,   -27,
    -659,  -448,     0,     1,   -30,  -659,     2,  -433,   -40,  -659,
     179,  -244,   452,  -659,   301,  -659,  -659,  -659,  -658,  -659,
    -659,  -659,  -659,  -659,  -659,     4,  -659,    -2,  -581,  -659,
    -102,  -121,    10,  -659,    13,  -225,  -659,  -659,   -26,   -47,
    -659,    30,  -659,  -659,    84,  -659,    89,  -167,  -659,  -659,
    -368,  -659,    24,  -659,  -659,   120,  -659,   356,   -10,  -226,
    -144,   -53,  -659,  -108
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,    72,    73,    74,    75,    76,   480,   481,   482,   483,
      77,   117,   118,   135,   146,   147,   492,    80,    81,    82,
     158,   298,   159,    83,   322,    84,    85,    86,   669,    87,
     632,   711,    88,    89,    90,   493,   494,   495,   591,   592,
     593,   160,   161,   137,   162,   347,    91,    92,   139,   463,
     187,   163,   372,   164,   217,   165,   558,   559,   166,   167,
     530,   188,   504,   141,   238,   239,   168,   169,   240,   300,
     625,   171,   241,   348
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      78,   186,    79,   119,   170,   195,   174,   666,   731,   212,
     178,   528,   667,   142,   145,   181,   248,   529,   384,   136,
     175,   590,   138,   192,   170,   136,   242,   200,   172,   615,
     189,   477,   395,   190,   197,   251,   145,   136,   253,   140,
     185,   286,   275,   286,   287,   173,   143,   410,   695,   299,
     277,   303,   310,   196,   312,   179,   451,   199,   324,   202,
     299,   203,   247,   326,   329,   145,   198,    78,   209,   201,
     331,   299,   469,    78,   213,    79,   333,   774,   243,   338,
     349,   456,   497,  -268,   598,   668,   601,   604,   299,   742,
     735,   250,   243,   320,   470,   244,   292,   293,   294,   295,
     296,   295,   296,   321,   510,   383,   704,   705,   786,   244,
     380,   379,   478,   204,   381,   791,   255,   301,   225,   226,
     227,   228,   341,   231,   144,   357,   473,   249,   301,   182,
     183,   273,  -330,   230,   479,   237,   387,   299,   342,   301,
     258,   259,  -330,   540,   269,   306,   252,   274,  -270,   254,
     302,   773,   299,   276,   267,   590,   301,   307,  -270,   590,
     539,   278,   304,   311,   396,   313,   565,   695,   340,   325,
     696,   286,   397,   318,   327,   330,   145,   652,   653,   654,
     655,   332,   358,   317,   658,   319,   695,   334,   569,   432,
     339,   350,   457,   498,  -268,   599,   345,   602,   605,   145,
     743,   352,   353,   351,   180,   301,   356,   708,   709,   219,
     221,   223,   191,   193,   214,   215,   354,   710,   386,   374,
     301,   359,   701,   702,   703,   704,   705,   293,   294,   295,
     296,   398,   256,   257,   210,   211,   389,   375,   590,   399,
     400,   746,   702,   703,   704,   705,   402,   404,   401,   245,
     246,  -250,  -250,   376,   403,   405,   393,   208,   368,   377,
     369,   378,   370,   382,   371,   299,  -251,  -251,   466,   468,
     415,   416,   417,   418,   419,   420,   421,   422,   423,   424,
     425,   426,   427,   428,   429,   430,   431,   634,   462,   462,
     462,   383,   684,   215,   388,   647,   490,   783,   390,   590,
     784,   215,   406,   567,   391,    78,   392,   455,   799,   215,
     407,   412,   474,   475,   413,   414,   649,   452,   485,   458,
     459,   460,   476,   664,   136,   136,   136,   461,   465,   467,
     484,   486,   506,   301,   487,   488,    78,    78,   489,   496,
     507,   511,   587,   665,   464,   464,   464,   509,   512,   517,
     518,   521,   519,   523,   541,   525,   627,   527,   628,   629,
     544,   588,   594,   620,   531,   532,   533,   534,   595,   535,
     537,   597,   600,   538,   603,   608,   622,   630,   659,   682,
     633,   237,   648,   663,   674,   675,   676,   683,   706,   686,
     687,   689,   719,   713,   725,   726,   730,   668,   738,   740,
     745,   734,   690,   691,   568,   692,   693,   694,   637,   695,
     736,   741,   696,   697,   698,   744,   763,   768,   729,   769,
     772,   771,   780,   570,   571,   572,   573,   574,   575,   576,
     577,   578,   579,   580,   581,   582,   583,   584,   585,   586,
     781,   776,   789,   792,   788,   793,   626,   626,   796,   626,
     626,   801,   802,   809,    78,   617,   662,    78,   805,   606,
     607,   596,   699,   700,   701,   702,   703,   704,   705,   807,
     335,   808,    78,   810,   770,   205,   609,   811,   119,   616,
     218,   220,   222,   224,   812,   813,   194,   614,   323,    78,
     670,   727,   621,   619,    78,     0,   561,   610,    78,   538,
     536,     0,   623,   635,   224,   224,   336,     0,   260,     0,
     268,   270,   271,     0,   280,   281,   282,   283,   284,   285,
       0,   286,     0,     0,   287,   288,   289,     0,     0,     0,
       0,     0,   650,     0,   651,     0,     0,     0,   718,     0,
       0,     0,     0,     0,     0,     0,   747,   748,   749,   750,
     751,   752,   753,   754,   755,   756,   757,   758,   759,   760,
     761,   762,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   290,   291,   292,   293,   294,   295,
     296,   337,     0,     0,     0,     0,   685,     0,    78,     0,
       0,     0,    78,     0,    78,    78,   672,     0,     0,   673,
     765,     0,     0,     0,     0,     0,     0,     0,    78,     0,
       0,     0,   681,     0,     0,     0,     0,   145,     0,   785,
     707,     0,    78,     0,     0,     0,   688,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   626,   626,   626,
     626,   626,   626,   626,   626,   626,   626,   626,   626,   626,
     626,   626,   626,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    78,     0,   733,
     739,    78,     0,     0,     0,     0,     0,     0,    78,     0,
       0,     0,   737,     0,     0,     0,     0,     0,     0,     0,
     119,     0,     0,     0,     0,     0,     0,   505,     0,     0,
       0,     0,     0,     0,   308,     0,     0,     0,     0,    78,
     626,     0,     0,   767,     0,     0,   520,     0,   522,     0,
     524,     0,   526,     0,     0,     0,     0,     0,   777,     0,
       0,     0,    78,     0,     0,     0,    78,     0,     0,     0,
     775,     0,     0,    78,     0,     0,   119,   782,   280,   281,
     282,   283,   284,   285,     0,   286,     0,     0,   287,   288,
     289,     0,   560,   560,   562,   563,    78,     0,     0,     0,
     787,     0,   471,     0,     0,     0,     0,     0,     0,    78,
       0,    78,     0,   797,     0,   798,    78,   612,     0,     0,
     800,     0,     0,     0,     0,    78,    78,     0,     0,   803,
     804,     0,    78,     0,     0,     0,   806,     0,   290,   291,
     292,   293,   294,   295,   296,   309,   280,   281,   282,   283,
     284,   285,     0,   286,     0,     0,   287,   288,   289,   505,
       0,   280,   281,   282,   283,   284,   285,     0,   286,     0,
       0,   287,   288,   289,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   624,   624,     0,   624,   624,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     677,     0,     0,   638,   639,   640,   290,   291,   292,   293,
     294,   295,   296,   472,   778,     0,   645,     0,     0,     0,
       0,   290,   291,   292,   293,   294,   295,   296,   613,     0,
       0,     0,     0,     0,     0,   656,     0,   657,     0,     0,
       0,     0,   660,   661,   280,   281,   282,   283,   284,   285,
       0,   286,     0,     0,   287,   288,   289,     0,   280,   281,
     282,   283,   284,   285,     0,   286,     0,     0,   287,   288,
     289,     0,   360,     0,     0,     0,     0,     0,   361,     0,
       0,     0,     0,     0,     0,     0,   280,   281,   282,   283,
     284,   285,     0,   286,     0,     0,   287,   288,   289,     0,
       0,     0,     0,     0,   290,   291,   292,   293,   294,   295,
     296,   678,   794,     0,     0,     0,     0,     0,   290,   291,
     292,   293,   294,   295,   296,   779,     0,   714,   715,   716,
     717,     0,     0,     0,     0,     0,     0,     0,   721,   722,
     723,   724,     0,     0,     0,   728,   290,   291,   292,   293,
     294,   295,   296,     0,     0,     0,   280,   281,   282,   283,
     284,   285,     0,   286,     0,     0,   287,   288,   289,     0,
       0,     0,     0,     0,     0,     0,   624,   624,   624,   624,
     624,   624,   624,   624,   624,   624,   624,   624,   624,   624,
     624,   624,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   656,     0,     0,     0,   290,   291,   292,   293,
     294,   295,   296,   795,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   624,
       0,     0,     0,     0,     0,   176,     0,   790,   120,   121,
       1,   122,   123,    93,   124,   125,   148,   149,   126,   127,
      94,    10,    95,    96,    12,    97,    98,    99,   100,    17,
      18,   101,   102,    21,   103,    23,    24,   104,   105,   106,
     107,    28,     0,    30,    31,   108,   109,   110,   111,     0,
       0,     0,     0,     0,     0,   152,     0,    36,    37,     0,
       0,     0,   128,    39,   129,    41,   130,    43,   131,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   153,    58,     0,     0,     0,    59,   154,    61,
      62,   112,   113,   114,   115,     0,     0,     0,   116,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   155,   156,     0,     0,   177,     0,   133,     0,
       0,     0,   134,   120,   121,     1,   122,   123,    93,   124,
     125,   148,   149,   126,   127,    94,    10,    95,    96,    12,
      97,    98,    99,   100,    17,    18,   101,   102,    21,   103,
     279,    24,   104,   105,   106,   107,    28,     0,    30,    31,
     108,   109,   110,   111,   280,   281,   282,   283,   284,   285,
     152,   286,    36,    37,   287,   288,   289,   128,    39,   129,
      41,   130,    43,   131,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,   153,    58,     0,
       0,     0,    59,   154,    61,    62,   112,   113,   114,   115,
       0,     0,     0,   116,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   290,   291,   292,   293,   294,   295,
     296,     0,   297,   133,     0,     0,     0,   134,   120,   121,
       1,   122,   123,    93,   124,   125,   148,   149,   126,   127,
      94,    10,    95,    96,    12,    97,    98,    99,   100,    17,
     314,   101,   102,    21,   103,    23,    24,   104,   105,   106,
     107,    28,     0,    30,    31,   108,   109,   110,   111,   280,
     281,   282,   283,   284,   285,   152,   286,   315,   316,   287,
     288,   289,   128,    39,   129,    41,   130,    43,   131,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   153,    58,     0,     0,     0,    59,   154,    61,
      62,   112,   113,   114,   115,     0,     0,     0,   116,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   290,
     291,   292,   293,   294,   295,   296,     0,   297,   133,     0,
       0,     0,   134,   120,   121,     1,   122,   123,    93,   124,
     125,   148,   149,   126,   127,    94,    10,    95,    96,    12,
      97,    98,    99,   100,    17,    18,   101,   102,    21,   103,
      23,    24,   104,   105,   106,   107,    28,     0,   328,    31,
     108,   109,   110,   111,   280,   281,   282,   283,   284,   285,
     152,   286,    36,    37,   287,   288,   289,   128,    39,   129,
      41,   130,    43,   131,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,   153,    58,     0,
       0,     0,    59,   154,    61,    62,   112,   113,   114,   115,
       0,     0,     0,   116,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   290,   291,   292,   293,   294,   295,
     296,     0,   297,   133,     0,     0,     0,   134,   120,   121,
       1,   122,   123,    93,   124,   125,   148,   149,   126,   127,
      94,    10,    95,    96,    12,    97,    98,    99,   100,    17,
      18,   101,   102,    21,   103,    23,    24,   104,   105,   106,
     107,    28,     0,    30,    31,   108,   109,   110,   111,   280,
     281,   282,   283,   284,   285,   152,   286,    36,    37,   287,
     288,   289,   128,    39,   129,    41,   130,    43,   131,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   153,    58,     0,     0,     0,    59,   154,    61,
      62,   112,   113,   114,   115,     0,     0,     0,   116,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   290,
     291,   292,   293,   294,   295,   296,     0,   297,   133,     0,
       0,     0,   134,   120,   121,     1,   122,   123,    93,   124,
     125,   148,   149,   126,   127,    94,    10,    95,    96,    12,
      97,    98,    99,   100,    17,    18,   101,   102,    21,   103,
     394,    24,   104,   105,   106,   107,    28,     0,    30,    31,
     108,   109,   110,   111,   280,   281,   282,   283,   284,   285,
     152,   286,    36,    37,   287,   288,   289,   128,    39,   129,
      41,   130,    43,   131,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,   153,    58,     0,
       0,     0,    59,   154,    61,    62,   112,   113,   114,   115,
       0,     0,     0,   116,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   290,   291,   292,   293,   294,   295,
     296,     0,     0,   133,     0,     0,     0,   134,   120,   121,
       1,   122,   123,    93,   124,   125,   148,   149,   126,   127,
      94,    10,    95,    96,    12,    97,    98,    99,   100,    17,
      18,   101,   102,    21,   103,    23,    24,   104,   105,   106,
     107,    28,     0,    30,    31,   108,   109,   110,   111,     0,
       0,   206,     0,     0,     0,   152,     0,    36,    37,     0,
       0,     0,   128,    39,   129,    41,   130,    43,   131,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   153,    58,     0,     0,     0,    59,   154,    61,
      62,   112,   113,   114,   115,     0,     0,     0,   116,  -258,
    -258,   207,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   155,   156,     0,     0,     0,     0,   157,     0,
       0,     0,   134,   120,   121,     1,   122,   123,    93,   124,
     125,   148,   149,   126,   127,    94,    10,    95,    96,    12,
      97,    98,    99,   100,    17,    18,   101,   102,    21,   103,
      23,    24,   104,   105,   106,   107,    28,     0,    30,    31,
     108,   109,   110,   111,     0,     0,     0,     0,     0,     0,
     152,     0,    36,    37,     0,     0,     0,   128,   545,   129,
     546,   130,   547,   131,   548,    46,    47,    48,    49,    50,
      51,    52,   549,   550,   551,   552,    56,   153,    58,   553,
     554,   555,   556,   557,    61,    62,   112,   113,   114,   115,
       0,     0,     0,   116,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   155,   156,     0,
       0,     0,     0,   133,     0,     0,     0,   134,   232,   233,
       1,   234,   235,    93,   124,   125,   148,   149,   126,   127,
      94,    10,    95,    96,    12,    97,    98,    99,   100,    17,
      18,   101,   102,    21,   103,    23,    24,   104,   105,   106,
     107,    28,     0,    30,    31,   108,   109,   110,   111,     0,
       0,     0,     0,     0,     0,   152,     0,    36,    37,     0,
       0,     0,   128,    39,   129,    41,   130,    43,   131,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   153,    58,     0,     0,     0,    59,   154,    61,
      62,   112,   113,   114,   115,     0,     0,     0,   116,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   155,   156,     0,     0,     0,     0,   133,     0,
     236,     0,   134,   120,   121,     1,   122,   123,    93,   124,
     125,   148,   149,   126,   127,    94,    10,    95,    96,    12,
      97,    98,    99,   100,    17,    18,   101,   102,    21,   103,
      23,    24,   104,   105,   106,   107,    28,     0,    30,    31,
     108,   109,   110,   111,     0,     0,     0,     0,     0,     0,
     152,     0,    36,    37,     0,     0,     0,   128,    39,   129,
      41,   130,    43,   131,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,   153,    58,     0,
       0,     0,    59,   154,    61,    62,   112,   113,   114,   115,
       0,     0,     0,   116,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   155,   156,     0,
       0,     0,     0,   133,   272,     0,     0,   134,   120,   121,
       1,   122,   123,    93,   124,   125,   148,   149,   126,   127,
      94,    10,    95,    96,    12,    97,    98,    99,   100,    17,
      18,   101,   102,    21,   103,    23,    24,   104,   105,   106,
     107,    28,     0,    30,    31,   108,   109,   110,   111,     0,
       0,     0,     0,     0,     0,   152,     0,    36,    37,     0,
       0,     0,   128,    39,   129,    41,   130,    43,   131,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   153,    58,     0,     0,     0,    59,   154,    61,
      62,   112,   113,   114,   115,     0,     0,     0,   116,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   155,   156,     0,     0,     0,     0,   133,   346,
       0,     0,   134,   120,   121,     1,   122,   123,    93,   124,
     125,   148,   149,   126,   127,    94,    10,    95,    96,    12,
      97,    98,    99,   100,    17,    18,   101,   102,    21,   103,
      23,    24,   104,   105,   106,   107,    28,     0,    30,    31,
     108,   109,   110,   111,     0,     0,     0,     0,     0,     0,
     152,     0,    36,    37,     0,     0,     0,   128,    39,   129,
      41,   130,    43,   131,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,   153,    58,     0,
       0,     0,    59,   154,    61,    62,   112,   113,   114,   115,
       0,     0,     0,   116,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   155,   156,     0,
       0,     0,     0,   133,   355,     0,     0,   134,   120,   121,
       1,   122,   123,    93,   124,   125,   148,   149,   126,   127,
      94,    10,    95,    96,    12,    97,    98,    99,   100,    17,
      18,   101,   102,    21,   103,    23,    24,   104,   105,   106,
     107,    28,     0,    30,    31,   108,   109,   110,   111,     0,
       0,     0,     0,     0,     0,   152,     0,    36,    37,     0,
       0,     0,   128,    39,   129,    41,   130,    43,   131,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   153,    58,     0,     0,     0,    59,   154,    61,
      62,   112,   113,   114,   115,     0,     0,     0,   116,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   155,   156,     0,     0,     0,     0,   133,   385,
       0,     0,   134,   120,   121,     1,   122,   123,    93,   124,
     125,   148,   149,   126,   127,    94,    10,    95,    96,    12,
      97,    98,    99,   100,    17,    18,   101,   102,    21,   103,
      23,    24,   104,   105,   106,   107,    28,     0,    30,    31,
     108,   109,   110,   111,     0,     0,     0,     0,     0,     0,
     152,     0,    36,    37,     0,     0,     0,   128,    39,   129,
      41,   130,    43,   131,    45,    46,    47,    48,    49,    50,
      51,    52,   499,     0,   500,    55,    56,   153,    58,     0,
       0,   501,   502,   503,    61,    62,   112,   113,   114,   115,
       0,     0,     0,   116,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   155,   156,     0,
       0,     0,     0,   133,     0,     0,     0,   134,   120,   121,
       1,   122,   123,    93,   124,   125,   148,   149,   126,   127,
      94,    10,    95,    96,    12,    97,    98,    99,   100,    17,
      18,   101,   102,    21,   103,    23,    24,   104,   105,   106,
     107,    28,     0,    30,    31,   108,   109,   110,   111,     0,
       0,     0,     0,     0,     0,   152,     0,    36,    37,     0,
       0,     0,   128,    39,   129,    41,   130,    43,   131,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   153,    58,     0,     0,     0,    59,   154,    61,
      62,   112,   113,   114,   115,     0,     0,     0,   116,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   155,   156,     0,     0,     0,     0,   133,   566,
       0,     0,   134,   120,   121,     1,   122,   123,    93,   124,
     125,   148,   149,   126,   127,    94,    10,    95,    96,    12,
      97,    98,    99,   100,    17,    18,   101,   102,    21,   103,
      23,    24,   104,   105,   106,   107,    28,     0,    30,    31,
     108,   109,   110,   111,     0,     0,     0,     0,     0,     0,
     152,     0,    36,    37,     0,     0,     0,   128,    39,   129,
      41,   130,    43,   131,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,   153,    58,     0,
       0,     0,    59,   154,    61,    62,   112,   113,   114,   115,
       0,     0,     0,   116,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   155,   156,     0,
       0,     0,     0,   133,   636,     0,     0,   134,   120,   121,
       1,   122,   123,    93,   124,   125,   148,   149,   126,   127,
      94,    10,    95,    96,   150,    97,    98,    99,   100,    17,
      18,   101,   102,   151,   103,    23,    24,   104,   105,   106,
     107,    28,     0,    30,    31,   108,   109,   110,   111,     0,
       0,     0,     0,     0,     0,   152,     0,    36,    37,     0,
       0,     0,   128,    39,   129,    41,   130,    43,   131,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   153,    58,     0,     0,     0,    59,   154,    61,
      62,   112,   113,   114,   115,     0,     0,     0,   116,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   155,   156,     0,     0,     0,     0,   157,     0,
       0,     0,   134,   120,   121,     1,   122,   123,    93,   124,
     125,   148,   149,   126,   127,    94,    10,    95,    96,    12,
      97,    98,    99,   100,    17,    18,   101,   102,    21,   103,
      23,    24,   104,   105,   106,   107,    28,     0,    30,    31,
     108,   109,   110,   111,     0,     0,     0,     0,     0,     0,
     152,     0,    36,    37,     0,     0,     0,   128,    39,   129,
      41,   130,    43,   131,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,   153,    58,     0,
       0,     0,    59,   154,    61,    62,   112,   113,   114,   115,
       0,     0,     0,   116,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   155,   156,     0,
       0,     0,     0,   133,     0,     0,     0,   134,   120,   121,
       1,   122,   123,    93,   124,   125,   148,   149,   126,   127,
      94,    10,    95,    96,    12,    97,    98,    99,   100,    17,
      18,   101,   102,    21,   103,    23,    24,   104,   105,   106,
     107,    28,     0,    30,    31,   108,   109,   110,   111,     0,
       0,     0,     0,     0,     0,   152,     0,    36,    37,     0,
       0,     0,   128,    39,   129,    41,   130,    43,   131,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   153,    58,     0,     0,     0,    59,   154,    61,
      62,   112,   113,   114,   115,     0,     0,     0,   116,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   155,   156,     0,     0,     0,     0,   157,     0,
       0,     0,   134,   120,   121,     1,   122,   123,    93,   124,
     125,   148,   149,   126,   127,    94,    10,    95,    96,    12,
      97,    98,    99,   100,    17,    18,   101,   102,    21,   103,
      23,    24,   104,   105,   106,   107,    28,     0,    30,    31,
     108,   109,   110,   111,     0,     0,     0,     0,     0,     0,
     152,     0,    36,    37,     0,     0,     0,   128,    39,   129,
      41,   130,    43,   131,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,   153,    58,     0,
       0,     0,    59,    60,    61,    62,   112,   113,   114,   115,
       0,     0,     0,   116,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   155,   156,     0,
       0,     0,     0,   216,     0,     0,     0,   134,   120,   121,
       1,   122,   123,    93,   124,   125,   148,   149,   126,   127,
      94,    10,    95,    96,    12,    97,    98,    99,   100,    17,
      18,   101,   102,    21,   103,    23,    24,   104,   105,   106,
     107,    28,     0,    30,    31,   108,   109,   110,   111,     0,
       0,     0,     0,     0,     0,   152,     0,    36,    37,     0,
       0,     0,   128,    39,   129,    41,   130,    43,   131,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   153,    58,     0,     0,     0,    59,    60,    61,
      62,   112,   113,   114,   115,     0,     0,     0,   116,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   155,   156,     0,     0,     0,     0,   133,     0,
       0,     0,   134,   232,   233,     1,   234,   235,    93,   124,
     125,   148,   149,   126,   127,    94,    10,    95,    96,    12,
      97,    98,    99,   100,    17,    18,   101,   102,    21,   103,
      23,    24,   104,   105,   106,   107,    28,     0,    30,    31,
     108,   109,   110,   111,     0,     0,     0,     0,     0,     0,
     152,     0,    36,    37,     0,     0,     0,   128,    39,   129,
      41,   130,    43,   131,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,   153,    58,     0,
       0,     0,    59,   154,    61,    62,   112,   113,   114,   115,
       0,     0,     0,   116,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   155,   156,     0,
       0,     0,     0,   133,     0,     0,     0,   134,   120,   121,
       1,   122,   123,    93,   124,   125,   148,   149,   126,   127,
      94,    10,    95,    96,    12,    97,    98,    99,   100,    17,
      18,   101,   102,    21,   103,    23,    24,   104,   105,   106,
     107,    28,     0,    30,    31,   108,   109,   110,   111,     0,
       0,     0,     0,     0,     0,   152,     0,    36,    37,     0,
       0,     0,   128,    39,   129,    41,   130,    43,   131,    45,
      46,    47,    48,    49,    50,    51,    52,   549,     0,   551,
      55,    56,   153,    58,     0,     0,     0,   556,   557,    61,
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
       0,     0,    59,   154,    61,    62,   112,   113,   114,   115,
     305,     0,     0,   116,     0,     0,     0,     0,     0,   280,
     281,   282,   283,   284,   285,     0,   286,     0,     0,   287,
     288,   289,     0,   133,     0,     0,     0,   134,   120,   121,
       1,   122,   123,    93,   124,   125,     5,     6,   126,   127,
      94,    10,    95,    96,    12,    97,    98,    99,   100,    17,
      18,   101,   102,    21,   103,    23,    24,   104,   105,   106,
     107,    28,     0,    30,    31,   108,   109,   110,   111,   290,
     291,   292,   293,   294,   295,   296,     0,    36,    37,     0,
       0,     0,   128,    39,   129,    41,   130,    43,   131,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   132,    58,     0,     0,     0,    59,    60,    61,
      62,   112,   113,   114,   115,     0,     0,     0,   116,     0,
       0,     0,     0,     0,   280,   281,   282,   283,   284,   285,
       0,   286,     0,     0,   287,   288,   289,     0,   133,     0,
       0,     0,   134,   120,   121,     1,   122,   123,    93,     3,
       4,     5,     6,     7,     8,    94,    10,    95,    96,    12,
      97,    98,    99,   100,    17,    18,   101,   102,    21,   103,
      23,    24,   104,   105,   106,   107,    28,   513,    30,    31,
     108,   109,   110,   111,   290,   291,   292,   293,   294,   295,
     296,     0,    36,    37,     0,     0,   514,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,   184,    58,     0,
     641,     0,    59,    60,    61,    62,   112,   113,   114,   115,
       0,     0,     0,   116,   280,   281,   282,   283,   284,   285,
       0,   286,     0,     0,   287,   288,   289,     0,     0,   453,
       0,     0,     0,   133,     1,     0,     0,   134,     3,     4,
       5,     6,     7,     8,     9,    10,     0,    11,    12,    13,
      14,    15,    16,    17,    18,     0,    20,    21,    22,    23,
      24,    25,    26,    27,     0,    28,    29,    30,    31,     0,
      33,    34,    35,     0,   290,   291,   292,   293,   294,   295,
     296,    36,    37,     0,     0,     0,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,     0,    54,    55,    56,    57,    58,     0,     0,
       0,    59,    60,    61,    62,    63,    64,     0,     0,    66,
       0,     0,    67,     0,     0,     0,     0,    68,    69,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     1,
     454,     0,    71,     3,     4,     5,     6,     7,     8,     9,
      10,     0,    11,    12,    13,    14,    15,    16,    17,    18,
       0,    20,    21,    22,    23,    24,    25,    26,    27,     0,
      28,    29,    30,    31,     0,    33,    34,    35,     0,     0,
       0,     0,     0,     0,     0,     0,    36,    37,     0,     0,
       0,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    53,     0,    54,    55,
      56,    57,    58,     0,     0,     0,    59,    60,    61,    62,
      63,    64,     0,     0,    66,     0,     0,    67,   280,   281,
     282,   283,    68,    69,     0,   286,     0,     0,   287,   288,
     289,     0,     0,     0,     0,   491,     0,    71,     1,   766,
       0,     2,     3,     4,     5,     6,     7,     8,     9,    10,
       0,    11,    12,    13,    14,    15,    16,    17,    18,    19,
      20,    21,    22,    23,    24,    25,    26,    27,     0,    28,
      29,    30,    31,    32,    33,    34,    35,     0,   290,   291,
     292,   293,   294,   295,   296,    36,    37,     0,     0,     0,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    53,     0,    54,    55,    56,
      57,    58,     0,     0,     0,    59,    60,    61,    62,    63,
      64,    65,     0,    66,     0,     0,    67,     0,     0,     0,
       0,    68,    69,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     1,    70,     0,    71,     3,     4,     5,
       6,     7,     8,     9,    10,     0,    11,    12,    13,    14,
      15,    16,    17,    18,     0,    20,    21,    22,    23,    24,
      25,    26,    27,     0,    28,    29,    30,    31,     0,    33,
      34,    35,     0,     0,     0,     0,     0,     0,     0,     0,
      36,    37,     0,     0,     0,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      53,     0,    54,    55,    56,    57,    58,     0,     0,     0,
      59,    60,    61,    62,    63,    64,     0,     0,    66,     0,
       0,    67,     0,     0,     0,     0,    68,    69,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     1,   491,
       0,    71,     3,     4,     5,     6,     7,     8,     9,    10,
       0,    11,    12,    13,    14,    15,    16,    17,    18,     0,
      20,    21,    22,    23,    24,    25,    26,    27,     0,    28,
      29,    30,    31,     0,    33,    34,    35,     0,     0,     0,
       0,     0,     0,     0,     0,    36,    37,     0,     0,     0,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    53,     0,    54,    55,    56,
      57,    58,     0,     0,     0,    59,    60,    61,    62,    63,
      64,     0,     0,    66,     0,     0,    67,     0,     0,     0,
       0,    68,    69,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     1,   671,     0,    71,     3,     4,     5,
       6,     7,     8,     9,    10,     0,    11,    12,    13,    14,
      15,    16,    17,    18,     0,    20,    21,    22,    23,    24,
      25,    26,    27,     0,    28,    29,    30,    31,     0,    33,
      34,    35,     0,     0,     0,     0,     0,     0,     0,     0,
      36,    37,     0,     0,     0,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      53,     0,    54,    55,    56,    57,    58,     0,     0,     0,
      59,    60,    61,    62,    63,    64,     0,     0,    66,     0,
       0,    67,     0,     0,     0,     0,    68,    69,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     1,   732,
       0,    71,     3,     4,     5,     6,     7,     8,     9,    10,
       0,    11,    12,    13,    14,    15,    16,    17,    18,     0,
      20,    21,    22,    23,    24,    25,    26,    27,     0,    28,
      29,    30,    31,     0,    33,    34,    35,     0,     0,     0,
       0,     0,     0,     0,     0,    36,    37,     0,     0,     0,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    53,     0,    54,    55,    56,
      57,    58,     0,     0,     0,    59,    60,    61,    62,    63,
      64,     0,     0,     0,     0,     0,    67,     0,     0,     0,
       0,    68,    69,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     1,   589,     0,    71,     3,     4,     5,
       6,     7,     8,     9,    10,     0,    11,    12,    13,    14,
      15,     0,    17,    18,     0,    20,    21,    22,    23,    24,
      25,   105,    27,     0,    28,     0,    30,    31,     0,    33,
      34,    35,     0,     0,     0,     0,     0,     0,     0,     0,
      36,    37,     0,     0,     0,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      53,     0,    54,    55,    56,    57,    58,   679,     0,     0,
      59,    60,    61,    62,     0,    64,     0,     0,     0,     0,
       0,    67,     0,     0,     0,     0,    68,   680,     0,     0,
       0,     0,     0,     0,     0,   280,   281,   282,   283,   284,
     285,    71,   286,     0,     0,   287,   288,   289,     0,     0,
       0,     0,     0,     0,     0,     1,     0,     0,    93,     3,
       4,     5,     6,     7,     8,    94,    10,    95,    96,    12,
      97,    98,    99,   100,    17,    18,   101,   102,    21,   103,
      23,    24,   104,   105,   106,   107,    28,     0,    30,    31,
     108,   109,   110,   111,     0,   290,   291,   292,   293,   294,
     295,   296,    36,    37,     0,     0,     0,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,    57,    58,     0,
       0,     0,    59,    60,    61,    62,   112,   113,   114,   115,
       0,     1,     0,   116,    93,     3,     4,     5,     6,     7,
       8,    94,    10,    95,    96,    12,    97,    98,    99,   100,
      17,    18,   101,   102,    21,   103,    23,    24,   104,   105,
     106,   107,    28,     0,    30,    31,   108,   109,   110,   111,
       0,     0,     0,     0,     0,     0,     0,     0,    36,    37,
       0,     0,     0,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,   229,    53,     0,
      54,    55,    56,    57,    58,     0,     0,     0,    59,    60,
      61,    62,   112,   113,   114,   115,     0,     1,     0,   116,
      93,     3,     4,     5,     6,     7,     8,    94,    10,    95,
      96,    12,    97,    98,    99,   100,    17,    18,   101,   102,
      21,   103,    23,    24,   104,   105,   106,   107,    28,     0,
      30,    31,   108,   109,   110,   111,     0,     0,     0,     0,
       0,     0,     0,     0,    36,    37,     0,     0,     0,    38,
      39,    40,    41,    42,    43,    44,    45,   261,   262,   263,
     264,   265,    51,   229,    53,     0,    54,    55,   266,    57,
      58,     0,     0,     0,    59,    60,    61,    62,   112,   113,
     114,   115,   362,     0,     0,   116,     0,     0,   363,     0,
       0,     0,     0,     0,     0,     0,   280,   281,   282,   283,
     284,   285,     0,   286,   364,     0,   287,   288,   289,     0,
     365,     0,     0,     0,     0,     0,     0,     0,   280,   281,
     282,   283,   284,   285,     0,   286,   366,     0,   287,   288,
     289,     0,   367,     0,     0,     0,     0,     0,     0,     0,
     280,   281,   282,   283,   284,   285,     0,   286,     0,   642,
     287,   288,   289,     0,     0,     0,   290,   291,   292,   293,
     294,   295,   296,   280,   281,   282,   283,   284,   285,     0,
     286,   643,     0,   287,   288,   289,     0,     0,   290,   291,
     292,   293,   294,   295,   296,   280,   281,   282,   283,   284,
     285,     0,   286,   644,     0,   287,   288,   289,     0,     0,
     290,   291,   292,   293,   294,   295,   296,   280,   281,   282,
     283,   284,   285,     0,   286,     0,     0,   287,   288,   289,
       0,     0,     0,   290,   291,   292,   293,   294,   295,   296,
     280,   281,   282,   283,   284,   285,     0,   286,     0,     0,
     287,   288,   289,     0,     0,   290,   291,   292,   293,   294,
     295,   296,   280,   281,   282,   283,   284,   285,     0,   286,
       0,     0,   287,   288,   289,     0,     0,   290,   291,   292,
     293,   294,   295,   296,   280,   281,   282,   283,   284,   285,
       0,   286,     0,   542,   287,   288,   289,     0,     0,     0,
     290,   291,   292,   293,   294,   295,   296,     0,     0,     0,
       0,     0,   543,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   290,   291,   292,   293,   294,   295,   296,     0,
       0,     0,     0,     0,   712,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   290,   291,   292,   293,   294,   295,
     296,     0,     0,     0,     0,     0,   720,   280,   281,   282,
     283,   284,   285,     0,   286,     0,     0,   287,   288,   289,
     280,   281,   282,   283,   284,   285,     0,   286,     0,     0,
     287,   288,   289,   280,   281,   282,   283,   284,   285,     0,
     286,     0,     0,   287,   288,   289,   280,   281,   282,   283,
     284,   285,     0,   286,     0,     0,   287,   288,   289,     0,
       0,     0,     0,     0,     0,     0,     0,   290,   291,   292,
     293,   294,   295,   296,     0,   411,     0,   373,     0,     0,
     290,   291,   292,   293,   294,   295,   296,     0,   516,     0,
     373,     0,     0,   290,   291,   292,   293,   294,   295,   296,
       0,     0,     0,   344,     0,     0,   290,   291,   292,   293,
     294,   295,   296,     0,     0,     0,   373,   433,   434,   435,
     436,   437,   438,     0,   439,     0,     0,   440,   441,   442,
     433,   434,   435,   436,   437,   438,     0,   439,     0,     0,
     440,   441,   442,   433,   434,   435,   436,   437,   438,     0,
     439,     0,     0,   440,   441,   442,   280,   281,   282,   283,
     284,   285,     0,   286,     0,     0,   287,   288,   289,     0,
       0,     0,     0,     0,     0,     0,     0,   443,   444,   445,
     446,   447,   448,   449,     0,   450,     0,     0,     0,     0,
     443,   444,   445,   446,   447,   448,   449,     0,   564,     0,
       0,     0,     0,   443,   444,   445,   446,   447,   448,   449,
       0,   646,     0,     0,     0,     0,   290,   291,   292,   293,
     294,   295,   296,   508,   280,   281,   282,   283,   284,   285,
       0,   286,     0,     0,   287,   288,   289,   280,   281,   282,
     283,   284,   285,     0,   286,     0,     0,   287,   288,   289,
     280,   281,   282,   283,   284,   285,     0,   286,     0,     0,
     287,   288,   289,   280,   281,   282,   283,   284,   285,     0,
     286,     0,     0,   287,   288,   289,     0,     0,     0,     0,
       0,     0,     0,     0,   290,   291,   292,   293,   294,   295,
     296,   515,     0,     0,     0,     0,     0,   290,   291,   292,
     293,   294,   295,   296,   611,     0,     0,     0,     0,     0,
     290,   291,   292,   293,   294,   295,   296,   618,     0,     0,
       0,     0,     0,   290,   291,   292,   293,   294,   295,   296,
     631,   280,   281,   282,   283,   284,   285,     0,   286,     0,
       0,   287,   288,   289,  -353,  -353,  -353,  -353,  -353,  -353,
       0,  -353,     0,     0,  -353,  -353,  -353,     0,     0,   280,
     281,   282,   283,   284,   285,     0,   286,     0,     0,   287,
     288,   289,     0,     0,     0,     0,   280,   281,   282,   283,
     284,   285,     0,   286,  -353,  -353,   287,   288,   289,     0,
       0,   290,   291,   292,   293,   294,   295,   296,   764,   408,
     409,     0,     0,     0,  -353,  -353,  -353,  -353,  -353,  -353,
    -353,     0,     0,     0,     0,     0,     0,     0,     0,   290,
     291,   292,   293,   294,   295,   296,     0,     0,     0,     0,
       0,     0,   343,     0,     0,     0,   290,   291,   292,   293,
     294,   295,   296,   280,   281,   282,   283,   284,   285,     0,
     286,     0,     0,   287,   288,   289,   433,   434,   435,   436,
     437,   438,     0,   439,     0,     0,   440,   441,   442,   690,
     691,     0,   692,   693,   694,     0,   695,     0,     0,   696,
     697,   698,   690,   691,     0,   692,     0,     0,     0,   695,
       0,     0,   696,   697,   698,     0,     0,     0,     0,     0,
       0,     0,     0,   290,   291,   292,   293,   294,   295,   296,
       0,     0,     0,     0,     0,     0,   443,   444,   445,   446,
     447,   448,   449,     0,     0,     0,     0,     0,     0,   699,
     700,   701,   702,   703,   704,   705,     0,     0,     0,     0,
       0,     0,   699,   700,   701,   702,   703,   704,   705
};

static const yytype_int16 yycheck[] =
{
       0,    27,     0,     2,    14,    35,    16,   588,   666,    47,
      20,    25,    18,     1,    13,    25,     1,    31,   243,     9,
      19,   454,     9,    33,    34,    15,   134,    67,    15,   477,
     112,     9,   258,    32,    64,     1,    35,    27,     1,     9,
      27,    52,     1,    52,    55,    15,    34,   273,    52,   170,
       1,     1,     1,    63,     1,    34,   300,   112,     1,    69,
     181,    71,   112,     1,     1,    64,    65,    67,    78,    68,
       1,   192,    25,    73,   112,    73,     1,   735,    97,     1,
       1,     1,     1,     1,     1,    91,     1,     1,   209,     1,
     671,   112,    97,    37,    47,   114,   107,   108,   109,   110,
     111,   110,   111,    47,   348,   113,   110,   111,   116,   114,
     113,   116,    90,     0,   117,   773,   113,   170,   128,   129,
     130,   131,    31,   133,   112,    31,    31,   112,   181,    39,
      40,   157,    37,   132,   112,   134,   244,   258,    47,   192,
     150,   151,    47,   387,   154,   175,   112,   157,    37,   112,
     112,   732,   273,   112,   153,   588,   209,   112,    47,   592,
     386,   112,   112,   112,    71,   112,   410,    52,   198,   112,
      55,    52,    79,   183,   112,   112,   175,   545,   546,   547,
     548,   112,    31,   182,   552,   184,    52,   112,   432,   297,
     112,   112,   112,   112,   112,   112,   206,   112,   112,   198,
     112,   211,   212,     6,    25,   258,   216,   102,   103,   125,
     126,   127,    33,    34,   112,   113,   215,   112,   244,   116,
     273,    31,   107,   108,   109,   110,   111,   108,   109,   110,
     111,    71,   148,   149,    95,    96,   246,   116,   671,    79,
      71,   689,   108,   109,   110,   111,    71,    71,    79,    95,
      96,    95,    96,   116,    79,    79,   255,    78,    58,   116,
      60,   117,    62,   117,    64,   386,    95,    96,   315,   316,
     280,   281,   282,   283,   284,   285,   286,   287,   288,   289,
     290,   291,   292,   293,   294,   295,   296,   512,   314,   315,
     316,   113,   112,   113,     6,   539,   336,   745,   112,   732,
     112,   113,    31,   411,   112,   305,   112,   305,   112,   113,
      31,   112,   322,   323,   112,    29,   541,   112,   328,   112,
     112,   112,   112,   567,   314,   315,   316,   314,   315,   316,
     112,   112,   342,   386,   112,   112,   336,   337,   112,   112,
     112,   112,   450,   587,   314,   315,   316,   113,    97,    15,
      15,   361,    15,   363,    97,   365,   500,   367,   502,   503,
      29,   112,    18,    93,   374,   375,   376,   377,   112,   379,
     380,   112,   112,   383,   112,   112,   112,    47,    31,    92,
     115,   380,   115,   115,   112,   112,   112,   112,    31,    93,
     112,     9,   115,   637,    31,    73,   115,    91,    37,    92,
       9,   112,    45,    46,   414,    48,    49,    50,   516,    52,
     112,   112,    55,    56,    57,   112,    73,   104,   662,   115,
     115,    73,   112,   433,   434,   435,   436,   437,   438,   439,
     440,   441,   442,   443,   444,   445,   446,   447,   448,   449,
     112,    92,   115,    92,   112,   112,   499,   500,   112,   502,
     503,   112,   112,   112,   454,   482,   564,   457,    92,   469,
     470,   457,   105,   106,   107,   108,   109,   110,   111,    92,
       1,    92,   472,    92,   718,    73,   472,   112,   477,   478,
     124,   125,   126,   127,   112,   112,    34,   476,   187,   489,
     592,   658,   494,   489,   494,    -1,   407,   473,   498,   509,
     380,    -1,   498,   513,   148,   149,    37,    -1,   152,    -1,
     154,   155,   156,    -1,    45,    46,    47,    48,    49,    50,
      -1,    52,    -1,    -1,    55,    56,    57,    -1,    -1,    -1,
      -1,    -1,   542,    -1,   544,    -1,    -1,    -1,   646,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   690,   691,   692,   693,
     694,   695,   696,   697,   698,   699,   700,   701,   702,   703,
     704,   705,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   105,   106,   107,   108,   109,   110,
     111,   112,    -1,    -1,    -1,    -1,   616,    -1,   588,    -1,
      -1,    -1,   592,    -1,   594,   595,   594,    -1,    -1,   595,
     708,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   608,    -1,
      -1,    -1,   608,    -1,    -1,    -1,    -1,   616,    -1,   763,
     630,    -1,   622,    -1,    -1,    -1,   622,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   690,   691,   692,
     693,   694,   695,   696,   697,   698,   699,   700,   701,   702,
     703,   704,   705,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   667,    -1,   667,
     680,   671,    -1,    -1,    -1,    -1,    -1,    -1,   678,    -1,
      -1,    -1,   678,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     689,    -1,    -1,    -1,    -1,    -1,    -1,   341,    -1,    -1,
      -1,    -1,    -1,    -1,     1,    -1,    -1,    -1,    -1,   709,
     763,    -1,    -1,   709,    -1,    -1,   360,    -1,   362,    -1,
     364,    -1,   366,    -1,    -1,    -1,    -1,    -1,   738,    -1,
      -1,    -1,   732,    -1,    -1,    -1,   736,    -1,    -1,    -1,
     736,    -1,    -1,   743,    -1,    -1,   745,   743,    45,    46,
      47,    48,    49,    50,    -1,    52,    -1,    -1,    55,    56,
      57,    -1,   406,   407,   408,   409,   766,    -1,    -1,    -1,
     766,    -1,     1,    -1,    -1,    -1,    -1,    -1,    -1,   779,
      -1,   781,    -1,   779,    -1,   781,   786,     1,    -1,    -1,
     786,    -1,    -1,    -1,    -1,   795,   796,    -1,    -1,   795,
     796,    -1,   802,    -1,    -1,    -1,   802,    -1,   105,   106,
     107,   108,   109,   110,   111,   112,    45,    46,    47,    48,
      49,    50,    -1,    52,    -1,    -1,    55,    56,    57,   473,
      -1,    45,    46,    47,    48,    49,    50,    -1,    52,    -1,
      -1,    55,    56,    57,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   499,   500,    -1,   502,   503,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
       1,    -1,    -1,   517,   518,   519,   105,   106,   107,   108,
     109,   110,   111,   112,     1,    -1,   530,    -1,    -1,    -1,
      -1,   105,   106,   107,   108,   109,   110,   111,   112,    -1,
      -1,    -1,    -1,    -1,    -1,   549,    -1,   551,    -1,    -1,
      -1,    -1,   556,   557,    45,    46,    47,    48,    49,    50,
      -1,    52,    -1,    -1,    55,    56,    57,    -1,    45,    46,
      47,    48,    49,    50,    -1,    52,    -1,    -1,    55,    56,
      57,    -1,    31,    -1,    -1,    -1,    -1,    -1,    37,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    45,    46,    47,    48,
      49,    50,    -1,    52,    -1,    -1,    55,    56,    57,    -1,
      -1,    -1,    -1,    -1,   105,   106,   107,   108,   109,   110,
     111,   112,     1,    -1,    -1,    -1,    -1,    -1,   105,   106,
     107,   108,   109,   110,   111,   112,    -1,   641,   642,   643,
     644,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   652,   653,
     654,   655,    -1,    -1,    -1,   659,   105,   106,   107,   108,
     109,   110,   111,    -1,    -1,    -1,    45,    46,    47,    48,
      49,    50,    -1,    52,    -1,    -1,    55,    56,    57,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   690,   691,   692,   693,
     694,   695,   696,   697,   698,   699,   700,   701,   702,   703,
     704,   705,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   726,    -1,    -1,    -1,   105,   106,   107,   108,
     109,   110,   111,   112,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   763,
      -1,    -1,    -1,    -1,    -1,     1,    -1,   771,     4,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    -1,    39,    40,    41,    42,    43,    44,    -1,
      -1,    -1,    -1,    -1,    -1,    51,    -1,    53,    54,    -1,
      -1,    -1,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    -1,    75,
      76,    77,    78,    79,    -1,    -1,    -1,    83,    84,    85,
      86,    87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   108,   109,    -1,    -1,   112,    -1,   114,    -1,
      -1,    -1,   118,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,    54,    55,    56,    57,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   105,   106,   107,   108,   109,   110,
     111,    -1,   113,   114,    -1,    -1,    -1,   118,     4,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    -1,    39,    40,    41,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,    54,    55,
      56,    57,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    -1,    75,
      76,    77,    78,    79,    -1,    -1,    -1,    83,    84,    85,
      86,    87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   105,
     106,   107,   108,   109,   110,   111,    -1,   113,   114,    -1,
      -1,    -1,   118,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,    54,    55,    56,    57,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   105,   106,   107,   108,   109,   110,
     111,    -1,   113,   114,    -1,    -1,    -1,   118,     4,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    -1,    39,    40,    41,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,    54,    55,
      56,    57,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    -1,    75,
      76,    77,    78,    79,    -1,    -1,    -1,    83,    84,    85,
      86,    87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   105,
     106,   107,   108,   109,   110,   111,    -1,   113,   114,    -1,
      -1,    -1,   118,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,    54,    55,    56,    57,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   105,   106,   107,   108,   109,   110,
     111,    -1,    -1,   114,    -1,    -1,    -1,   118,     4,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    -1,    39,    40,    41,    42,    43,    44,    -1,
      -1,    47,    -1,    -1,    -1,    51,    -1,    53,    54,    -1,
      -1,    -1,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    -1,    75,
      76,    77,    78,    79,    -1,    -1,    -1,    83,    84,    85,
      86,    87,    88,    89,    90,    -1,    -1,    -1,    94,    95,
      96,    97,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   108,   109,    -1,    -1,    -1,    -1,   114,    -1,
      -1,    -1,   118,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,
      51,    -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    75,    76,    77,    78,    79,    80,
      81,    82,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   108,   109,    -1,
      -1,    -1,    -1,   114,    -1,    -1,    -1,   118,     4,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    -1,    39,    40,    41,    42,    43,    44,    -1,
      -1,    -1,    -1,    -1,    -1,    51,    -1,    53,    54,    -1,
      -1,    -1,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    -1,    75,
      76,    77,    78,    79,    -1,    -1,    -1,    83,    84,    85,
      86,    87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   108,   109,    -1,    -1,    -1,    -1,   114,    -1,
     116,    -1,   118,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,
      51,    -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   108,   109,    -1,
      -1,    -1,    -1,   114,   115,    -1,    -1,   118,     4,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    -1,    39,    40,    41,    42,    43,    44,    -1,
      -1,    -1,    -1,    -1,    -1,    51,    -1,    53,    54,    -1,
      -1,    -1,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    -1,    75,
      76,    77,    78,    79,    -1,    -1,    -1,    83,    84,    85,
      86,    87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   108,   109,    -1,    -1,    -1,    -1,   114,   115,
      -1,    -1,   118,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,
      51,    -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   108,   109,    -1,
      -1,    -1,    -1,   114,   115,    -1,    -1,   118,     4,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    -1,    39,    40,    41,    42,    43,    44,    -1,
      -1,    -1,    -1,    -1,    -1,    51,    -1,    53,    54,    -1,
      -1,    -1,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    -1,    75,
      76,    77,    78,    79,    -1,    -1,    -1,    83,    84,    85,
      86,    87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   108,   109,    -1,    -1,    -1,    -1,   114,   115,
      -1,    -1,   118,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,
      51,    -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    82,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   108,   109,    -1,
      -1,    -1,    -1,   114,    -1,    -1,    -1,   118,     4,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    -1,    39,    40,    41,    42,    43,    44,    -1,
      -1,    -1,    -1,    -1,    -1,    51,    -1,    53,    54,    -1,
      -1,    -1,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    -1,    75,
      76,    77,    78,    79,    -1,    -1,    -1,    83,    84,    85,
      86,    87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   108,   109,    -1,    -1,    -1,    -1,   114,   115,
      -1,    -1,   118,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,
      51,    -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   108,   109,    -1,
      -1,    -1,    -1,   114,   115,    -1,    -1,   118,     4,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    -1,    39,    40,    41,    42,    43,    44,    -1,
      -1,    -1,    -1,    -1,    -1,    51,    -1,    53,    54,    -1,
      -1,    -1,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    -1,    75,
      76,    77,    78,    79,    -1,    -1,    -1,    83,    84,    85,
      86,    87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   108,   109,    -1,    -1,    -1,    -1,   114,    -1,
      -1,    -1,   118,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,
      51,    -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   108,   109,    -1,
      -1,    -1,    -1,   114,    -1,    -1,    -1,   118,     4,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    -1,    39,    40,    41,    42,    43,    44,    -1,
      -1,    -1,    -1,    -1,    -1,    51,    -1,    53,    54,    -1,
      -1,    -1,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    -1,    75,
      76,    77,    78,    79,    -1,    -1,    -1,    83,    84,    85,
      86,    87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   108,   109,    -1,    -1,    -1,    -1,   114,    -1,
      -1,    -1,   118,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,
      51,    -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   108,   109,    -1,
      -1,    -1,    -1,   114,    -1,    -1,    -1,   118,     4,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    -1,    39,    40,    41,    42,    43,    44,    -1,
      -1,    -1,    -1,    -1,    -1,    51,    -1,    53,    54,    -1,
      -1,    -1,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    -1,    75,
      76,    77,    78,    79,    -1,    -1,    -1,    83,    84,    85,
      86,    87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   108,   109,    -1,    -1,    -1,    -1,   114,    -1,
      -1,    -1,   118,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,
      51,    -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   108,   109,    -1,
      -1,    -1,    -1,   114,    -1,    -1,    -1,   118,     4,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    -1,    39,    40,    41,    42,    43,    44,    -1,
      -1,    -1,    -1,    -1,    -1,    51,    -1,    53,    54,    -1,
      -1,    -1,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    -1,    75,
      76,    77,    78,    79,    -1,    -1,    -1,    83,    84,    85,
      86,    87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   108,   109,    -1,    -1,    -1,    -1,   114,    -1,
      -1,    -1,   118,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,
      51,    -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      36,    -1,    -1,    94,    -1,    -1,    -1,    -1,    -1,    45,
      46,    47,    48,    49,    50,    -1,    52,    -1,    -1,    55,
      56,    57,    -1,   114,    -1,    -1,    -1,   118,     4,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    -1,    39,    40,    41,    42,    43,    44,   105,
     106,   107,   108,   109,   110,   111,    -1,    53,    54,    -1,
      -1,    -1,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    -1,    75,
      76,    77,    78,    79,    -1,    -1,    -1,    83,    84,    85,
      86,    87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,
      -1,    -1,    -1,    -1,    45,    46,    47,    48,    49,    50,
      -1,    52,    -1,    -1,    55,    56,    57,    -1,   114,    -1,
      -1,    -1,   118,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    98,    39,    40,
      41,    42,    43,    44,   105,   106,   107,   108,   109,   110,
     111,    -1,    53,    54,    -1,    -1,   117,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      31,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    45,    46,    47,    48,    49,    50,
      -1,    52,    -1,    -1,    55,    56,    57,    -1,    -1,     1,
      -1,    -1,    -1,   114,     6,    -1,    -1,   118,    10,    11,
      12,    13,    14,    15,    16,    17,    -1,    19,    20,    21,
      22,    23,    24,    25,    26,    -1,    28,    29,    30,    31,
      32,    33,    34,    35,    -1,    37,    38,    39,    40,    -1,
      42,    43,    44,    -1,   105,   106,   107,   108,   109,   110,
     111,    53,    54,    -1,    -1,    -1,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    -1,    75,    76,    77,    78,    79,    -1,    -1,
      -1,    83,    84,    85,    86,    87,    88,    -1,    -1,    91,
      -1,    -1,    94,    -1,    -1,    -1,    -1,    99,   100,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,     6,
     112,    -1,   114,    10,    11,    12,    13,    14,    15,    16,
      17,    -1,    19,    20,    21,    22,    23,    24,    25,    26,
      -1,    28,    29,    30,    31,    32,    33,    34,    35,    -1,
      37,    38,    39,    40,    -1,    42,    43,    44,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    53,    54,    -1,    -1,
      -1,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    -1,    75,    76,
      77,    78,    79,    -1,    -1,    -1,    83,    84,    85,    86,
      87,    88,    -1,    -1,    91,    -1,    -1,    94,    45,    46,
      47,    48,    99,   100,    -1,    52,    -1,    -1,    55,    56,
      57,    -1,    -1,    -1,    -1,   112,    -1,   114,     6,   116,
      -1,     9,    10,    11,    12,    13,    14,    15,    16,    17,
      -1,    19,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    -1,    37,
      38,    39,    40,    41,    42,    43,    44,    -1,   105,   106,
     107,   108,   109,   110,   111,    53,    54,    -1,    -1,    -1,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    -1,    75,    76,    77,
      78,    79,    -1,    -1,    -1,    83,    84,    85,    86,    87,
      88,    89,    -1,    91,    -1,    -1,    94,    -1,    -1,    -1,
      -1,    99,   100,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,     6,   112,    -1,   114,    10,    11,    12,
      13,    14,    15,    16,    17,    -1,    19,    20,    21,    22,
      23,    24,    25,    26,    -1,    28,    29,    30,    31,    32,
      33,    34,    35,    -1,    37,    38,    39,    40,    -1,    42,
      43,    44,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      53,    54,    -1,    -1,    -1,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    -1,    75,    76,    77,    78,    79,    -1,    -1,    -1,
      83,    84,    85,    86,    87,    88,    -1,    -1,    91,    -1,
      -1,    94,    -1,    -1,    -1,    -1,    99,   100,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,     6,   112,
      -1,   114,    10,    11,    12,    13,    14,    15,    16,    17,
      -1,    19,    20,    21,    22,    23,    24,    25,    26,    -1,
      28,    29,    30,    31,    32,    33,    34,    35,    -1,    37,
      38,    39,    40,    -1,    42,    43,    44,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    53,    54,    -1,    -1,    -1,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    -1,    75,    76,    77,
      78,    79,    -1,    -1,    -1,    83,    84,    85,    86,    87,
      88,    -1,    -1,    91,    -1,    -1,    94,    -1,    -1,    -1,
      -1,    99,   100,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,     6,   112,    -1,   114,    10,    11,    12,
      13,    14,    15,    16,    17,    -1,    19,    20,    21,    22,
      23,    24,    25,    26,    -1,    28,    29,    30,    31,    32,
      33,    34,    35,    -1,    37,    38,    39,    40,    -1,    42,
      43,    44,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      53,    54,    -1,    -1,    -1,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    -1,    75,    76,    77,    78,    79,    -1,    -1,    -1,
      83,    84,    85,    86,    87,    88,    -1,    -1,    91,    -1,
      -1,    94,    -1,    -1,    -1,    -1,    99,   100,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,     6,   112,
      -1,   114,    10,    11,    12,    13,    14,    15,    16,    17,
      -1,    19,    20,    21,    22,    23,    24,    25,    26,    -1,
      28,    29,    30,    31,    32,    33,    34,    35,    -1,    37,
      38,    39,    40,    -1,    42,    43,    44,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    53,    54,    -1,    -1,    -1,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    -1,    75,    76,    77,
      78,    79,    -1,    -1,    -1,    83,    84,    85,    86,    87,
      88,    -1,    -1,    -1,    -1,    -1,    94,    -1,    -1,    -1,
      -1,    99,   100,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,     6,   112,    -1,   114,    10,    11,    12,
      13,    14,    15,    16,    17,    -1,    19,    20,    21,    22,
      23,    -1,    25,    26,    -1,    28,    29,    30,    31,    32,
      33,    34,    35,    -1,    37,    -1,    39,    40,    -1,    42,
      43,    44,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      53,    54,    -1,    -1,    -1,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    -1,    75,    76,    77,    78,    79,    17,    -1,    -1,
      83,    84,    85,    86,    -1,    88,    -1,    -1,    -1,    -1,
      -1,    94,    -1,    -1,    -1,    -1,    99,    37,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    45,    46,    47,    48,    49,
      50,   114,    52,    -1,    -1,    55,    56,    57,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,     6,    -1,    -1,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    -1,   105,   106,   107,   108,   109,
     110,   111,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,     6,    -1,    94,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    -1,    39,    40,    41,    42,    43,    44,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    53,    54,
      -1,    -1,    -1,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    -1,
      75,    76,    77,    78,    79,    -1,    -1,    -1,    83,    84,
      85,    86,    87,    88,    89,    90,    -1,     6,    -1,    94,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    -1,
      39,    40,    41,    42,    43,    44,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    53,    54,    -1,    -1,    -1,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    -1,    75,    76,    77,    78,
      79,    -1,    -1,    -1,    83,    84,    85,    86,    87,    88,
      89,    90,    31,    -1,    -1,    94,    -1,    -1,    37,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    45,    46,    47,    48,
      49,    50,    -1,    52,    31,    -1,    55,    56,    57,    -1,
      37,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    45,    46,
      47,    48,    49,    50,    -1,    52,    31,    -1,    55,    56,
      57,    -1,    37,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      45,    46,    47,    48,    49,    50,    -1,    52,    -1,    31,
      55,    56,    57,    -1,    -1,    -1,   105,   106,   107,   108,
     109,   110,   111,    45,    46,    47,    48,    49,    50,    -1,
      52,    31,    -1,    55,    56,    57,    -1,    -1,   105,   106,
     107,   108,   109,   110,   111,    45,    46,    47,    48,    49,
      50,    -1,    52,    31,    -1,    55,    56,    57,    -1,    -1,
     105,   106,   107,   108,   109,   110,   111,    45,    46,    47,
      48,    49,    50,    -1,    52,    -1,    -1,    55,    56,    57,
      -1,    -1,    -1,   105,   106,   107,   108,   109,   110,   111,
      45,    46,    47,    48,    49,    50,    -1,    52,    -1,    -1,
      55,    56,    57,    -1,    -1,   105,   106,   107,   108,   109,
     110,   111,    45,    46,    47,    48,    49,    50,    -1,    52,
      -1,    -1,    55,    56,    57,    -1,    -1,   105,   106,   107,
     108,   109,   110,   111,    45,    46,    47,    48,    49,    50,
      -1,    52,    -1,    98,    55,    56,    57,    -1,    -1,    -1,
     105,   106,   107,   108,   109,   110,   111,    -1,    -1,    -1,
      -1,    -1,   117,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   105,   106,   107,   108,   109,   110,   111,    -1,
      -1,    -1,    -1,    -1,   117,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   105,   106,   107,   108,   109,   110,
     111,    -1,    -1,    -1,    -1,    -1,   117,    45,    46,    47,
      48,    49,    50,    -1,    52,    -1,    -1,    55,    56,    57,
      45,    46,    47,    48,    49,    50,    -1,    52,    -1,    -1,
      55,    56,    57,    45,    46,    47,    48,    49,    50,    -1,
      52,    -1,    -1,    55,    56,    57,    45,    46,    47,    48,
      49,    50,    -1,    52,    -1,    -1,    55,    56,    57,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   105,   106,   107,
     108,   109,   110,   111,    -1,   113,    -1,   115,    -1,    -1,
     105,   106,   107,   108,   109,   110,   111,    -1,   113,    -1,
     115,    -1,    -1,   105,   106,   107,   108,   109,   110,   111,
      -1,    -1,    -1,   115,    -1,    -1,   105,   106,   107,   108,
     109,   110,   111,    -1,    -1,    -1,   115,    45,    46,    47,
      48,    49,    50,    -1,    52,    -1,    -1,    55,    56,    57,
      45,    46,    47,    48,    49,    50,    -1,    52,    -1,    -1,
      55,    56,    57,    45,    46,    47,    48,    49,    50,    -1,
      52,    -1,    -1,    55,    56,    57,    45,    46,    47,    48,
      49,    50,    -1,    52,    -1,    -1,    55,    56,    57,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   105,   106,   107,
     108,   109,   110,   111,    -1,   113,    -1,    -1,    -1,    -1,
     105,   106,   107,   108,   109,   110,   111,    -1,   113,    -1,
      -1,    -1,    -1,   105,   106,   107,   108,   109,   110,   111,
      -1,   113,    -1,    -1,    -1,    -1,   105,   106,   107,   108,
     109,   110,   111,   112,    45,    46,    47,    48,    49,    50,
      -1,    52,    -1,    -1,    55,    56,    57,    45,    46,    47,
      48,    49,    50,    -1,    52,    -1,    -1,    55,    56,    57,
      45,    46,    47,    48,    49,    50,    -1,    52,    -1,    -1,
      55,    56,    57,    45,    46,    47,    48,    49,    50,    -1,
      52,    -1,    -1,    55,    56,    57,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   105,   106,   107,   108,   109,   110,
     111,   112,    -1,    -1,    -1,    -1,    -1,   105,   106,   107,
     108,   109,   110,   111,   112,    -1,    -1,    -1,    -1,    -1,
     105,   106,   107,   108,   109,   110,   111,   112,    -1,    -1,
      -1,    -1,    -1,   105,   106,   107,   108,   109,   110,   111,
     112,    45,    46,    47,    48,    49,    50,    -1,    52,    -1,
      -1,    55,    56,    57,    45,    46,    47,    48,    49,    50,
      -1,    52,    -1,    -1,    55,    56,    57,    -1,    -1,    45,
      46,    47,    48,    49,    50,    -1,    52,    -1,    -1,    55,
      56,    57,    -1,    -1,    -1,    -1,    45,    46,    47,    48,
      49,    50,    -1,    52,    85,    86,    55,    56,    57,    -1,
      -1,   105,   106,   107,   108,   109,   110,   111,   112,    85,
      86,    -1,    -1,    -1,   105,   106,   107,   108,   109,   110,
     111,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   105,
     106,   107,   108,   109,   110,   111,    -1,    -1,    -1,    -1,
      -1,    -1,   101,    -1,    -1,    -1,   105,   106,   107,   108,
     109,   110,   111,    45,    46,    47,    48,    49,    50,    -1,
      52,    -1,    -1,    55,    56,    57,    45,    46,    47,    48,
      49,    50,    -1,    52,    -1,    -1,    55,    56,    57,    45,
      46,    -1,    48,    49,    50,    -1,    52,    -1,    -1,    55,
      56,    57,    45,    46,    -1,    48,    -1,    -1,    -1,    52,
      -1,    -1,    55,    56,    57,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   105,   106,   107,   108,   109,   110,   111,
      -1,    -1,    -1,    -1,    -1,    -1,   105,   106,   107,   108,
     109,   110,   111,    -1,    -1,    -1,    -1,    -1,    -1,   105,
     106,   107,   108,   109,   110,   111,    -1,    -1,    -1,    -1,
      -1,    -1,   105,   106,   107,   108,   109,   110,   111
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
      70,    71,    72,    73,    75,    76,    77,    78,    79,    83,
      84,    85,    86,    87,    88,    89,    91,    94,    99,   100,
     112,   114,   120,   121,   122,   123,   124,   129,   131,   135,
     136,   137,   138,   142,   144,   145,   146,   148,   151,   152,
     153,   165,   166,     9,    16,    18,    19,    21,    22,    23,
      24,    27,    28,    30,    33,    34,    35,    36,    41,    42,
      43,    44,    87,    88,    89,    90,    94,   130,   131,   132,
       4,     5,     7,     8,    10,    11,    14,    15,    58,    60,
      62,    64,    78,   114,   118,   132,   161,   162,   163,   167,
     170,   182,     1,    34,   112,   132,   133,   134,    12,    13,
      20,    29,    51,    78,    84,   108,   109,   114,   139,   141,
     160,   161,   163,   170,   172,   174,   177,   178,   185,   186,
     187,   190,   163,   170,   187,   132,     1,   112,   187,    34,
     139,   187,    39,    40,    78,   163,   167,   169,   180,   112,
     132,   139,   187,   139,   141,   133,   187,   133,   132,   112,
     137,   132,   187,   187,     0,   122,    47,    97,   139,   187,
      95,    96,    47,   112,   112,   113,   114,   173,   186,   173,
     186,   173,   186,   173,   186,   187,   187,   187,   187,    72,
     132,   187,     4,     5,     7,     8,   116,   132,   183,   184,
     187,   191,   192,    97,   114,    95,    96,   112,     1,   112,
     112,     1,   112,     1,   112,   113,   173,   173,   187,   187,
     186,    66,    67,    68,    69,    70,    77,   132,   186,   187,
     186,   186,   115,   167,   187,     1,   112,     1,   112,    31,
      45,    46,    47,    48,    49,    50,    52,    55,    56,    57,
     105,   106,   107,   108,   109,   110,   111,   113,   140,   160,
     188,   190,   112,     1,   112,    36,   133,   112,     1,   112,
       1,   112,     1,   112,    26,    53,    54,   132,   187,   132,
      37,    47,   143,   143,     1,   112,     1,   112,    39,     1,
     112,     1,   112,     1,   112,     1,    37,   112,     1,   112,
     133,    31,    47,   101,   115,   187,   115,   164,   192,     1,
     112,     6,   187,   187,   132,   115,   187,    31,    31,    31,
      31,    37,    31,    37,    31,    37,    31,    37,    58,    60,
      62,    64,   171,   115,   116,   116,   116,   116,   117,   116,
     113,   117,   117,   113,   164,   115,   167,   192,     6,   187,
     112,   112,   112,   132,    31,   188,    71,    79,    71,    79,
      71,    79,    71,    79,    71,    79,    31,    31,    85,    86,
     188,   113,   112,   112,    29,   187,   187,   187,   187,   187,
     187,   187,   187,   187,   187,   187,   187,   187,   187,   187,
     187,   187,   192,    45,    46,    47,    48,    49,    50,    52,
      55,    56,    57,   105,   106,   107,   108,   109,   110,   111,
     113,   140,   112,     1,   112,   135,     1,   112,   112,   112,
     112,   163,   167,   168,   170,   163,   168,   163,   168,    25,
      47,     1,   112,    31,   187,   187,   112,     9,    90,   112,
     125,   126,   127,   128,   112,   187,   112,   112,   112,   112,
     137,   112,   135,   154,   155,   156,   112,     1,   112,    73,
      75,    82,    83,    84,   181,   186,   187,   112,   112,   113,
     140,   112,    97,    98,   117,   112,   113,    15,    15,    15,
     186,   187,   186,   187,   186,   187,   186,   187,    25,    31,
     179,   187,   187,   187,   187,   187,   184,   187,   187,   188,
     140,    97,    98,   117,    29,    59,    61,    63,    65,    73,
      74,    75,    76,    80,    81,    82,    83,    84,   175,   176,
     186,   175,   186,   186,   113,   140,   115,   192,   187,   140,
     187,   187,   187,   187,   187,   187,   187,   187,   187,   187,
     187,   187,   187,   187,   187,   187,   187,   192,   112,   112,
     136,   157,   158,   159,    18,   112,   154,   112,     1,   112,
     112,     1,   112,   112,     1,   112,   187,   187,   112,   154,
     181,   112,     1,   112,   126,   130,   132,   128,   112,   154,
      93,   156,   112,   154,   186,   189,   190,   189,   189,   189,
      47,   112,   149,   115,   164,   187,   115,   192,   186,   186,
     186,    31,    31,    31,    31,   186,   113,   140,   115,   164,
     187,   187,   179,   179,   179,   179,   186,   186,   179,    31,
     186,   186,   192,   115,   140,   140,   157,    18,    91,   147,
     159,   112,   135,   154,   112,   112,   112,     1,   112,    17,
      37,   154,    92,   112,   112,   133,    93,   112,   154,     9,
      45,    46,    48,    49,    50,    52,    55,    56,    57,   105,
     106,   107,   108,   109,   110,   111,    31,   187,   102,   103,
     112,   150,   117,   140,   186,   186,   186,   186,   192,   115,
     117,   186,   186,   186,   186,    31,    73,   176,   186,   140,
     115,   147,   112,   135,   112,   157,   112,   154,    37,   187,
      92,   112,     1,   112,   112,     9,   130,   189,   189,   189,
     189,   189,   189,   189,   189,   189,   189,   189,   189,   189,
     189,   189,   189,    73,   112,   192,   116,   154,   104,   115,
     140,    73,   115,   157,   147,   154,    92,   187,     1,   112,
     112,   112,   154,   130,   112,   189,   116,   154,   112,   115,
     186,   147,    92,   112,     1,   112,   112,   154,   154,   112,
     154,   112,   112,   154,   154,    92,   154,    92,    92,   112,
      92,   112,   112,   112
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_uint8 yyr1[] =
{
       0,   119,   120,   121,   121,   122,   122,   122,   122,   122,
     122,   123,   123,   124,   124,   125,   125,   126,   126,   127,
     127,   128,   128,   128,   129,   129,   129,   129,   130,   130,
     130,   131,   131,   131,   131,   131,   131,   131,   131,   131,
     131,   131,   131,   131,   131,   131,   131,   131,   131,   131,
     131,   131,   131,   131,   131,   131,   131,   131,   131,   131,
     131,   131,   131,   131,   131,   131,   131,   131,   131,   131,
     131,   131,   131,   131,   131,   131,   131,   131,   131,   131,
     132,   132,   132,   132,   132,   132,   132,   132,   132,   132,
     132,   132,   132,   132,   132,   132,   132,   132,   132,   132,
     133,   133,   133,   134,   134,   135,   135,   136,   136,   136,
     136,   136,   136,   136,   137,   137,   137,   138,   138,   138,
     138,   138,   138,   138,   138,   138,   138,   138,   138,   138,
     138,   138,   138,   138,   138,   138,   138,   138,   138,   138,
     138,   138,   138,   138,   138,   138,   138,   138,   138,   138,
     139,   139,   139,   139,   139,   139,   139,   139,   139,   139,
     140,   140,   141,   141,   141,   141,   141,   142,   142,   142,
     142,   142,   142,   142,   142,   142,   142,   142,   142,   142,
     142,   142,   142,   143,   143,   144,   144,   144,   144,   144,
     144,   145,   145,   145,   146,   146,   146,   146,   147,   147,
     148,   149,   149,   149,   150,   150,   150,   151,   151,   151,
     151,   151,   151,   151,   151,   152,   152,   152,   153,   154,
     154,   155,   155,   156,   156,   157,   157,   158,   158,   159,
     159,   160,   160,   160,   160,   160,   160,   161,   161,   161,
     161,   161,   161,   161,   161,   161,   161,   161,   161,   161,
     162,   162,   163,   163,   163,   163,   164,   164,   165,   165,
     165,   165,   165,   166,   166,   166,   166,   167,   168,   168,
     169,   169,   170,   170,   170,   170,   170,   170,   170,   170,
     170,   170,   170,   170,   170,   170,   170,   170,   171,   171,
     171,   171,   172,   172,   173,   173,   173,   173,   174,   174,
     174,   174,   175,   175,   175,   175,   175,   176,   177,   177,
     177,   177,   177,   177,   177,   177,   177,   177,   178,   178,
     178,   178,   178,   178,   178,   178,   178,   178,   179,   179,
     180,   180,   181,   181,   181,   181,   181,   181,   182,   182,
     182,   183,   183,   183,   184,   184,   184,   184,   184,   185,
     185,   186,   186,   187,   187,   187,   187,   187,   187,   187,
     187,   187,   187,   187,   187,   187,   187,   187,   187,   187,
     187,   187,   188,   188,   188,   188,   188,   188,   188,   188,
     188,   188,   188,   188,   188,   188,   188,   188,   188,   188,
     188,   189,   189,   189,   189,   189,   189,   189,   189,   189,
     189,   189,   189,   189,   189,   189,   189,   189,   189,   190,
     190,   190,   191,   191,   192,   192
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
       6,     6,     6,     4,     4,     4,     4,     6,     1,     1,
       2,     4,     1,     2,     5,     2,     2,     1,     3,     3,
       3,     1,     3,     3,     3,     3,     3,     3,     3,     2,
       2,     1,     1,     1,     1,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     1,     1,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     1,     1,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     4,
       4,     2,     0,     1,     1,     3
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
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2860 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tSTRING: /* tSTRING  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2866 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tSYMBOL: /* tSYMBOL  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2872 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tENDCLAUSE: /* tENDCLAUSE  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2878 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_script: /* script  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2884 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_scriptpart: /* scriptpart  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2890 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_macro: /* macro  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2896 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_factory: /* factory  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2902 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_method: /* method  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2908 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_methodlistline: /* methodlistline  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2914 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_handler: /* handler  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2920 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_CMDID: /* CMDID  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2926 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_ID: /* ID  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2932 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmt: /* stmt  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2938 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmt_insideif: /* stmt_insideif  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2944 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtoneliner: /* stmtoneliner  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2950 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_proc: /* proc  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2956 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_asgn: /* asgn  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2962 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_definevars: /* definevars  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2968 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_ifstmt: /* ifstmt  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2974 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_ifelsestmt: /* ifelsestmt  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2980 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_case: /* case  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2986 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_loop: /* loop  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2992 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tell: /* tell  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2998 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_when: /* when  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3004 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtlistline: /* stmtlistline  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3010 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtlistline_insideif: /* stmtlistline_insideif  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3016 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_simpleexpr_nounarymath: /* simpleexpr_nounarymath  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3022 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_primary: /* primary  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3028 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_dotbase: /* dotbase  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3034 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_dotted: /* dotted  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3040 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_cmdbase: /* cmdbase  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3046 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_cmddotted: /* cmddotted  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3052 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_var: /* var  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3058 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_varorchunk: /* varorchunk  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3064 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_varorthe: /* varorthe  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3070 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_chunk: /* chunk  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3076 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_object: /* object  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3082 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_the: /* the  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3088 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_theobj: /* theobj  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3094 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_menu: /* menu  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3100 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_thedatetime: /* thedatetime  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3106 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_thenumberof: /* thenumberof  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3112 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_writablethe: /* writablethe  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3118 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_writabletheobj: /* writabletheobj  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3124 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_list: /* list  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3130 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_proppair: /* proppair  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3136 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_unarymath: /* unarymath  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3142 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_simpleexpr: /* simpleexpr  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3148 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_expr: /* expr  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3154 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_expr_nounarymath: /* expr_nounarymath  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3160 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_expr_noeq: /* expr_noeq  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3166 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_sprite: /* sprite  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3172 "engines/director/lingo/lingo-gr.cpp"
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
#line 350 "engines/director/lingo/lingo-gr.y"
                                                        { g_lingo->_compiler->_assemblyAST = Common::SharedPtr<Node>(new ScriptNode((yyvsp[0].nodelist))); (yyval.node) = nullptr; }
#line 3442 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 3: /* scriptpartlist: scriptpart  */
#line 352 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 3453 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 4: /* scriptpartlist: scriptpartlist scriptpart  */
#line 358 "engines/director/lingo/lingo-gr.y"
                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 3463 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 5: /* scriptpart: '\n'  */
#line 365 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = nullptr; }
#line 3469 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 10: /* scriptpart: tENDCLAUSE endargdef '\n'  */
#line 370 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = nullptr; delete (yyvsp[-2].s); }
#line 3475 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 11: /* macro: tMACRO ID idlist '\n' stmtlist  */
#line 399 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new HandlerNode((yyvsp[-3].s), (yyvsp[-2].idlist), (yyvsp[0].nodelist)); }
#line 3481 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 12: /* macro: tMACRO ID idlist error '\n' stmtlist  */
#line 400 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-4].s), (yyvsp[-3].idlist), (yyvsp[0].nodelist))); }
#line 3487 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 13: /* factory: tFACTORY ID '\n' methodlist  */
#line 405 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FactoryNode((yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 3493 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 14: /* factory: tFACTORY ID error '\n' methodlist  */
#line 406 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new FactoryNode((yyvsp[-3].s), (yyvsp[0].nodelist))); }
#line 3499 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 15: /* method: tMETHOD ID idlist '\n' stmtlist  */
#line 409 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new HandlerNode((yyvsp[-3].s), (yyvsp[-2].idlist), (yyvsp[0].nodelist)); }
#line 3505 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 16: /* method: tMETHOD ID idlist error '\n' stmtlist  */
#line 410 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-4].s), (yyvsp[-3].idlist), (yyvsp[0].nodelist))); }
#line 3511 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 17: /* methodlist: %empty  */
#line 413 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = new NodeList; }
#line 3517 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 19: /* nonemptymethodlist: methodlistline  */
#line 417 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 3528 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 20: /* nonemptymethodlist: nonemptymethodlist methodlistline  */
#line 423 "engines/director/lingo/lingo-gr.y"
                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 3538 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 21: /* methodlistline: '\n'  */
#line 430 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = nullptr; }
#line 3544 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 23: /* methodlistline: tENDCLAUSE endargdef '\n'  */
#line 432 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = nullptr; delete (yyvsp[-2].s); }
#line 3550 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 24: /* handler: tON ID idlist '\n' stmtlist tENDCLAUSE endargdef '\n'  */
#line 437 "engines/director/lingo/lingo-gr.y"
                                                               {	// D3
		(yyval.node) = new HandlerNode((yyvsp[-6].s), (yyvsp[-5].idlist), (yyvsp[-3].nodelist));
		checkEnd((yyvsp[-2].s), (yyvsp[-6].s), false);
		delete (yyvsp[-2].s); }
#line 3559 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 25: /* handler: tON ID idlist error '\n' stmtlist tENDCLAUSE endargdef '\n'  */
#line 441 "engines/director/lingo/lingo-gr.y"
                                                                      {	// D3
		TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-7].s), (yyvsp[-6].idlist), (yyvsp[-3].nodelist)));
		checkEnd((yyvsp[-2].s), (yyvsp[-7].s), false);
		delete (yyvsp[-2].s); }
#line 3568 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 26: /* handler: tON ID idlist '\n' stmtlist  */
#line 445 "engines/director/lingo/lingo-gr.y"
                                      {	// D4. No 'end' clause
		(yyval.node) = new HandlerNode((yyvsp[-3].s), (yyvsp[-2].idlist), (yyvsp[0].nodelist)); }
#line 3575 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 27: /* handler: tON ID idlist error '\n' stmtlist  */
#line 447 "engines/director/lingo/lingo-gr.y"
                                            {	// D4. No 'end' clause
		TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-4].s), (yyvsp[-3].idlist), (yyvsp[0].nodelist))); }
#line 3582 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 29: /* endargdef: ID  */
#line 452 "engines/director/lingo/lingo-gr.y"
                                                        { delete (yyvsp[0].s); }
#line 3588 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 30: /* endargdef: endargdef ',' ID  */
#line 453 "engines/director/lingo/lingo-gr.y"
                                                { delete (yyvsp[0].s); }
#line 3594 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 32: /* CMDID: tABBREVIATED  */
#line 461 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("abbreviated"); }
#line 3600 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 33: /* CMDID: tABBREV  */
#line 462 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("abbrev"); }
#line 3606 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 34: /* CMDID: tABBR  */
#line 463 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("abbr"); }
#line 3612 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 35: /* CMDID: tAFTER  */
#line 464 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("after"); }
#line 3618 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 36: /* CMDID: tBEFORE  */
#line 465 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("before"); }
#line 3624 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 37: /* CMDID: tCAST  */
#line 466 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("cast"); }
#line 3630 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 38: /* CMDID: tCASTLIB  */
#line 467 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("castLib"); }
#line 3636 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 39: /* CMDID: tCHAR  */
#line 468 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("char"); }
#line 3642 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 40: /* CMDID: tCHARS  */
#line 469 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("chars"); }
#line 3648 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 41: /* CMDID: tDATE  */
#line 470 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("date"); }
#line 3654 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 42: /* CMDID: tDELETE  */
#line 471 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("delete"); }
#line 3660 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 43: /* CMDID: tDOWN  */
#line 472 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("down"); }
#line 3666 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 44: /* CMDID: tFIELD  */
#line 473 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("field"); }
#line 3672 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 45: /* CMDID: tFRAME  */
#line 474 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("frame"); }
#line 3678 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 46: /* CMDID: tHILITE  */
#line 475 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("hilite"); }
#line 3684 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 47: /* CMDID: tIN  */
#line 476 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("in"); }
#line 3690 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 48: /* CMDID: tINTERSECTS  */
#line 477 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("intersects"); }
#line 3696 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 49: /* CMDID: tINTO  */
#line 478 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("into"); }
#line 3702 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 50: /* CMDID: tITEM  */
#line 479 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("item"); }
#line 3708 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 51: /* CMDID: tITEMS  */
#line 480 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("items"); }
#line 3714 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 52: /* CMDID: tLAST  */
#line 481 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("last"); }
#line 3720 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 53: /* CMDID: tLINE  */
#line 482 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("line"); }
#line 3726 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 54: /* CMDID: tLINES  */
#line 483 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("lines"); }
#line 3732 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 55: /* CMDID: tLONG  */
#line 484 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("long"); }
#line 3738 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 56: /* CMDID: tMEMBER  */
#line 485 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("member"); }
#line 3744 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 57: /* CMDID: tMENU  */
#line 486 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("menu"); }
#line 3750 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 58: /* CMDID: tMENUITEM  */
#line 487 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("menuItem"); }
#line 3756 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 59: /* CMDID: tMENUITEMS  */
#line 488 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("menuItems"); }
#line 3762 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 60: /* CMDID: tMOVIE  */
#line 489 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("movie"); }
#line 3768 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 61: /* CMDID: tNEXT  */
#line 490 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("next"); }
#line 3774 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 62: /* CMDID: tNUMBER  */
#line 491 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("number"); }
#line 3780 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 63: /* CMDID: tOF  */
#line 492 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("of"); }
#line 3786 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 64: /* CMDID: tPREVIOUS  */
#line 493 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("previous"); }
#line 3792 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 65: /* CMDID: tREPEAT  */
#line 494 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("repeat"); }
#line 3798 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 66: /* CMDID: tSCRIPT  */
#line 495 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("script"); }
#line 3804 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 67: /* CMDID: tASSERTERROR  */
#line 496 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("scummvmAssertError"); }
#line 3810 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 68: /* CMDID: tSHORT  */
#line 497 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("short"); }
#line 3816 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 69: /* CMDID: tSOUND  */
#line 498 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("sound"); }
#line 3822 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 70: /* CMDID: tSPRITE  */
#line 499 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("sprite"); }
#line 3828 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 71: /* CMDID: tTHE  */
#line 500 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("the"); }
#line 3834 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 72: /* CMDID: tTIME  */
#line 501 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("time"); }
#line 3840 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 73: /* CMDID: tTO  */
#line 502 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("to"); }
#line 3846 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 74: /* CMDID: tWHILE  */
#line 503 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("while"); }
#line 3852 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 75: /* CMDID: tWINDOW  */
#line 504 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("window"); }
#line 3858 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 76: /* CMDID: tWITH  */
#line 505 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("with"); }
#line 3864 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 77: /* CMDID: tWITHIN  */
#line 506 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("within"); }
#line 3870 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 78: /* CMDID: tWORD  */
#line 507 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("word"); }
#line 3876 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 79: /* CMDID: tWORDS  */
#line 508 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("words"); }
#line 3882 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 81: /* ID: tELSE  */
#line 512 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("else"); }
#line 3888 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 82: /* ID: tENDCLAUSE  */
#line 513 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("end"); delete (yyvsp[0].s); }
#line 3894 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 83: /* ID: tEXIT  */
#line 514 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("exit"); }
#line 3900 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 84: /* ID: tFACTORY  */
#line 515 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("factory"); }
#line 3906 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 85: /* ID: tGLOBAL  */
#line 516 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("global"); }
#line 3912 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 86: /* ID: tGO  */
#line 517 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("go"); }
#line 3918 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 87: /* ID: tIF  */
#line 518 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("if"); }
#line 3924 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 88: /* ID: tINSTANCE  */
#line 519 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("instance"); }
#line 3930 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 89: /* ID: tMACRO  */
#line 520 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("macro"); }
#line 3936 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 90: /* ID: tMETHOD  */
#line 521 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("method"); }
#line 3942 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 91: /* ID: tON  */
#line 522 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("on"); }
#line 3948 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 92: /* ID: tOPEN  */
#line 523 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("open"); }
#line 3954 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 93: /* ID: tPLAY  */
#line 524 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("play"); }
#line 3960 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 94: /* ID: tPROPERTY  */
#line 525 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("property"); }
#line 3966 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 95: /* ID: tPUT  */
#line 526 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("put"); }
#line 3972 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 96: /* ID: tRETURN  */
#line 527 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("return"); }
#line 3978 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 97: /* ID: tSET  */
#line 528 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("set"); }
#line 3984 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 98: /* ID: tTELL  */
#line 529 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("tell"); }
#line 3990 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 99: /* ID: tTHEN  */
#line 530 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("then"); }
#line 3996 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 100: /* idlist: %empty  */
#line 533 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.idlist) = new IDList; }
#line 4002 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 103: /* nonemptyidlist: ID  */
#line 538 "engines/director/lingo/lingo-gr.y"
                                                                {
		Common::Array<Common::String *> *list = new IDList;
		list->push_back((yyvsp[0].s));
		(yyval.idlist) = list; }
#line 4011 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 104: /* nonemptyidlist: nonemptyidlist ',' ID  */
#line 542 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyvsp[-2].idlist)->push_back((yyvsp[0].s));
		(yyval.idlist) = (yyvsp[-2].idlist); }
#line 4019 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 106: /* stmt: tENDIF '\n'  */
#line 553 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = nullptr; }
#line 4025 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 117: /* proc: CMDID cmdargs '\n'  */
#line 570 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode((yyvsp[-2].s), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4031 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 118: /* proc: CMDID cmdargs error '\n'  */
#line 571 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new CmdNode((yyvsp[-3].s), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4037 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 119: /* proc: tPUT cmdargs '\n'  */
#line 572 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new CmdNode(new Common::String("put"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4043 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 120: /* proc: tPUT cmdargs error '\n'  */
#line 573 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("put"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4049 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 121: /* proc: tGO cmdargs '\n'  */
#line 574 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new CmdNode(new Common::String("go"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4055 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 122: /* proc: tGO cmdargs error '\n'  */
#line 575 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("go"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4061 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 123: /* proc: tGO frameargs '\n'  */
#line 576 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("go"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4067 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 124: /* proc: tGO frameargs error '\n'  */
#line 577 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("go"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4073 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 125: /* proc: tPLAY cmdargs '\n'  */
#line 578 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("play"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4079 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 126: /* proc: tPLAY cmdargs error '\n'  */
#line 579 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("play"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4085 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 127: /* proc: tPLAY frameargs '\n'  */
#line 580 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("play"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4091 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 128: /* proc: tPLAY frameargs error '\n'  */
#line 581 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("play"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4097 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 129: /* proc: tOPEN cmdargs '\n'  */
#line 582 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("open"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4103 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 130: /* proc: tOPEN cmdargs error '\n'  */
#line 583 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("open"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4109 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 131: /* proc: tOPEN expr tWITH expr '\n'  */
#line 584 "engines/director/lingo/lingo-gr.y"
                                                 {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[-1].node));
		(yyval.node) = new CmdNode(new Common::String("open"), args, g_lingo->_compiler->_linenumber - 1); }
#line 4119 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 132: /* proc: tNEXT tREPEAT '\n'  */
#line 589 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new NextRepeatNode(); }
#line 4125 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 133: /* proc: tNEXT tREPEAT error '\n'  */
#line 590 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new NextRepeatNode()); }
#line 4131 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 134: /* proc: tEXIT tREPEAT '\n'  */
#line 591 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new ExitRepeatNode(); }
#line 4137 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 135: /* proc: tEXIT tREPEAT error '\n'  */
#line 592 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new ExitRepeatNode()); }
#line 4143 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 136: /* proc: tEXIT '\n'  */
#line 593 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new ExitNode(); }
#line 4149 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 137: /* proc: tEXIT error '\n'  */
#line 594 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new ExitNode()); }
#line 4155 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 138: /* proc: tRETURN '\n'  */
#line 595 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new ReturnNode(nullptr); }
#line 4161 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 139: /* proc: tRETURN error '\n'  */
#line 596 "engines/director/lingo/lingo-gr.y"
                                                                        {
		if (g_lingo->_compiler->_needOperands) {
			g_lingo->_compiler->_missingOperand = true;
			(yyval.node) = nullptr;
			YYABORT;
		}
		TRIM_GARBAGE((yyval.node), new ReturnNode(nullptr)); }
#line 4173 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 140: /* proc: tRETURN expr '\n'  */
#line 603 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new ReturnNode((yyvsp[-1].node)); }
#line 4179 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 141: /* proc: tRETURN expr error '\n'  */
#line 604 "engines/director/lingo/lingo-gr.y"
                                                                        {
		if (g_lingo->_compiler->_missingOperand) {
			delete (yyvsp[-2].node);
			(yyval.node) = nullptr;
			YYABORT;
		}
		TRIM_GARBAGE((yyval.node), new ReturnNode((yyvsp[-2].node))); }
#line 4191 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 142: /* proc: tDELETE chunk '\n'  */
#line 611 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new DeleteNode((yyvsp[-1].node)); }
#line 4197 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 143: /* proc: tDELETE chunk error '\n'  */
#line 612 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new DeleteNode((yyvsp[-2].node))); }
#line 4203 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 144: /* proc: tHILITE chunk '\n'  */
#line 613 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new HiliteNode((yyvsp[-1].node)); }
#line 4209 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 145: /* proc: tHILITE chunk error '\n'  */
#line 614 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new HiliteNode((yyvsp[-2].node))); }
#line 4215 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 146: /* proc: tASSERTERROR stmtoneliner  */
#line 615 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new AssertErrorNode((yyvsp[0].node)); }
#line 4221 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 147: /* proc: cmddotted '\n'  */
#line 616 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = dotCmd((yyvsp[-1].node)); if (!(yyval.node)) YYABORT; }
#line 4227 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 148: /* proc: tDELETE dotted '\n'  */
#line 617 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new DeleteNode(dotTarget((yyvsp[-1].node))); }
#line 4233 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 149: /* proc: tHILITE dotted '\n'  */
#line 618 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new HiliteNode(dotTarget((yyvsp[-1].node))); }
#line 4239 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 150: /* cmdargs: %empty  */
#line 621 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `cmd`
		(yyval.nodelist) = new NodeList; }
#line 4247 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 151: /* cmdargs: expr trailingcomma  */
#line 624 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `cmd arg` and `cmd(arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-1].node));
		(yyval.nodelist) = args; }
#line 4257 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 152: /* cmdargs: expr ',' nonemptyexprlist trailingcomma  */
#line 629 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `cmd arg, ...)
		(yyvsp[-1].nodelist)->insert_at(0, (yyvsp[-3].node));
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4266 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 153: /* cmdargs: expr expr_nounarymath trailingcomma  */
#line 633 "engines/director/lingo/lingo-gr.y"
                                                                        {
		// This matches `cmd arg arg`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-2].node));
		args->push_back((yyvsp[-1].node));
		(yyval.nodelist) = args; }
#line 4277 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 154: /* cmdargs: expr expr_nounarymath ',' nonemptyexprlist trailingcomma  */
#line 639 "engines/director/lingo/lingo-gr.y"
                                                                                {
		// This matches `cmd arg arg, ...`
		(yyvsp[-1].nodelist)->insert_at(0, (yyvsp[-3].node));
		(yyvsp[-1].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4287 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 155: /* cmdargs: '(' ')'  */
#line 644 "engines/director/lingo/lingo-gr.y"
                                                                        {
		// This matches `cmd()`
		(yyval.nodelist) = new NodeList; }
#line 4295 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 156: /* cmdargs: '(' expr ',' ')'  */
#line 647 "engines/director/lingo/lingo-gr.y"
                           {
		// This matches `cmd(arg,)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-2].node));
		(yyval.nodelist) = args; }
#line 4305 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 157: /* cmdargs: '(' expr ',' nonemptyexprlist trailingcomma ')'  */
#line 652 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `cmd(arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4314 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 158: /* cmdargs: '(' var expr_nounarymath trailingcomma ')'  */
#line 656 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `obj(method arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[-2].node));
		(yyval.nodelist) = args; }
#line 4325 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 159: /* cmdargs: '(' var expr_nounarymath ',' nonemptyexprlist trailingcomma ')'  */
#line 662 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `obj(method arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-5].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4335 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 162: /* frameargs: tFRAME expr  */
#line 675 "engines/director/lingo/lingo-gr.y"
                                                                        {
		// This matches `play frame arg`
		NodeList *args = new NodeList;
		args->push_back(new FrameNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4345 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 163: /* frameargs: tMOVIE expr  */
#line 680 "engines/director/lingo/lingo-gr.y"
                                                                                {
		// This matches `play movie arg`
		NodeList *args = new NodeList;
		args->push_back(new IntNode(1));
		args->push_back(new MovieNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4356 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 164: /* frameargs: tFRAME expr tOF tMOVIE expr  */
#line 686 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `play frame arg of movie arg`
		NodeList *args = new NodeList;
		args->push_back(new FrameNode((yyvsp[-3].node)));
		args->push_back(new MovieNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4367 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 165: /* frameargs: expr tOF tMOVIE expr  */
#line 692 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `play arg of movie arg` (weird but valid)
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back(new MovieNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4378 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 166: /* frameargs: tFRAME expr expr_nounarymath  */
#line 698 "engines/director/lingo/lingo-gr.y"
                                                        {
		// This matches `play frame arg arg` (also weird but valid)
		NodeList *args = new NodeList;
		args->push_back(new FrameNode((yyvsp[-1].node)));
		args->push_back((yyvsp[0].node));
		(yyval.nodelist) = args; }
#line 4389 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 167: /* asgn: tPUT expr tINTO varorchunk '\n'  */
#line 706 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new PutIntoNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4395 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 168: /* asgn: tPUT expr tINTO varorchunk error '\n'  */
#line 707 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new PutIntoNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4401 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 169: /* asgn: tPUT expr tAFTER varorchunk '\n'  */
#line 708 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutAfterNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4407 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 170: /* asgn: tPUT expr tAFTER varorchunk error '\n'  */
#line 709 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new PutAfterNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4413 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 171: /* asgn: tPUT expr tBEFORE varorchunk '\n'  */
#line 710 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutBeforeNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4419 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 172: /* asgn: tPUT expr tBEFORE varorchunk error '\n'  */
#line 711 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new PutBeforeNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4425 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 173: /* asgn: tSET varorthe to expr '\n'  */
#line 712 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new SetNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4431 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 174: /* asgn: tSET varorthe to expr error '\n'  */
#line 713 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new SetNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4437 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 175: /* asgn: CMDID tEQ expr '\n'  */
#line 714 "engines/director/lingo/lingo-gr.y"
                                                        { // D7
		if (g_director->getVersion() >= 700) {
			(yyval.node) = new SetNode(new VarNode((yyvsp[-3].s)), (yyvsp[-1].node));
		} else {
			yyerror("syntax error, unexpected tEQ");
			delete (yyvsp[-1].node);
			TRIM_GARBAGE((yyval.node), new CmdNode((yyvsp[-3].s), new NodeList, g_lingo->_compiler->_linenumber - 1));
		} }
#line 4450 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 176: /* asgn: cmddotted tEQ expr '\n'  */
#line 722 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = dotAssign((yyvsp[-3].node), (yyvsp[-1].node)); if (!(yyval.node)) YYABORT; }
#line 4456 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 177: /* asgn: tCMDTHE ID tEQ expr '\n'  */
#line 723 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SetNode(new TheNode((yyvsp[-3].s)), (yyvsp[-1].node)); }
#line 4462 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 178: /* asgn: tCMDTHE ID tOF writabletheobj tEQ expr '\n'  */
#line 724 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SetNode(new TheOfNode((yyvsp[-5].s), (yyvsp[-3].node)), (yyvsp[-1].node)); }
#line 4468 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 179: /* asgn: tSET dotted to expr '\n'  */
#line 725 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = dotAssign((yyvsp[-3].node), (yyvsp[-1].node)); if (!(yyval.node)) YYABORT; }
#line 4474 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 180: /* asgn: tPUT expr tINTO dotted '\n'  */
#line 726 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutIntoNode((yyvsp[-3].node), dotTarget((yyvsp[-1].node))); }
#line 4480 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 181: /* asgn: tPUT expr tAFTER dotted '\n'  */
#line 727 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutAfterNode((yyvsp[-3].node), dotTarget((yyvsp[-1].node))); }
#line 4486 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 182: /* asgn: tPUT expr tBEFORE dotted '\n'  */
#line 728 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutBeforeNode((yyvsp[-3].node), dotTarget((yyvsp[-1].node))); }
#line 4492 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 185: /* definevars: tGLOBAL idlist '\n'  */
#line 733 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new GlobalNode((yyvsp[-1].idlist)); }
#line 4498 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 186: /* definevars: tGLOBAL idlist error '\n'  */
#line 734 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new GlobalNode((yyvsp[-2].idlist))); }
#line 4504 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 187: /* definevars: tPROPERTY idlist '\n'  */
#line 735 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new PropertyNode((yyvsp[-1].idlist)); }
#line 4510 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 188: /* definevars: tPROPERTY idlist error '\n'  */
#line 736 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new PropertyNode((yyvsp[-2].idlist))); }
#line 4516 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 189: /* definevars: tINSTANCE idlist '\n'  */
#line 737 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new InstanceNode((yyvsp[-1].idlist)); }
#line 4522 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 190: /* definevars: tINSTANCE idlist error '\n'  */
#line 738 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new InstanceNode((yyvsp[-2].idlist))); }
#line 4528 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 191: /* ifstmt: tIF expr tTHEN stmt  */
#line 741 "engines/director/lingo/lingo-gr.y"
                            {
		NodeList *stmtlist = new NodeList;
		stmtlist->push_back((yyvsp[0].node));
		(yyval.node) = new IfStmtNode((yyvsp[-2].node), stmtlist); }
#line 4537 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 192: /* ifstmt: tIF expr tTHEN '\n' stmtlist_insideif endif  */
#line 745 "engines/director/lingo/lingo-gr.y"
                                                      {
		(yyval.node) = new IfStmtNode((yyvsp[-4].node), (yyvsp[-1].nodelist)); }
#line 4544 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 193: /* ifstmt: tIF expr tTHEN error '\n' stmtlist_insideif endif  */
#line 747 "engines/director/lingo/lingo-gr.y"
                                                            {
		TRIM_GARBAGE((yyval.node), new IfStmtNode((yyvsp[-5].node), (yyvsp[-1].nodelist))); }
#line 4551 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 194: /* ifelsestmt: tIF expr tTHEN stmt tELSE stmt  */
#line 751 "engines/director/lingo/lingo-gr.y"
                                                         {
		NodeList *stmtlist1 = new NodeList;
		stmtlist1->push_back((yyvsp[-2].node));
		NodeList *stmtlist2 = new NodeList;
		stmtlist2->push_back((yyvsp[0].node));
		(yyval.node) = new IfElseStmtNode((yyvsp[-4].node), stmtlist1, stmtlist2); }
#line 4562 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 195: /* ifelsestmt: tIF expr tTHEN stmt tELSE '\n' stmtlist_insideif endif  */
#line 757 "engines/director/lingo/lingo-gr.y"
                                                                                   {
		NodeList *stmtlist1 = new NodeList;
		stmtlist1->push_back((yyvsp[-4].node));
		(yyval.node) = new IfElseStmtNode((yyvsp[-6].node), stmtlist1, (yyvsp[-1].nodelist)); }
#line 4571 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 196: /* ifelsestmt: tIF expr tTHEN '\n' stmtlist_insideif tELSE stmt  */
#line 761 "engines/director/lingo/lingo-gr.y"
                                                                             {
		NodeList *stmtlist2 = new NodeList;
		stmtlist2->push_back((yyvsp[0].node));
		(yyval.node) = new IfElseStmtNode((yyvsp[-5].node), (yyvsp[-2].nodelist), stmtlist2); }
#line 4580 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 197: /* ifelsestmt: tIF expr tTHEN '\n' stmtlist_insideif tELSE '\n' stmtlist_insideif endif  */
#line 765 "engines/director/lingo/lingo-gr.y"
                                                                                                         {
		(yyval.node) = new IfElseStmtNode((yyvsp[-7].node), (yyvsp[-4].nodelist), (yyvsp[-1].nodelist)); }
#line 4587 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 198: /* endif: %empty  */
#line 769 "engines/director/lingo/lingo-gr.y"
                        {
		LingoCompiler *compiler = g_lingo->_compiler;
		warning("LingoCompiler::parse: no end if at line %d col %d in %s id: %d",
			compiler->_linenumber, compiler->_colnumber, scriptType2str(compiler->_assemblyContext->_scriptType),
			compiler->_assemblyContext->_id);

		}
#line 4599 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 200: /* case: tCASE expr tCASEOF '\n' caselist otherwise tENDCASE '\n'  */
#line 780 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new CaseNode((yyvsp[-6].node), (yyvsp[-3].branches), (yyvsp[-2].nodelist)); }
#line 4605 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 201: /* caselist: %empty  */
#line 782 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.branches) = new Common::Array<NodeList *>; }
#line 4611 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 202: /* caselist: caselist '\n'  */
#line 783 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.branches) = (yyvsp[-1].branches); }
#line 4617 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 203: /* caselist: caselist tCASELABEL nonemptyexprlist ':' stmtlist  */
#line 784 "engines/director/lingo/lingo-gr.y"
                                                                                {
		(yyvsp[-4].branches)->push_back((yyvsp[-2].nodelist));
		(yyvsp[-4].branches)->push_back((yyvsp[0].nodelist));
		(yyval.branches) = (yyvsp[-4].branches); }
#line 4626 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 204: /* otherwise: %empty  */
#line 790 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = new NodeList; }
#line 4632 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 205: /* otherwise: tOTHERWISE ':' stmtlist  */
#line 791 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = (yyvsp[0].nodelist); }
#line 4638 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 206: /* otherwise: tOTHERWISE stmtlist  */
#line 792 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = (yyvsp[0].nodelist); }
#line 4644 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 207: /* loop: tREPEAT tWHILE expr '\n' stmtlist tENDREPEAT '\n'  */
#line 795 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyval.node) = new RepeatWhileNode((yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4651 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 208: /* loop: tREPEAT tWHILE expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 797 "engines/director/lingo/lingo-gr.y"
                                                                  {
		TRIM_GARBAGE((yyval.node), new RepeatWhileNode((yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4658 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 209: /* loop: tREPEAT tWITH ID tEQ expr tTO expr '\n' stmtlist tENDREPEAT '\n'  */
#line 799 "engines/director/lingo/lingo-gr.y"
                                                                                       {
		(yyval.node) = new RepeatWithToNode((yyvsp[-8].s), (yyvsp[-6].node), false, (yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4665 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 210: /* loop: tREPEAT tWITH ID tEQ expr tTO expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 801 "engines/director/lingo/lingo-gr.y"
                                                                                             {
		TRIM_GARBAGE((yyval.node), new RepeatWithToNode((yyvsp[-9].s), (yyvsp[-7].node), false, (yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4672 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 211: /* loop: tREPEAT tWITH ID tEQ expr tDOWN tTO expr '\n' stmtlist tENDREPEAT '\n'  */
#line 803 "engines/director/lingo/lingo-gr.y"
                                                                                             {
		(yyval.node) = new RepeatWithToNode((yyvsp[-9].s), (yyvsp[-7].node), true, (yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4679 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 212: /* loop: tREPEAT tWITH ID tEQ expr tDOWN tTO expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 805 "engines/director/lingo/lingo-gr.y"
                                                                                                   {
		TRIM_GARBAGE((yyval.node), new RepeatWithToNode((yyvsp[-10].s), (yyvsp[-8].node), true, (yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4686 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 213: /* loop: tREPEAT tWITH ID tIN expr '\n' stmtlist tENDREPEAT '\n'  */
#line 807 "engines/director/lingo/lingo-gr.y"
                                                                  {
		(yyval.node) = new RepeatWithInNode((yyvsp[-6].s), (yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4693 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 214: /* loop: tREPEAT tWITH ID tIN expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 809 "engines/director/lingo/lingo-gr.y"
                                                                        {
		TRIM_GARBAGE((yyval.node), new RepeatWithInNode((yyvsp[-7].s), (yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4700 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 215: /* tell: tTELL expr tTO stmtoneliner  */
#line 813 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *stmtlist = new NodeList;
		stmtlist->push_back((yyvsp[0].node));
		(yyval.node) = new TellNode((yyvsp[-2].node), stmtlist); }
#line 4709 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 216: /* tell: tTELL expr '\n' stmtlist tENDTELL '\n'  */
#line 817 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyval.node) = new TellNode((yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4716 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 217: /* tell: tTELL expr error '\n' stmtlist tENDTELL '\n'  */
#line 819 "engines/director/lingo/lingo-gr.y"
                                                        {
		TRIM_GARBAGE((yyval.node), new TellNode((yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4723 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 218: /* when: tWHEN '\n'  */
#line 823 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new WhenNode((yyvsp[-1].w).eventName, (yyvsp[-1].w).stmt); }
#line 4729 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 219: /* stmtlist: %empty  */
#line 825 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = new NodeList; }
#line 4735 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 221: /* nonemptystmtlist: stmtlistline  */
#line 830 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 4746 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 222: /* nonemptystmtlist: nonemptystmtlist stmtlistline  */
#line 836 "engines/director/lingo/lingo-gr.y"
                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4756 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 223: /* stmtlistline: '\n'  */
#line 843 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = nullptr; }
#line 4762 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 225: /* stmtlist_insideif: %empty  */
#line 847 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.nodelist) = new NodeList; }
#line 4768 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 227: /* nonemptystmtlist_insideif: stmtlistline_insideif  */
#line 852 "engines/director/lingo/lingo-gr.y"
                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 4779 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 228: /* nonemptystmtlist_insideif: nonemptystmtlist_insideif stmtlistline_insideif  */
#line 858 "engines/director/lingo/lingo-gr.y"
                                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4789 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 229: /* stmtlistline_insideif: '\n'  */
#line 865 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = nullptr; }
#line 4795 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 233: /* simpleexpr_nounarymath: tNOT simpleexpr  */
#line 873 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new UnaryOpNode(LC::c_not, (yyvsp[0].node)); }
#line 4801 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 237: /* primary: tINT  */
#line 881 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new IntNode((yyvsp[0].i)); }
#line 4807 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 238: /* primary: tFLOAT  */
#line 882 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new FloatNode((yyvsp[0].f)); }
#line 4813 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 239: /* primary: tSYMBOL  */
#line 883 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new SymbolNode((yyvsp[0].s)); }
#line 4819 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 240: /* primary: tSTRING  */
#line 884 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new StringNode((yyvsp[0].s)); }
#line 4825 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 241: /* primary: ID '(' ')'  */
#line 885 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new FuncNode((yyvsp[-2].s), new NodeList); }
#line 4831 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 242: /* primary: ID '(' nonemptyexprlist trailingcomma ')'  */
#line 886 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new FuncNode((yyvsp[-4].s), (yyvsp[-2].nodelist)); }
#line 4837 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 243: /* primary: ID '(' var expr_nounarymath trailingcomma ')'  */
#line 887 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `obj(method arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[-2].node));
		(yyval.node) = new FuncNode((yyvsp[-5].s), args); }
#line 4848 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 244: /* primary: ID '(' var expr_nounarymath ',' nonemptyexprlist trailingcomma ')'  */
#line 893 "engines/director/lingo/lingo-gr.y"
                                                                                                {
		// This matches `obj(method arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-5].node));
		(yyval.node) = new FuncNode((yyvsp[-7].s), (yyvsp[-2].nodelist)); }
#line 4858 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 245: /* primary: ID tREFPAREN dotargs  */
#line 898 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode((yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 4864 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 246: /* primary: '(' expr ')'  */
#line 899 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = (yyvsp[-1].node); }
#line 4870 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 247: /* primary: tTHE ID  */
#line 900 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheNode((yyvsp[0].s)); }
#line 4876 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 252: /* dotted: dotbase tDOT tVARID  */
#line 912 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotProp((yyvsp[-2].node), (yyvsp[0].s)); }
#line 4882 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 253: /* dotted: dotbase tDOT tVARID tREFPAREN dotargs  */
#line 913 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotMethod((yyvsp[-4].node), (yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 4888 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 254: /* dotted: dotbase tINDEX expr ']'  */
#line 914 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotIndex((yyvsp[-3].node), (yyvsp[-1].node), nullptr); }
#line 4894 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 255: /* dotted: dotbase tINDEX expr tRANGE expr ']'  */
#line 915 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = dotIndex((yyvsp[-5].node), (yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4900 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 256: /* dotargs: ')'  */
#line 918 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.nodelist) = new NodeList; }
#line 4906 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 257: /* dotargs: nonemptyexprlist trailingcomma ')'  */
#line 919 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4912 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 258: /* cmdbase: CMDID  */
#line 923 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new VarNode((yyvsp[0].s)); }
#line 4918 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 259: /* cmdbase: CMDID tREFPAREN dotargs  */
#line 924 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode((yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 4924 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 260: /* cmdbase: tCMDTHE ID  */
#line 925 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNode((yyvsp[0].s)); }
#line 4930 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 261: /* cmdbase: '(' expr ')'  */
#line 926 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = (yyvsp[-1].node); }
#line 4936 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 263: /* cmddotted: cmdbase tDOT tVARID  */
#line 930 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotProp((yyvsp[-2].node), (yyvsp[0].s)); }
#line 4942 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 264: /* cmddotted: cmdbase tDOT tVARID tREFPAREN dotargs  */
#line 931 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotMethod((yyvsp[-4].node), (yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 4948 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 265: /* cmddotted: cmdbase tINDEX expr ']'  */
#line 932 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotIndex((yyvsp[-3].node), (yyvsp[-1].node), nullptr); }
#line 4954 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 266: /* cmddotted: cmdbase tINDEX expr tRANGE expr ']'  */
#line 933 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = dotIndex((yyvsp[-5].node), (yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4960 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 267: /* var: ID  */
#line 936 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new VarNode((yyvsp[0].s)); }
#line 4966 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 272: /* chunk: tFIELD simpleexpr tOF tCASTLIB simpleexpr  */
#line 946 "engines/director/lingo/lingo-gr.y"
                                                       {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[0].node));
		(yyval.node) = new FuncNode(new Common::String("field"), args);	}
#line 4976 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 273: /* chunk: tFIELD refargs  */
#line 951 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("field"), (yyvsp[0].nodelist)); }
#line 4982 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 274: /* chunk: tCAST simpleexpr tOF tCASTLIB simpleexpr  */
#line 952 "engines/director/lingo/lingo-gr.y"
                                                         {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[0].node));
		(yyval.node) = new FuncNode(new Common::String("cast"), args);	}
#line 4992 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 275: /* chunk: tCAST refargs  */
#line 957 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("cast"), (yyvsp[0].nodelist)); }
#line 4998 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 276: /* chunk: tMEMBER simpleexpr tOF tCASTLIB simpleexpr  */
#line 958 "engines/director/lingo/lingo-gr.y"
                                                           {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[0].node));
		(yyval.node) = new FuncNode(new Common::String("member"), args);	}
#line 5008 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 277: /* chunk: tMEMBER refargs  */
#line 963 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("member"), (yyvsp[0].nodelist)); }
#line 5014 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 278: /* chunk: tCASTLIB refargs  */
#line 964 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("castLib"), (yyvsp[0].nodelist)); }
#line 5020 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 279: /* chunk: tCHAR expr tOF simpleexpr  */
#line 965 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkChar, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 5027 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 280: /* chunk: tCHAR expr tTO expr tOF simpleexpr  */
#line 967 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkChar, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5034 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 281: /* chunk: tWORD expr tOF simpleexpr  */
#line 969 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkWord, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 5041 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 282: /* chunk: tWORD expr tTO expr tOF simpleexpr  */
#line 971 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkWord, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5048 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 283: /* chunk: tITEM expr tOF simpleexpr  */
#line 973 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkItem, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 5055 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 284: /* chunk: tITEM expr tTO expr tOF simpleexpr  */
#line 975 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkItem, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5062 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 285: /* chunk: tLINE expr tOF simpleexpr  */
#line 977 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkLine, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 5069 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 286: /* chunk: tLINE expr tTO expr tOF simpleexpr  */
#line 979 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkLine, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5076 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 287: /* chunk: tTHE tLAST chunktype inof simpleexpr  */
#line 981 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new TheLastNode((yyvsp[-2].chunktype), (yyvsp[0].node)); }
#line 5082 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 288: /* chunktype: tCHAR  */
#line 984 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.chunktype) = kChunkChar; }
#line 5088 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 289: /* chunktype: tWORD  */
#line 985 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.chunktype) = kChunkWord; }
#line 5094 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 290: /* chunktype: tITEM  */
#line 986 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.chunktype) = kChunkItem; }
#line 5100 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 291: /* chunktype: tLINE  */
#line 987 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.chunktype) = kChunkLine; }
#line 5106 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 292: /* object: tSCRIPT refargs  */
#line 990 "engines/director/lingo/lingo-gr.y"
                                { (yyval.node) = new FuncNode(new Common::String("script"), (yyvsp[0].nodelist)); }
#line 5112 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 293: /* object: tWINDOW refargs  */
#line 991 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("window"), (yyvsp[0].nodelist)); }
#line 5118 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 294: /* refargs: simpleexpr  */
#line 994 "engines/director/lingo/lingo-gr.y"
                                                                                {
		// This matches `ref arg` and `ref(arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[0].node));
		(yyval.nodelist) = args; }
#line 5128 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 295: /* refargs: '(' ')'  */
#line 999 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `ref()`
		(yyval.nodelist) = new NodeList; }
#line 5136 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 296: /* refargs: '(' expr ',' ')'  */
#line 1002 "engines/director/lingo/lingo-gr.y"
                           {
		// This matches `ref(arg,)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-2].node));
		(yyval.nodelist) = args; }
#line 5146 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 297: /* refargs: '(' expr ',' nonemptyexprlist trailingcomma ')'  */
#line 1007 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `ref(arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5155 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 298: /* the: tTHE ID tOF theobj  */
#line 1013 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new TheOfNode((yyvsp[-2].s), (yyvsp[0].node)); }
#line 5161 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 299: /* the: tTHE tNUMBER tOF theobj  */
#line 1014 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheOfNode(new Common::String("number"), (yyvsp[0].node)); }
#line 5167 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 304: /* theobj: tMENUITEM simpleexpr tOF tMENU simpleexpr  */
#line 1021 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new MenuItemNode((yyvsp[-3].node), (yyvsp[0].node)); }
#line 5173 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 305: /* theobj: tSOUND simpleexpr  */
#line 1022 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SoundNode((yyvsp[0].node)); }
#line 5179 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 306: /* theobj: tSPRITE simpleexpr  */
#line 1023 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SpriteNode((yyvsp[0].node)); }
#line 5185 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 307: /* menu: tMENU simpleexpr  */
#line 1026 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new MenuNode((yyvsp[0].node)); }
#line 5191 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 308: /* thedatetime: tTHE tABBREVIATED tDATE  */
#line 1028 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheDate); }
#line 5197 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 309: /* thedatetime: tTHE tABBREVIATED tTIME  */
#line 1029 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheTime); }
#line 5203 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 310: /* thedatetime: tTHE tABBREV tDATE  */
#line 1030 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheDate); }
#line 5209 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 311: /* thedatetime: tTHE tABBREV tTIME  */
#line 1031 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheTime); }
#line 5215 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 312: /* thedatetime: tTHE tABBR tDATE  */
#line 1032 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheDate); }
#line 5221 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 313: /* thedatetime: tTHE tABBR tTIME  */
#line 1033 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheTime); }
#line 5227 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 314: /* thedatetime: tTHE tLONG tDATE  */
#line 1034 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheLong, kTheDate); }
#line 5233 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 315: /* thedatetime: tTHE tLONG tTIME  */
#line 1035 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheLong, kTheTime); }
#line 5239 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 316: /* thedatetime: tTHE tSHORT tDATE  */
#line 1036 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheShort, kTheDate); }
#line 5245 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 317: /* thedatetime: tTHE tSHORT tTIME  */
#line 1037 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheShort, kTheTime); }
#line 5251 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 318: /* thenumberof: tTHE tNUMBER tOF tCHARS inof simpleexpr  */
#line 1041 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfChars, (yyvsp[0].node)); }
#line 5257 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 319: /* thenumberof: tTHE tNUMBER tOF tWORDS inof simpleexpr  */
#line 1042 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfWords, (yyvsp[0].node)); }
#line 5263 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 320: /* thenumberof: tTHE tNUMBER tOF tITEMS inof simpleexpr  */
#line 1043 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfItems, (yyvsp[0].node)); }
#line 5269 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 321: /* thenumberof: tTHE tNUMBER tOF tLINES inof simpleexpr  */
#line 1044 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfLines, (yyvsp[0].node)); }
#line 5275 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 322: /* thenumberof: tTHE tNUMBER tOF tMENUITEMS inof menu  */
#line 1045 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfMenuItems, (yyvsp[0].node)); }
#line 5281 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 323: /* thenumberof: tTHE tNUMBER tOF tMENUS  */
#line 1046 "engines/director/lingo/lingo-gr.y"
                                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfMenus, nullptr); }
#line 5287 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 324: /* thenumberof: tTHE tNUMBER tOF tXTRAS  */
#line 1047 "engines/director/lingo/lingo-gr.y"
                                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfXtras, nullptr); }
#line 5293 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 325: /* thenumberof: tTHE tNUMBER tOF tCASTLIBS  */
#line 1048 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheNumberOfNode(kNumberOfCastlibs, nullptr); }
#line 5299 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 326: /* thenumberof: tTHE tNUMBER tOF tMEMBERS  */
#line 1049 "engines/director/lingo/lingo-gr.y"
                                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfMembers, nullptr); }
#line 5305 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 327: /* thenumberof: tTHE tNUMBER tOF tMEMBERS tOF simpleexpr  */
#line 1050 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfMembers, (yyvsp[0].node)); }
#line 5311 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 330: /* writablethe: tTHE ID  */
#line 1055 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNode((yyvsp[0].s)); }
#line 5317 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 331: /* writablethe: tTHE ID tOF writabletheobj  */
#line 1056 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new TheOfNode((yyvsp[-2].s), (yyvsp[0].node)); }
#line 5323 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 333: /* writabletheobj: tMENU expr_noeq  */
#line 1060 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new MenuNode((yyvsp[0].node)); }
#line 5329 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 334: /* writabletheobj: tMENUITEM expr_noeq tOF tMENU expr_noeq  */
#line 1061 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new MenuItemNode((yyvsp[-3].node), (yyvsp[0].node)); }
#line 5335 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 335: /* writabletheobj: tSOUND expr_noeq  */
#line 1062 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SoundNode((yyvsp[0].node)); }
#line 5341 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 336: /* writabletheobj: tSPRITE expr_noeq  */
#line 1063 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SpriteNode((yyvsp[0].node)); }
#line 5347 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 337: /* writabletheobj: tMEMBERS  */
#line 1064 "engines/director/lingo/lingo-gr.y"
                                                                        { (yyval.node) = new VarNode(new Common::String("castMembers")); }
#line 5353 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 338: /* list: '[' exprlist ']'  */
#line 1067 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new ListNode((yyvsp[-1].nodelist)); }
#line 5359 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 339: /* list: '[' ':' ']'  */
#line 1068 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropListNode(new NodeList); }
#line 5365 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 340: /* list: '[' proplist ']'  */
#line 1069 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropListNode((yyvsp[-1].nodelist)); }
#line 5371 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 341: /* proplist: proppair  */
#line 1075 "engines/director/lingo/lingo-gr.y"
                                                        {
		NodeList *list = new NodeList;
		list->push_back((yyvsp[0].node));
		(yyval.nodelist) = list; }
#line 5380 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 342: /* proplist: proplist ',' proppair  */
#line 1079 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5388 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 343: /* proplist: proplist ',' expr  */
#line 1082 "engines/director/lingo/lingo-gr.y"
                                        {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5396 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 344: /* proppair: tSYMBOL ':' expr  */
#line 1087 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new PropPairNode(new SymbolNode((yyvsp[-2].s)), (yyvsp[0].node)); }
#line 5402 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 345: /* proppair: ID ':' expr  */
#line 1088 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropPairNode(new SymbolNode((yyvsp[-2].s)), (yyvsp[0].node)); }
#line 5408 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 346: /* proppair: tSTRING ':' expr  */
#line 1089 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropPairNode(new StringNode((yyvsp[-2].s)), (yyvsp[0].node)); }
#line 5414 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 347: /* proppair: tINT ':' expr  */
#line 1090 "engines/director/lingo/lingo-gr.y"
                                    { (yyval.node) = new PropPairNode(new IntNode((yyvsp[-2].i)), (yyvsp[0].node)); }
#line 5420 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 348: /* proppair: tFLOAT ':' expr  */
#line 1091 "engines/director/lingo/lingo-gr.y"
                                    { (yyval.node) = new PropPairNode(new FloatNode((yyvsp[-2].f)), (yyvsp[0].node)); }
#line 5426 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 349: /* unarymath: '+' simpleexpr  */
#line 1094 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = (yyvsp[0].node); }
#line 5432 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 350: /* unarymath: '-' simpleexpr  */
#line 1095 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new UnaryOpNode(LC::c_negate, (yyvsp[0].node)); }
#line 5438 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 355: /* expr: expr '+' expr  */
#line 1105 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_add, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5444 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 356: /* expr: expr '-' expr  */
#line 1106 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_sub, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5450 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 357: /* expr: expr '*' expr  */
#line 1107 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_mul, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5456 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 358: /* expr: expr '/' expr  */
#line 1108 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_div, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5462 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 359: /* expr: expr tMOD expr  */
#line 1109 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_mod, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5468 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 360: /* expr: expr '>' expr  */
#line 1110 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_gt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5474 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 361: /* expr: expr '<' expr  */
#line 1111 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_lt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5480 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 362: /* expr: expr tEQ expr  */
#line 1112 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_eq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5486 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 363: /* expr: expr tNEQ expr  */
#line 1113 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_neq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5492 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 364: /* expr: expr tGE expr  */
#line 1114 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_ge, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5498 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 365: /* expr: expr tLE expr  */
#line 1115 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_le, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5504 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 366: /* expr: expr tAND expr  */
#line 1116 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_and, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5510 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 367: /* expr: expr tOR expr  */
#line 1117 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_or, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5516 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 368: /* expr: expr '&' expr  */
#line 1118 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_ampersand, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5522 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 369: /* expr: expr tCONCAT expr  */
#line 1119 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_concat, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5528 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 370: /* expr: expr tCONTAINS expr  */
#line 1120 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_contains, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5534 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 371: /* expr: expr tSTARTS expr  */
#line 1121 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_starts, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5540 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 374: /* expr_nounarymath: expr_nounarymath '+' expr  */
#line 1130 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_add, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5546 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 375: /* expr_nounarymath: expr_nounarymath '-' expr  */
#line 1131 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_sub, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5552 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 376: /* expr_nounarymath: expr_nounarymath '*' expr  */
#line 1132 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mul, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5558 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 377: /* expr_nounarymath: expr_nounarymath '/' expr  */
#line 1133 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_div, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5564 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 378: /* expr_nounarymath: expr_nounarymath tMOD expr  */
#line 1134 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mod, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5570 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 379: /* expr_nounarymath: expr_nounarymath '>' expr  */
#line 1135 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_gt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5576 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 380: /* expr_nounarymath: expr_nounarymath '<' expr  */
#line 1136 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_lt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5582 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 381: /* expr_nounarymath: expr_nounarymath tEQ expr  */
#line 1137 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_eq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5588 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 382: /* expr_nounarymath: expr_nounarymath tNEQ expr  */
#line 1138 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_neq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5594 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 383: /* expr_nounarymath: expr_nounarymath tGE expr  */
#line 1139 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ge, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5600 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 384: /* expr_nounarymath: expr_nounarymath tLE expr  */
#line 1140 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_le, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5606 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 385: /* expr_nounarymath: expr_nounarymath tAND expr  */
#line 1141 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_and, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5612 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 386: /* expr_nounarymath: expr_nounarymath tOR expr  */
#line 1142 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_or, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5618 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 387: /* expr_nounarymath: expr_nounarymath '&' expr  */
#line 1143 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ampersand, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5624 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 388: /* expr_nounarymath: expr_nounarymath tCONCAT expr  */
#line 1144 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_concat, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5630 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 389: /* expr_nounarymath: expr_nounarymath tCONTAINS expr  */
#line 1145 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_contains, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5636 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 390: /* expr_nounarymath: expr_nounarymath tSTARTS expr  */
#line 1146 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_starts, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5642 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 393: /* expr_noeq: expr_noeq '+' expr_noeq  */
#line 1151 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_add, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5648 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 394: /* expr_noeq: expr_noeq '-' expr_noeq  */
#line 1152 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_sub, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5654 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 395: /* expr_noeq: expr_noeq '*' expr_noeq  */
#line 1153 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mul, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5660 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 396: /* expr_noeq: expr_noeq '/' expr_noeq  */
#line 1154 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_div, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5666 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 397: /* expr_noeq: expr_noeq tMOD expr_noeq  */
#line 1155 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mod, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5672 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 398: /* expr_noeq: expr_noeq '>' expr_noeq  */
#line 1156 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_gt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5678 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 399: /* expr_noeq: expr_noeq '<' expr_noeq  */
#line 1157 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_lt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5684 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 400: /* expr_noeq: expr_noeq tNEQ expr_noeq  */
#line 1158 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_neq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5690 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 401: /* expr_noeq: expr_noeq tGE expr_noeq  */
#line 1159 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ge, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5696 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 402: /* expr_noeq: expr_noeq tLE expr_noeq  */
#line 1160 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_le, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5702 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 403: /* expr_noeq: expr_noeq tAND expr_noeq  */
#line 1161 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_and, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5708 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 404: /* expr_noeq: expr_noeq tOR expr_noeq  */
#line 1162 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_or, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5714 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 405: /* expr_noeq: expr_noeq '&' expr_noeq  */
#line 1163 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ampersand, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5720 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 406: /* expr_noeq: expr_noeq tCONCAT expr_noeq  */
#line 1164 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_concat, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5726 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 407: /* expr_noeq: expr_noeq tCONTAINS expr_noeq  */
#line 1165 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_contains, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5732 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 408: /* expr_noeq: expr_noeq tSTARTS expr_noeq  */
#line 1166 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_starts, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5738 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 409: /* sprite: tSPRITE expr tINTERSECTS simpleexpr  */
#line 1169 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new IntersectsNode((yyvsp[-2].node), (yyvsp[0].node)); }
#line 5744 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 410: /* sprite: tSPRITE expr tWITHIN simpleexpr  */
#line 1170 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new WithinNode((yyvsp[-2].node), (yyvsp[0].node)); }
#line 5750 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 411: /* sprite: tSPRITE simpleexpr  */
#line 1172 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new SpriteNode((yyvsp[0].node)); }
#line 5756 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 412: /* exprlist: %empty  */
#line 1175 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.nodelist) = new NodeList; }
#line 5762 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 414: /* nonemptyexprlist: expr  */
#line 1179 "engines/director/lingo/lingo-gr.y"
                                                        {
		NodeList *list = new NodeList;
		list->push_back((yyvsp[0].node));
		(yyval.nodelist) = list; }
#line 5771 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 415: /* nonemptyexprlist: nonemptyexprlist ',' expr  */
#line 1183 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5779 "engines/director/lingo/lingo-gr.cpp"
    break;


#line 5783 "engines/director/lingo/lingo-gr.cpp"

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

#line 1188 "engines/director/lingo/lingo-gr.y"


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
