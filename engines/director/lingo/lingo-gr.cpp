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
  YYSYMBOL_99_ = 99,                       /* '<'  */
  YYSYMBOL_100_ = 100,                     /* '>'  */
  YYSYMBOL_101_ = 101,                     /* '&'  */
  YYSYMBOL_102_ = 102,                     /* '+'  */
  YYSYMBOL_103_ = 103,                     /* '-'  */
  YYSYMBOL_104_ = 104,                     /* '*'  */
  YYSYMBOL_105_ = 105,                     /* '/'  */
  YYSYMBOL_106_n_ = 106,                   /* '\n'  */
  YYSYMBOL_107_ = 107,                     /* ','  */
  YYSYMBOL_108_ = 108,                     /* '('  */
  YYSYMBOL_109_ = 109,                     /* ')'  */
  YYSYMBOL_110_ = 110,                     /* ']'  */
  YYSYMBOL_111_ = 111,                     /* '['  */
  YYSYMBOL_112_ = 112,                     /* ':'  */
  YYSYMBOL_YYACCEPT = 113,                 /* $accept  */
  YYSYMBOL_script = 114,                   /* script  */
  YYSYMBOL_scriptpartlist = 115,           /* scriptpartlist  */
  YYSYMBOL_scriptpart = 116,               /* scriptpart  */
  YYSYMBOL_macro = 117,                    /* macro  */
  YYSYMBOL_factory = 118,                  /* factory  */
  YYSYMBOL_method = 119,                   /* method  */
  YYSYMBOL_methodlist = 120,               /* methodlist  */
  YYSYMBOL_nonemptymethodlist = 121,       /* nonemptymethodlist  */
  YYSYMBOL_methodlistline = 122,           /* methodlistline  */
  YYSYMBOL_handler = 123,                  /* handler  */
  YYSYMBOL_endargdef = 124,                /* endargdef  */
  YYSYMBOL_CMDID = 125,                    /* CMDID  */
  YYSYMBOL_ID = 126,                       /* ID  */
  YYSYMBOL_idlist = 127,                   /* idlist  */
  YYSYMBOL_nonemptyidlist = 128,           /* nonemptyidlist  */
  YYSYMBOL_stmt = 129,                     /* stmt  */
  YYSYMBOL_stmt_insideif = 130,            /* stmt_insideif  */
  YYSYMBOL_stmtoneliner = 131,             /* stmtoneliner  */
  YYSYMBOL_proc = 132,                     /* proc  */
  YYSYMBOL_cmdargs = 133,                  /* cmdargs  */
  YYSYMBOL_trailingcomma = 134,            /* trailingcomma  */
  YYSYMBOL_frameargs = 135,                /* frameargs  */
  YYSYMBOL_asgn = 136,                     /* asgn  */
  YYSYMBOL_to = 137,                       /* to  */
  YYSYMBOL_definevars = 138,               /* definevars  */
  YYSYMBOL_ifstmt = 139,                   /* ifstmt  */
  YYSYMBOL_ifelsestmt = 140,               /* ifelsestmt  */
  YYSYMBOL_endif = 141,                    /* endif  */
  YYSYMBOL_loop = 142,                     /* loop  */
  YYSYMBOL_tell = 143,                     /* tell  */
  YYSYMBOL_when = 144,                     /* when  */
  YYSYMBOL_stmtlist = 145,                 /* stmtlist  */
  YYSYMBOL_nonemptystmtlist = 146,         /* nonemptystmtlist  */
  YYSYMBOL_stmtlistline = 147,             /* stmtlistline  */
  YYSYMBOL_stmtlist_insideif = 148,        /* stmtlist_insideif  */
  YYSYMBOL_nonemptystmtlist_insideif = 149, /* nonemptystmtlist_insideif  */
  YYSYMBOL_stmtlistline_insideif = 150,    /* stmtlistline_insideif  */
  YYSYMBOL_simpleexpr_nounarymath = 151,   /* simpleexpr_nounarymath  */
  YYSYMBOL_primary = 152,                  /* primary  */
  YYSYMBOL_dotbase = 153,                  /* dotbase  */
  YYSYMBOL_dotted = 154,                   /* dotted  */
  YYSYMBOL_dotargs = 155,                  /* dotargs  */
  YYSYMBOL_cmdbase = 156,                  /* cmdbase  */
  YYSYMBOL_cmddotted = 157,                /* cmddotted  */
  YYSYMBOL_var = 158,                      /* var  */
  YYSYMBOL_varorchunk = 159,               /* varorchunk  */
  YYSYMBOL_varorthe = 160,                 /* varorthe  */
  YYSYMBOL_chunk = 161,                    /* chunk  */
  YYSYMBOL_chunktype = 162,                /* chunktype  */
  YYSYMBOL_object = 163,                   /* object  */
  YYSYMBOL_refargs = 164,                  /* refargs  */
  YYSYMBOL_the = 165,                      /* the  */
  YYSYMBOL_theobj = 166,                   /* theobj  */
  YYSYMBOL_menu = 167,                     /* menu  */
  YYSYMBOL_thedatetime = 168,              /* thedatetime  */
  YYSYMBOL_thenumberof = 169,              /* thenumberof  */
  YYSYMBOL_inof = 170,                     /* inof  */
  YYSYMBOL_writablethe = 171,              /* writablethe  */
  YYSYMBOL_writabletheobj = 172,           /* writabletheobj  */
  YYSYMBOL_list = 173,                     /* list  */
  YYSYMBOL_proplist = 174,                 /* proplist  */
  YYSYMBOL_proppair = 175,                 /* proppair  */
  YYSYMBOL_unarymath = 176,                /* unarymath  */
  YYSYMBOL_simpleexpr = 177,               /* simpleexpr  */
  YYSYMBOL_expr = 178,                     /* expr  */
  YYSYMBOL_expr_nounarymath = 179,         /* expr_nounarymath  */
  YYSYMBOL_expr_noeq = 180,                /* expr_noeq  */
  YYSYMBOL_sprite = 181,                   /* sprite  */
  YYSYMBOL_exprlist = 182,                 /* exprlist  */
  YYSYMBOL_nonemptyexprlist = 183          /* nonemptyexprlist  */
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
#define YYFINAL  201
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   5637

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  113
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  71
/* YYNRULES -- Number of rules.  */
#define YYNRULES  403
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  791

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   353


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
     106,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   101,     2,
     108,   109,   104,   102,   107,   103,     2,   105,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   112,     2,
      99,     2,   100,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   111,     2,   110,     2,     2,     2,     2,     2,     2,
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
      95,    96,    97,    98
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   347,   347,   349,   355,   362,   363,   364,   365,   366,
     367,   396,   397,   402,   403,   406,   407,   410,   411,   414,
     420,   427,   428,   429,   434,   438,   442,   444,   448,   449,
     450,   457,   458,   459,   460,   461,   462,   463,   464,   465,
     466,   467,   468,   469,   470,   471,   472,   473,   474,   475,
     476,   477,   478,   479,   480,   481,   482,   483,   484,   485,
     486,   487,   488,   489,   490,   491,   492,   493,   494,   495,
     496,   497,   498,   499,   500,   501,   502,   503,   504,   505,
     508,   509,   510,   511,   512,   513,   514,   515,   516,   517,
     518,   519,   520,   521,   522,   523,   524,   525,   526,   527,
     530,   531,   532,   535,   539,   549,   550,   553,   554,   555,
     556,   557,   558,   561,   562,   563,   566,   567,   568,   569,
     570,   571,   572,   573,   574,   575,   576,   577,   578,   579,
     580,   585,   586,   587,   588,   589,   590,   591,   592,   593,
     594,   595,   596,   597,   598,   599,   600,   601,   602,   605,
     608,   613,   617,   623,   628,   631,   636,   640,   646,   653,
     653,   659,   664,   670,   676,   682,   690,   691,   692,   693,
     694,   695,   696,   697,   698,   706,   707,   708,   709,   710,
     711,   712,   715,   715,   717,   718,   719,   720,   721,   722,
     725,   729,   731,   735,   741,   745,   749,   753,   760,   762,
     764,   766,   768,   770,   772,   774,   776,   780,   784,   786,
     790,   792,   793,   797,   803,   810,   811,   814,   815,   819,
     825,   832,   833,   838,   839,   840,   841,   842,   843,   848,
     849,   850,   851,   852,   853,   854,   860,   865,   866,   867,
     868,   869,   872,   873,   879,   880,   881,   882,   885,   886,
     890,   891,   892,   893,   894,   897,   898,   899,   900,   903,
     905,   906,   909,   910,   913,   918,   919,   924,   925,   930,
     931,   932,   934,   936,   938,   940,   942,   944,   946,   948,
     951,   952,   953,   954,   957,   958,   961,   966,   969,   974,
     980,   981,   982,   983,   986,   987,   988,   989,   990,   993,
     995,   996,   997,   998,   999,  1000,  1001,  1002,  1003,  1004,
    1008,  1009,  1010,  1011,  1012,  1013,  1014,  1015,  1018,  1018,
    1020,  1021,  1024,  1025,  1026,  1027,  1028,  1031,  1032,  1033,
    1039,  1043,  1046,  1051,  1052,  1053,  1054,  1055,  1058,  1059,
    1062,  1063,  1067,  1068,  1069,  1070,  1071,  1072,  1073,  1074,
    1075,  1076,  1077,  1078,  1079,  1080,  1081,  1082,  1083,  1084,
    1085,  1092,  1093,  1094,  1095,  1096,  1097,  1098,  1099,  1100,
    1101,  1102,  1103,  1104,  1105,  1106,  1107,  1108,  1109,  1110,
    1113,  1114,  1115,  1116,  1117,  1118,  1119,  1120,  1121,  1122,
    1123,  1124,  1125,  1126,  1127,  1128,  1129,  1130,  1133,  1134,
    1137,  1138,  1141,  1145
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
  "tREFPAREN", "tRANGE", "tCMDTHE", "'<'", "'>'", "'&'", "'+'", "'-'",
  "'*'", "'/'", "'\\n'", "','", "'('", "')'", "']'", "'['", "':'",
  "$accept", "script", "scriptpartlist", "scriptpart", "macro", "factory",
  "method", "methodlist", "nonemptymethodlist", "methodlistline",
  "handler", "endargdef", "CMDID", "ID", "idlist", "nonemptyidlist",
  "stmt", "stmt_insideif", "stmtoneliner", "proc", "cmdargs",
  "trailingcomma", "frameargs", "asgn", "to", "definevars", "ifstmt",
  "ifelsestmt", "endif", "loop", "tell", "when", "stmtlist",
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

#define YYPACT_NINF (-627)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-321)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    3877,  -627,  4482,  -627,  -627,  -627,  -627,  -627,  -627,  3557,
    -627,     8,  -627,  4482,  2585,  3557,  2693,  -627,  -627,  4482,
     964,  -627,     7,  -627,  -627,  2801,   178,  3665,  -627,   -46,
    -627,  -627,  4482,  2801,  2585,  4482,  -627,  -627,  -627,  -627,
    -627,  -627,  -627,  -627,  -627,  -627,  -627,  -627,  -627,  -627,
    -627,  -627,  -627,  -627,  -627,  -627,  -627,  -627,  -627,  -627,
    -627,  -627,  -627,  2693,  4482,  4482,   -43,  4372,  4482,  -627,
    2693,    86,  3877,  -627,  -627,  -627,  -627,  1721,  -627,  -627,
    -627,  -627,  -627,  -627,  -627,  -627,  -627,  -627,  -627,   126,
     -21,  -627,  -627,  -627,  -627,  -627,  -627,  -627,  -627,  -627,
    -627,  -627,  -627,  -627,  -627,  -627,  -627,  -627,  -627,  -627,
    -627,  -627,  -627,  -627,  -627,   139,  -627,  -627,  -627,  -627,
    -627,  -627,  2909,  2909,  2909,  2909,  2693,  2693,  2693,  2693,
    4567,  2693,  1072,   -47,  -627,   168,     5,  -627,    17,  -627,
       9,    20,  -627,  -627,    34,   -60,  2909,  2909,  2693,  2693,
    3017,  4652,  2693,  3017,  3017,  1937,    42,    43,  -627,   170,
     210,  -627,  -627,  -627,  -627,  -627,  -627,  -627,  1181,  -627,
      19,    45,  4931,  4482,    21,  -627,   490,    47,    49,  1289,
    4482,  2693,  4482,    31,    62,    31,  -627,  -627,    51,    52,
    1397,    54,    55,    56,   155,    57,  4482,  -627,  -627,    60,
    5152,  -627,  -627,  2693,  2045,    58,  1505,   128,  2693,  2693,
    -627,  -627,  4482,  2153,  -627,   105,  -627,   116,  -627,   146,
    -627,  -627,  4711,  4733,  4772,  4794,    48,  -627,  5165,    76,
      96,   118,   120,    69,   -19,    99,  -627,  5451,   124,   137,
    2045,  2261,   241,  2693,  -627,   160,  -627,  -627,   166,  -627,
     177,  -627,  4482,  -627,  -627,  1613,  5451,  -627,   -34,    50,
      53,    88,   162,   255,   257,  5430,  -627,  -627,  -627,  3449,
    5087,   191,  -627,   193,  -627,   273,  2693,  2693,  2693,  2693,
    2693,  2693,  2693,  2693,  2693,  2693,  2693,  2693,  2693,  2693,
    2693,  2693,  2693,  2693,  -627,  -627,  5189,  -627,  -627,   205,
    -627,  3768,    63,  -627,   207,  -627,   213,  -627,   216,  -627,
    3557,  3557,  3557,    37,   646,   237,  -627,  -627,  2693,  2693,
     220,    16,   225,  -627,  2693,   228,  -627,   229,  -627,   235,
    -627,   236,  4372,  3976,   264,  -627,    70,  3125,  2693,  -627,
    5265,  -627,  -627,   256,   268,  -627,   279,  4955,  5293,  -627,
    -627,  5124,   362,   363,   364,  3017,  2693,  3017,  2693,  3017,
    2693,  3017,  2693,  -627,  -627,  -627,  -627,   114,  -627,  2693,
    2693,  2693,  2693,  -627,  2693,  3233,  -627,  -627,  2693,  -627,
    -627,  3449,   256,   284,  4992,  -627,  -627,  -627,  -627,   352,
    5471,  -627,  -627,  -627,  -627,  -627,  -627,  -627,  -627,  -627,
    -627,  1829,  3341,  3017,  3017,  5230,  2369,  -627,  -627,  2693,
     134,   134,   134,   134,  5512,  5512,  -627,    68,   134,   134,
     134,   134,    68,   138,   138,  -627,  -627,   256,  2693,  2693,
    2693,  2693,  2693,  2693,  2693,  2693,  2693,  2693,  2693,  2693,
    2693,  2693,  2693,  2693,  2693,  2693,  -627,  -627,   276,  4273,
     365,   281,  3976,  -627,  -627,  -627,   282,    72,    74,  -627,
     283,    78,   286,    79,  2693,  2693,   287,  3976,  3125,  5327,
     739,    16,  4482,  4482,  -627,  -627,  -627,    16,  -627,  -627,
    5355,  -627,  -627,  -627,  3976,  -627,  -627,  -627,   298,  3976,
    -627,  -627,   288,  3976,  2693,  2693,  2693,  2693,   348,  -627,
    5368,  -627,  2693,   289,  -627,  2045,  2693,  -627,  -627,  2477,
    3017,  3017,  3017,  -627,  3715,  -627,  4833,  -627,  4855,  -627,
    4894,  -627,  -627,  3017,  5451,  5451,  5451,  5451,  5451,  -627,
    5451,  5451,  5252,   290,  2045,  2693,  -627,  2693,   114,   114,
     114,   114,  3017,  -627,  3017,   114,  -627,  -627,  3017,  3017,
    -627,  -627,  -627,  -627,  -627,  -627,  2693,   291,  -627,   256,
    5451,  -627,   134,   134,   134,   134,  5512,  5512,  -627,    68,
     134,   134,   134,   134,    68,   138,   138,  -627,  -627,   256,
    4273,  -627,  -627,    14,  4273,  -627,  4075,  3976,  -627,  -627,
     295,  -627,  -627,   296,  -627,  -627,   297,  -627,   764,  4429,
    3976,   305,  -627,  -627,   300,  -627,  -627,   143,  4482,  -627,
    -627,   315,   302,  -627,  3976,   388,  -627,  5491,  -627,  4916,
    5491,  5491,  2693,  -627,  -627,  -627,  5021,  -627,   256,  -627,
    -627,  -627,  3017,  3017,  3017,  3017,  -627,  2693,   301,  -627,
    -627,  5058,  5451,  3017,  3017,  3017,  3017,  -627,   373,   336,
    -627,  -627,   256,  -627,   309,  -627,   321,  4174,   314,  -627,
    -627,  4273,  -627,  -627,  -627,  -627,  -627,   316,  3976,   384,
    2693,   333,   322,  -627,  -627,    81,   324,  -627,   423,  4482,
    2693,  2693,  2693,  2693,  2693,  2693,  2693,  2693,  2693,  2693,
    2693,  2693,  2693,  2693,  2693,  2693,   360,  5389,  -627,   325,
    -627,  -627,  -627,  -627,   256,  -627,  -627,  -627,  -627,  -627,
    -627,   367,  3017,  -627,   326,  -627,  -627,  4273,  -627,  -627,
     321,  3976,   353,  2693,   777,   337,  -627,   344,  3976,  -627,
    4482,   200,   312,   312,   312,  5532,  5532,  -627,   123,   312,
     312,   312,   312,   123,   147,   147,  -627,  -627,  2693,  -627,
    -627,   342,  3017,  -627,   321,  -627,   366,   347,  3823,   349,
    3976,  -627,  3976,  -627,   202,  -627,  5491,  -627,  -627,  -627,
     350,  -627,   355,  3976,  3976,   368,  -627,  -627,  -627,  3976,
     371,   372,   358,   374,   369,   375,  -627,   376,  -627,  -627,
    -627
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,    31,    28,    37,    44,    66,    75,    56,    38,    42,
      43,     0,    45,   100,   149,    46,     0,    47,    49,     0,
       0,    60,    61,    63,    64,   149,    65,     0,    73,     0,
      76,    74,     0,   149,   149,   100,    35,    36,    39,    40,
      50,    51,    53,    54,    78,    79,    32,    33,    34,    55,
      68,    41,    52,    57,    58,    59,    62,    71,    72,    69,
      70,    48,    77,     0,   100,     0,     0,    67,     0,     5,
       0,     0,     2,     3,     6,     7,     8,   149,     9,   105,
     107,   113,   114,   115,   108,   109,   110,   111,   112,     0,
     254,    82,    42,    81,    83,    85,    86,    46,    87,    89,
      96,    61,    95,    65,    97,    99,    84,    92,    93,    88,
      98,    94,    91,    90,    67,     0,    80,    29,   229,   230,
     232,   231,    37,    44,    56,    38,    39,    50,    53,    78,
      71,     0,   400,   259,   242,     0,   243,   240,     0,   241,
       0,     0,   135,   103,     0,   101,    66,    75,    45,    60,
       0,    71,    70,     0,     0,     0,     0,     0,   340,   223,
     224,   226,   227,   228,   292,   293,   341,   342,   159,   343,
     243,     0,     0,   100,     0,   137,     0,     0,     0,   159,
       0,     0,    71,   243,   240,     0,   263,   210,     0,     0,
     159,     0,     0,     0,     0,     0,   100,   106,   145,   252,
       0,     1,     4,     0,     0,     0,   159,     0,     0,     0,
     146,    10,     0,     0,   267,   286,   265,   286,   269,   286,
     270,   286,     0,     0,     0,     0,    52,   239,     0,   229,
     230,   232,   231,     0,   259,     0,   330,   402,     0,   401,
       0,     0,     0,     0,   147,     0,   141,   136,     0,   133,
       0,   184,   102,   284,   285,   161,   162,   225,    32,    33,
      34,    55,    68,    62,   239,     0,   338,   339,   154,   240,
       0,     0,   120,     0,   122,    63,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   160,   150,   361,   159,   362,   148,     0,
     143,     0,     0,   138,     0,   139,     0,   131,     0,   118,
      49,    35,    36,     0,     0,   239,   182,   183,     0,     0,
       0,    17,     0,   128,    76,     0,   124,     0,   126,     0,
     188,     0,     0,   211,     0,   186,     0,     0,     0,   253,
       0,   248,   251,   159,     0,   116,   255,     0,     0,    30,
     287,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   280,   282,   283,   281,     0,   238,     0,
       0,     0,     0,   328,     0,     0,   329,   327,     0,   237,
     233,   240,   159,   244,     0,   142,   134,   185,   104,    63,
     165,   300,   301,   302,   303,   304,   305,   306,   307,   308,
     309,     0,     0,     0,     0,   159,     0,   121,   123,     0,
     353,   354,   351,   352,   355,   356,   348,   358,   359,   360,
     350,   349,   357,   344,   345,   346,   347,   159,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   160,   152,   144,     0,   217,
     190,     0,   211,   140,   132,   119,   243,   240,     0,   261,
     243,     0,   243,     0,     0,     0,     0,   211,     0,     0,
       0,    17,    28,     0,    21,    22,    13,    18,    19,   129,
       0,   125,   127,   189,   211,   207,   215,   216,     0,   212,
     213,   187,     0,   211,    57,    58,    69,    70,     0,   322,
       0,   174,   160,     0,   117,     0,     0,   257,   175,     0,
       0,     0,     0,   271,     0,   275,     0,   277,     0,   273,
       0,   318,   319,     0,   336,   337,   335,   333,   334,   331,
     332,   403,   159,     0,     0,     0,   246,     0,    40,    51,
      54,    79,    57,   315,    58,    59,   316,   317,    69,    70,
     291,   295,   294,   290,   398,   399,   160,     0,   155,   159,
     164,   151,   372,   373,   370,   371,   374,   375,   367,   377,
     378,   379,   369,   368,   376,   363,   364,   365,   366,   159,
     217,   221,   222,   197,   218,   219,     0,   211,    11,   179,
       0,   166,   180,     0,   168,   181,     0,   170,     0,     0,
     211,     0,   321,   178,     0,   172,    14,     0,   100,    20,
     130,     0,     0,   214,   211,    26,   380,   323,   381,     0,
     325,   326,     0,   176,   249,   256,     0,   288,   159,   266,
     264,   268,     0,     0,     0,     0,   279,   160,     0,   234,
     245,     0,   163,     0,     0,     0,     0,   299,     0,     0,
     297,   298,   159,   157,     0,   153,   197,     0,     0,   191,
     220,   217,   193,    12,   167,   169,   171,     0,   211,     0,
       0,     0,     0,   173,    23,     0,     0,   208,    27,    28,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   258,     0,
     272,   276,   278,   274,   159,   235,   247,   310,   312,   313,
     311,     0,     0,   314,     0,   156,   192,   217,   195,   198,
     197,   211,     0,     0,     0,     0,   199,     0,   211,   209,
      28,     0,   390,   391,   389,   392,   393,   386,   395,   396,
     397,   388,   387,   394,   382,   383,   384,   385,     0,   177,
     289,     0,     0,   158,   197,   194,     0,     0,     0,     0,
     211,   200,   211,    15,     0,    24,   324,   236,   296,   196,
       0,   205,     0,   211,   211,     0,    16,    25,   206,   211,
       0,     0,     0,     0,     0,     0,   201,     0,   203,   202,
     204
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -627,  -627,  -627,   382,  -627,  -627,  -627,    -5,  -627,    -9,
    -627,  -448,     0,     1,   -30,  -627,     2,  -438,   -59,  -627,
     244,  -292,   435,  -627,   285,  -627,  -627,  -627,  -626,  -627,
    -627,  -627,  -302,  -627,   -11,  -563,  -627,  -105,  -152,     4,
    -627,    13,  -234,  -627,  -627,   -17,     6,  -627,    61,  -627,
    -627,   -28,  -627,    83,  -169,  -627,  -627,  -249,  -627,    15,
    -627,  -627,   111,  -627,   215,    67,  -240,   -49,  -167,  -627,
    -125
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,    71,    72,    73,    74,    75,   475,   476,   477,   478,
      76,   115,   116,   133,   144,   145,   487,    79,    80,    81,
     156,   294,   157,    82,   318,    83,    84,    85,   659,    86,
      87,    88,   488,   489,   490,   583,   584,   585,   158,   159,
     135,   160,   342,    89,    90,   137,   458,   185,   161,   367,
     162,   214,   163,   550,   551,   164,   165,   523,   186,   498,
     139,   235,   236,   166,   167,   237,   296,   617,   169,   238,
     343
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      77,   297,    78,   117,   446,   193,   379,   239,   198,   140,
     184,   582,   297,   134,   143,   390,   295,   656,   245,   134,
     173,   248,   136,   297,   607,   472,   209,   295,   170,   405,
     716,   134,   657,   188,   195,   250,   143,   391,   295,   297,
     183,   177,   141,   271,   273,   392,   299,   252,   306,   240,
     308,   503,   320,   322,   295,   325,   327,   329,   334,   344,
     187,   241,   464,   197,   451,   143,   196,    77,   316,   199,
     138,   492,    77,  -260,    78,   590,   171,   240,   317,   593,
     596,   168,   727,   172,   465,   210,   201,   176,   297,   241,
     533,   337,   179,   374,   755,   216,   218,   220,   720,  -262,
     190,   168,   297,   295,   658,   473,   363,   338,   364,  -262,
     365,   244,   366,   557,   142,   247,   382,   295,   253,   254,
     282,   393,   474,   246,   395,   298,   249,   303,   769,   394,
     194,   227,   396,   234,   346,   561,   352,   200,   269,   521,
     251,   532,   582,   302,   206,   522,   582,   353,   272,   274,
     588,   300,   264,   307,   754,   309,   331,   321,   323,   397,
     326,   328,   330,   335,   345,   601,   336,   398,   427,   452,
     289,   290,   291,   292,   143,   685,   493,   354,  -260,   373,
     591,   313,   611,   315,   594,   597,   282,   728,   369,   283,
     282,   615,   332,   222,   223,   224,   225,   143,   228,   685,
     276,   277,   278,   279,   280,   281,   375,   282,   370,   376,
     283,   284,   285,   349,   297,   255,   256,   180,   181,   265,
     207,   208,   270,   582,   381,   692,   693,   694,   695,   295,
     371,   731,   372,   399,   377,   288,   289,   290,   291,   292,
     638,   400,   291,   292,   378,   211,   212,   383,   314,   674,
     212,   694,   695,   388,   286,   287,   288,   289,   290,   291,
     292,   333,   242,   243,  -242,  -242,   385,   654,   468,   178,
     340,   625,   386,   485,  -320,   347,   348,   189,   191,   582,
     351,   559,   764,   387,  -320,   663,   401,   655,   402,   643,
     644,   645,   646,   457,   457,   457,   649,   407,   671,   408,
     640,    77,   409,   450,  -243,  -243,   765,   212,   777,   212,
     384,   447,   678,   453,   134,   134,   134,   461,   463,   454,
     579,   205,   455,   456,   460,   462,   471,   618,   618,   618,
     618,   479,    77,    77,   481,   482,   699,   215,   217,   219,
     221,   483,   484,   410,   411,   412,   413,   414,   415,   416,
     417,   418,   419,   420,   421,   422,   423,   424,   425,   426,
     714,   221,   221,   502,   685,   257,   722,   686,   266,   267,
     491,   459,   459,   459,   504,   505,   234,   510,   511,   512,
     534,   537,   580,   586,   628,   469,   470,   587,   589,   592,
     612,   480,   595,   600,   614,   622,   672,   679,   624,   639,
     653,   664,   665,   666,   711,   500,   673,   676,   677,   712,
     705,   658,   751,   691,   692,   693,   694,   695,   715,   756,
     719,   723,   721,   514,   725,   516,   763,   518,   726,   520,
     729,   652,   730,   748,   750,   753,   524,   525,   526,   527,
     752,   528,   530,   761,   757,   531,   619,   620,   621,    77,
     762,   767,    77,   771,   202,   774,   778,   770,   775,   782,
     776,   779,   784,   785,   786,   787,   606,    77,   609,   192,
     319,   780,   781,   117,   608,   788,   560,   783,   613,   660,
     713,   789,   790,   602,    77,   553,   529,     0,     0,    77,
       0,   304,     0,    77,     0,   562,   563,   564,   565,   566,
     567,   568,   569,   570,   571,   572,   573,   574,   575,   576,
     577,   578,   704,   618,   618,   618,   618,   618,   618,   618,
     618,   618,   618,   618,   618,   618,   618,   618,   618,     0,
       0,   598,   599,     0,     0,   276,   277,   278,   279,   280,
     281,     0,   282,     0,     0,   283,   284,   285,     0,     0,
       0,     0,   499,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   531,
     513,     0,   515,   626,   517,     0,   519,     0,   675,     0,
      77,   618,     0,     0,    77,     0,    77,    77,   662,   286,
     287,   288,   289,   290,   291,   292,   305,     0,     0,     0,
      77,     0,   641,     0,   642,     0,     0,     0,     0,   143,
       0,     0,     0,     0,    77,     0,   552,   552,   554,   555,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   732,   733,   734,   735,   736,   737,   738,   739,   740,
     741,   742,   743,   744,   745,   746,   747,   466,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    77,     0,   718,
       0,    77,     0,     0,     0,     0,     0,     0,    77,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     117,     0,     0,   499,     0,     0,     0,     0,     0,   697,
       0,   276,   277,   278,   279,   280,   281,     0,   282,   766,
       0,   283,   284,   285,     0,     0,     0,     0,     0,   616,
     616,   616,   616,     0,     0,     0,     0,    77,     0,     0,
       0,    77,     0,     0,     0,   629,   630,   631,    77,     0,
       0,   117,     0,     0,     0,     0,     0,   724,   636,     0,
     604,     0,     0,     0,     0,   286,   287,   288,   289,   290,
     291,   292,   467,     0,     0,     0,     0,   647,     0,   648,
      77,     0,    77,   650,   651,   667,     0,     0,     0,     0,
       0,     0,     0,    77,    77,     0,     0,     0,   759,    77,
       0,     0,     0,     0,   276,   277,   278,   279,   280,   281,
     758,   282,     0,     0,   283,   284,   285,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   276,
     277,   278,   279,   280,   281,     0,   282,     0,     0,   283,
     284,   285,   276,   277,   278,   279,   280,   281,     0,   282,
       0,     0,   283,   284,   285,     0,     0,     0,   286,   287,
     288,   289,   290,   291,   292,   605,     0,   700,   701,   702,
     703,     0,     0,     0,     0,     0,     0,     0,   707,   708,
     709,   710,     0,   286,   287,   288,   289,   290,   291,   292,
     668,     0,     0,     0,     0,     0,   286,   287,   288,   289,
     290,   291,   292,   760,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   616,   616,   616,   616,   616,
     616,   616,   616,   616,   616,   616,   616,   616,   616,   616,
     616,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   647,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   616,     0,   174,     0,   768,   118,   119,
       1,   120,   121,    91,   122,   123,   146,   147,   124,   125,
      92,    10,    93,    94,    12,    95,    96,    97,    98,    17,
      18,    99,   100,    21,   101,    23,    24,   102,   103,   104,
     105,    28,     0,    30,    31,   106,   107,   108,   109,     0,
       0,     0,     0,     0,     0,   150,     0,    36,    37,     0,
       0,     0,   126,    39,   127,    41,   128,    43,   129,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   151,    58,     0,     0,    59,   152,    61,    62,
     110,   111,   112,   113,     0,     0,     0,   114,     0,     0,
       0,     0,     0,     0,     0,     0,   153,   154,     0,     0,
     175,     0,   131,     0,     0,   132,   229,   230,     1,   231,
     232,    91,   122,   123,   146,   147,   124,   125,    92,    10,
      93,    94,    12,    95,    96,    97,    98,    17,    18,    99,
     100,    21,   101,    23,    24,   102,   103,   104,   105,    28,
       0,    30,    31,   106,   107,   108,   109,     0,     0,     0,
       0,     0,     0,   150,     0,    36,    37,     0,     0,     0,
     126,    39,   127,    41,   128,    43,   129,    45,    46,    47,
      48,    49,    50,    51,    52,    53,     0,    54,    55,    56,
     151,    58,     0,     0,    59,   152,    61,    62,   110,   111,
     112,   113,     0,     0,     0,   114,     0,     0,     0,     0,
       0,     0,     0,     0,   153,   154,     0,     0,     0,     0,
     131,     0,     0,   132,   233,   118,   119,     1,   120,   121,
      91,   122,   123,   146,   147,   124,   125,    92,    10,    93,
      94,    12,    95,    96,    97,    98,    17,    18,    99,   100,
      21,   101,   275,    24,   102,   103,   104,   105,    28,     0,
      30,    31,   106,   107,   108,   109,   276,   277,   278,   279,
     280,   281,   150,   282,    36,    37,   283,   284,   285,   126,
      39,   127,    41,   128,    43,   129,    45,    46,    47,    48,
      49,    50,    51,    52,    53,     0,    54,    55,    56,   151,
      58,     0,     0,    59,   152,    61,    62,   110,   111,   112,
     113,     0,     0,     0,   114,     0,     0,     0,     0,     0,
     286,   287,   288,   289,   290,   291,   292,     0,   293,   131,
       0,     0,   132,   118,   119,     1,   120,   121,    91,   122,
     123,   146,   147,   124,   125,    92,    10,    93,    94,    12,
      95,    96,    97,    98,    17,   310,    99,   100,    21,   101,
      23,    24,   102,   103,   104,   105,    28,     0,    30,    31,
     106,   107,   108,   109,   276,   277,   278,   279,   280,   281,
     150,   282,   311,   312,   283,   284,   285,   126,    39,   127,
      41,   128,    43,   129,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,   151,    58,     0,
       0,    59,   152,    61,    62,   110,   111,   112,   113,     0,
       0,     0,   114,     0,     0,     0,     0,     0,   286,   287,
     288,   289,   290,   291,   292,     0,   293,   131,     0,     0,
     132,   118,   119,     1,   120,   121,    91,   122,   123,   146,
     147,   124,   125,    92,    10,    93,    94,    12,    95,    96,
      97,    98,    17,    18,    99,   100,    21,   101,    23,    24,
     102,   103,   104,   105,    28,     0,   324,    31,   106,   107,
     108,   109,   276,   277,   278,   279,   280,   281,   150,   282,
      36,    37,   283,   284,   285,   126,    39,   127,    41,   128,
      43,   129,    45,    46,    47,    48,    49,    50,    51,    52,
      53,     0,    54,    55,    56,   151,    58,     0,     0,    59,
     152,    61,    62,   110,   111,   112,   113,     0,     0,     0,
     114,     0,     0,     0,     0,     0,   286,   287,   288,   289,
     290,   291,   292,     0,   293,   131,     0,     0,   132,   118,
     119,     1,   120,   121,    91,   122,   123,   146,   147,   124,
     125,    92,    10,    93,    94,    12,    95,    96,    97,    98,
      17,    18,    99,   100,    21,   101,    23,    24,   102,   103,
     104,   105,    28,     0,    30,    31,   106,   107,   108,   109,
     276,   277,   278,   279,   280,   281,   150,   282,    36,    37,
     283,   284,   285,   126,    39,   127,    41,   128,    43,   129,
      45,    46,    47,    48,    49,    50,    51,    52,    53,     0,
      54,    55,    56,   151,    58,     0,     0,    59,   152,    61,
      62,   110,   111,   112,   113,     0,     0,     0,   114,     0,
       0,     0,     0,     0,   286,   287,   288,   289,   290,   291,
     292,     0,   293,   131,     0,     0,   132,   118,   119,     1,
     120,   121,    91,   122,   123,   146,   147,   124,   125,    92,
      10,    93,    94,    12,    95,    96,    97,    98,    17,    18,
      99,   100,    21,   101,   389,    24,   102,   103,   104,   105,
      28,     0,    30,    31,   106,   107,   108,   109,   276,   277,
     278,   279,   280,   281,   150,   282,    36,    37,   283,   284,
     285,   126,    39,   127,    41,   128,    43,   129,    45,    46,
      47,    48,    49,    50,    51,    52,    53,     0,    54,    55,
      56,   151,    58,     0,     0,    59,   152,    61,    62,   110,
     111,   112,   113,     0,     0,     0,   114,     0,     0,     0,
       0,     0,   286,   287,   288,   289,   290,   291,   292,     0,
       0,   131,     0,     0,   132,   118,   119,     1,   120,   121,
      91,   122,   123,   146,   147,   124,   125,    92,    10,    93,
      94,    12,    95,    96,    97,    98,    17,    18,    99,   100,
      21,   101,    23,    24,   102,   103,   104,   105,    28,     0,
      30,    31,   106,   107,   108,   109,     0,     0,   203,     0,
       0,     0,   150,     0,    36,    37,     0,     0,     0,   126,
      39,   127,    41,   128,    43,   129,    45,    46,    47,    48,
      49,    50,    51,    52,    53,     0,    54,    55,    56,   151,
      58,     0,     0,    59,   152,    61,    62,   110,   111,   112,
     113,     0,     0,     0,   114,  -250,  -250,   204,     0,     0,
       0,     0,     0,   153,   154,     0,     0,     0,     0,   155,
       0,     0,   132,   118,   119,     1,   120,   121,    91,   122,
     123,   146,   147,   124,   125,    92,    10,    93,    94,    12,
      95,    96,    97,    98,    17,    18,    99,   100,    21,   101,
      23,    24,   102,   103,   104,   105,    28,     0,    30,    31,
     106,   107,   108,   109,     0,     0,     0,     0,     0,     0,
     150,     0,    36,    37,     0,     0,     0,   126,   538,   127,
     539,   128,   540,   129,   541,    46,    47,    48,    49,    50,
      51,    52,   542,   543,   544,   545,    56,   151,    58,   546,
     547,   548,   549,    61,    62,   110,   111,   112,   113,     0,
       0,     0,   114,     0,     0,     0,     0,     0,     0,     0,
       0,   153,   154,     0,     0,     0,     0,   131,     0,     0,
     132,   118,   119,     1,   120,   121,    91,   122,   123,   146,
     147,   124,   125,    92,    10,    93,    94,    12,    95,    96,
      97,    98,    17,    18,    99,   100,    21,   101,    23,    24,
     102,   103,   104,   105,    28,     0,    30,    31,   106,   107,
     108,   109,     0,     0,     0,     0,     0,     0,   150,     0,
      36,    37,     0,     0,     0,   126,    39,   127,    41,   128,
      43,   129,    45,    46,    47,    48,    49,    50,    51,    52,
      53,     0,    54,    55,    56,   151,    58,     0,     0,    59,
     152,    61,    62,   110,   111,   112,   113,     0,     0,     0,
     114,     0,     0,     0,     0,     0,     0,     0,     0,   153,
     154,     0,     0,     0,     0,   131,   268,     0,   132,   118,
     119,     1,   120,   121,    91,   122,   123,   146,   147,   124,
     125,    92,    10,    93,    94,    12,    95,    96,    97,    98,
      17,    18,    99,   100,    21,   101,    23,    24,   102,   103,
     104,   105,    28,     0,    30,    31,   106,   107,   108,   109,
       0,     0,     0,     0,     0,     0,   150,     0,    36,    37,
       0,     0,     0,   126,    39,   127,    41,   128,    43,   129,
      45,    46,    47,    48,    49,    50,    51,    52,    53,     0,
      54,    55,    56,   151,    58,     0,     0,    59,   152,    61,
      62,   110,   111,   112,   113,     0,     0,     0,   114,     0,
       0,     0,     0,     0,     0,     0,     0,   153,   154,     0,
       0,     0,     0,   131,   341,     0,   132,   118,   119,     1,
     120,   121,    91,   122,   123,   146,   147,   124,   125,    92,
      10,    93,    94,    12,    95,    96,    97,    98,    17,    18,
      99,   100,    21,   101,    23,    24,   102,   103,   104,   105,
      28,     0,    30,    31,   106,   107,   108,   109,     0,     0,
       0,     0,     0,     0,   150,     0,    36,    37,     0,     0,
       0,   126,    39,   127,    41,   128,    43,   129,    45,    46,
      47,    48,    49,    50,    51,    52,    53,     0,    54,    55,
      56,   151,    58,     0,     0,    59,   152,    61,    62,   110,
     111,   112,   113,     0,     0,     0,   114,     0,     0,     0,
       0,     0,     0,     0,     0,   153,   154,     0,     0,     0,
       0,   131,   350,     0,   132,   118,   119,     1,   120,   121,
      91,   122,   123,   146,   147,   124,   125,    92,    10,    93,
      94,    12,    95,    96,    97,    98,    17,    18,    99,   100,
      21,   101,    23,    24,   102,   103,   104,   105,    28,     0,
      30,    31,   106,   107,   108,   109,     0,     0,     0,     0,
       0,     0,   150,     0,    36,    37,     0,     0,     0,   126,
      39,   127,    41,   128,    43,   129,    45,    46,    47,    48,
      49,    50,    51,    52,    53,     0,    54,    55,    56,   151,
      58,     0,     0,    59,   152,    61,    62,   110,   111,   112,
     113,     0,     0,     0,   114,     0,     0,     0,     0,     0,
       0,     0,     0,   153,   154,     0,     0,     0,     0,   131,
     380,     0,   132,   118,   119,     1,   120,   121,    91,   122,
     123,   146,   147,   124,   125,    92,    10,    93,    94,    12,
      95,    96,    97,    98,    17,    18,    99,   100,    21,   101,
      23,    24,   102,   103,   104,   105,    28,     0,    30,    31,
     106,   107,   108,   109,     0,     0,     0,     0,     0,     0,
     150,     0,    36,    37,     0,     0,     0,   126,    39,   127,
      41,   128,    43,   129,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,   151,    58,     0,
       0,    59,   152,    61,    62,   110,   111,   112,   113,     0,
       0,     0,   114,     0,     0,     0,     0,     0,     0,     0,
       0,   153,   154,     0,     0,     0,     0,   131,   558,     0,
     132,   118,   119,     1,   120,   121,    91,   122,   123,   146,
     147,   124,   125,    92,    10,    93,    94,    12,    95,    96,
      97,    98,    17,    18,    99,   100,    21,   101,    23,    24,
     102,   103,   104,   105,    28,     0,    30,    31,   106,   107,
     108,   109,     0,     0,     0,     0,     0,     0,   150,     0,
      36,    37,     0,     0,     0,   126,    39,   127,    41,   128,
      43,   129,    45,    46,    47,    48,    49,    50,    51,    52,
      53,     0,    54,    55,    56,   151,    58,     0,     0,    59,
     152,    61,    62,   110,   111,   112,   113,     0,     0,     0,
     114,     0,     0,     0,     0,     0,     0,     0,     0,   153,
     154,     0,     0,     0,     0,   131,   627,     0,   132,   118,
     119,     1,   120,   121,    91,   122,   123,   146,   147,   124,
     125,    92,    10,    93,    94,   148,    95,    96,    97,    98,
      17,    18,    99,   100,   149,   101,    23,    24,   102,   103,
     104,   105,    28,     0,    30,    31,   106,   107,   108,   109,
       0,     0,     0,     0,     0,     0,   150,     0,    36,    37,
       0,     0,     0,   126,    39,   127,    41,   128,    43,   129,
      45,    46,    47,    48,    49,    50,    51,    52,    53,     0,
      54,    55,    56,   151,    58,     0,     0,    59,   152,    61,
      62,   110,   111,   112,   113,     0,     0,     0,   114,     0,
       0,     0,     0,     0,     0,     0,     0,   153,   154,     0,
       0,     0,     0,   155,     0,     0,   132,   118,   119,     1,
     120,   121,    91,   122,   123,   146,   147,   124,   125,    92,
      10,    93,    94,    12,    95,    96,    97,    98,    17,    18,
      99,   100,    21,   101,    23,    24,   102,   103,   104,   105,
      28,     0,    30,    31,   106,   107,   108,   109,     0,     0,
       0,     0,     0,     0,   150,     0,    36,    37,     0,     0,
       0,   126,    39,   127,    41,   128,    43,   129,    45,    46,
      47,    48,    49,    50,    51,    52,    53,     0,    54,    55,
      56,   151,    58,     0,     0,    59,   152,    61,    62,   110,
     111,   112,   113,     0,     0,     0,   114,     0,     0,     0,
       0,     0,     0,     0,     0,   153,   154,     0,     0,     0,
       0,   131,     0,     0,   132,   118,   119,     1,   120,   121,
      91,   122,   123,   146,   147,   124,   125,    92,    10,    93,
      94,    12,    95,    96,    97,    98,    17,    18,    99,   100,
      21,   101,    23,    24,   102,   103,   104,   105,    28,     0,
      30,    31,   106,   107,   108,   109,     0,     0,     0,     0,
       0,     0,   150,     0,    36,    37,     0,     0,     0,   126,
      39,   127,    41,   128,    43,   129,    45,    46,    47,    48,
      49,    50,    51,    52,    53,     0,    54,    55,    56,   151,
      58,     0,     0,    59,   152,    61,    62,   110,   111,   112,
     113,     0,     0,     0,   114,     0,     0,     0,     0,     0,
       0,     0,     0,   153,   154,     0,     0,     0,     0,   155,
       0,     0,   132,   118,   119,     1,   120,   121,    91,   122,
     123,   146,   147,   124,   125,    92,    10,    93,    94,    12,
      95,    96,    97,    98,    17,    18,    99,   100,    21,   101,
      23,    24,   102,   103,   104,   105,    28,     0,    30,    31,
     106,   107,   108,   109,     0,     0,     0,     0,     0,     0,
     150,     0,    36,    37,     0,     0,     0,   126,    39,   127,
      41,   128,    43,   129,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,   151,    58,     0,
       0,    59,    60,    61,    62,   110,   111,   112,   113,     0,
       0,     0,   114,     0,     0,     0,     0,     0,     0,     0,
       0,   153,   154,     0,     0,     0,     0,   213,     0,     0,
     132,   118,   119,     1,   120,   121,    91,   122,   123,   146,
     147,   124,   125,    92,    10,    93,    94,    12,    95,    96,
      97,    98,    17,    18,    99,   100,    21,   101,    23,    24,
     102,   103,   104,   105,    28,     0,    30,    31,   106,   107,
     108,   109,     0,     0,     0,     0,     0,     0,   150,     0,
      36,    37,     0,     0,     0,   126,    39,   127,    41,   128,
      43,   129,    45,    46,    47,    48,    49,    50,    51,    52,
      53,     0,    54,    55,    56,   151,    58,     0,     0,    59,
      60,    61,    62,   110,   111,   112,   113,     0,     0,     0,
     114,     0,     0,     0,     0,     0,     0,     0,     0,   153,
     154,     0,     0,     0,     0,   131,     0,     0,   132,   118,
     119,     1,   120,   121,    91,   122,   123,   146,   147,   124,
     125,    92,    10,    93,    94,    12,    95,    96,    97,    98,
      17,    18,    99,   100,    21,   101,    23,    24,   102,   103,
     104,   105,    28,     0,    30,    31,   106,   107,   108,   109,
       0,     0,     0,     0,     0,     0,   150,     0,    36,    37,
       0,     0,     0,   126,    39,   127,    41,   128,    43,   129,
      45,    46,    47,    48,    49,    50,    51,    52,   494,     0,
     495,    55,    56,   151,    58,     0,     0,   496,   497,    61,
      62,   110,   111,   112,   113,     0,     0,     0,   114,     0,
       0,     0,     0,     0,     0,     0,     0,   153,   154,     0,
       0,     0,     0,   131,     0,     0,   132,   229,   230,     1,
     231,   232,    91,   122,   123,   146,   147,   124,   125,    92,
      10,    93,    94,    12,    95,    96,    97,    98,    17,    18,
      99,   100,    21,   101,    23,    24,   102,   103,   104,   105,
      28,     0,    30,    31,   106,   107,   108,   109,     0,     0,
       0,     0,     0,     0,   150,     0,    36,    37,     0,     0,
       0,   126,    39,   127,    41,   128,    43,   129,    45,    46,
      47,    48,    49,    50,    51,    52,    53,     0,    54,    55,
      56,   151,    58,     0,     0,    59,   152,    61,    62,   110,
     111,   112,   113,     0,     0,     0,   114,     0,     0,     0,
       0,     0,     0,     0,     0,   153,   154,     0,     0,     0,
       0,   131,     0,     0,   132,   118,   119,     1,   120,   121,
      91,   122,   123,   146,   147,   124,   125,    92,    10,    93,
      94,    12,    95,    96,    97,    98,    17,    18,    99,   100,
      21,   101,    23,    24,   102,   103,   104,   105,    28,     0,
      30,    31,   106,   107,   108,   109,     0,     0,     0,     0,
       0,     0,   150,     0,    36,    37,     0,     0,     0,   126,
      39,   127,    41,   128,    43,   129,    45,    46,    47,    48,
      49,    50,    51,    52,   542,     0,   544,    55,    56,   151,
      58,     0,     0,   548,   549,    61,    62,   110,   111,   112,
     113,     0,     0,     0,   114,     0,     0,     0,     0,     0,
       0,     0,     0,   153,   154,     0,     0,     0,     0,   131,
       0,     0,   132,   118,   119,     1,   120,   121,    91,   122,
     123,   146,   147,   124,   125,    92,    10,    93,    94,    12,
      95,    96,    97,    98,    17,    18,    99,   100,    21,   101,
      23,    24,   102,   103,   104,   105,    28,     0,    30,    31,
     106,   107,   108,   109,     0,     0,     0,     0,     0,     0,
     150,     0,    36,    37,     0,     0,     0,   126,    39,   127,
      41,   128,    43,   129,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,   151,    58,     0,
       0,    59,   152,    61,    62,   110,   111,   112,   113,     0,
       0,     0,   114,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   131,     0,     0,
     132,   118,   119,     1,   120,   121,    91,   122,   123,     5,
       6,   124,   125,    92,    10,    93,    94,    12,    95,    96,
      97,    98,    17,    18,    99,   100,    21,   101,    23,    24,
     102,   103,   104,   105,    28,     0,    30,    31,   106,   107,
     108,   109,     0,     0,     0,     0,     0,     0,     0,     0,
      36,    37,     0,     0,     0,   126,    39,   127,    41,   128,
      43,   129,    45,    46,    47,    48,    49,    50,    51,    52,
      53,     0,    54,    55,    56,   130,    58,     0,     0,    59,
      60,    61,    62,   110,   111,   112,   113,     0,     0,     0,
     114,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   131,     0,     0,   132,   118,
     119,     1,   120,   121,    91,     3,     4,     5,     6,     7,
       8,    92,    10,    93,    94,    12,    95,    96,    97,    98,
      17,    18,    99,   100,    21,   101,    23,    24,   102,   103,
     104,   105,    28,     0,    30,    31,   106,   107,   108,   109,
       0,     0,     0,     0,     0,     0,     0,     0,    36,    37,
       0,     0,     0,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,     0,
      54,    55,    56,   182,    58,     0,   632,    59,    60,    61,
      62,   110,   111,   112,   113,     0,     0,     0,   114,     0,
     276,   277,   278,   279,   280,   281,     0,   282,     0,   448,
     283,   284,   285,   131,     1,     0,   132,     0,     3,     4,
       5,     6,     7,     8,     9,    10,     0,    11,    12,    13,
      14,    15,    16,    17,    18,     0,    20,    21,    22,    23,
      24,    25,    26,    27,     0,    28,    29,    30,    31,     0,
      33,    34,    35,     0,   286,   287,   288,   289,   290,   291,
     292,    36,    37,     0,   772,     0,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,     0,    54,    55,    56,    57,    58,     0,     0,
      59,    60,    61,    62,    63,    64,     0,     0,    66,     0,
       0,    67,     0,     0,     0,     0,    68,     0,   276,   277,
     278,   279,   280,   281,   449,   282,    70,     0,   283,   284,
     285,     0,     0,     1,     0,     0,     2,     3,     4,     5,
       6,     7,     8,     9,    10,     0,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,     0,    28,    29,    30,    31,    32,    33,
      34,    35,   286,   287,   288,   289,   290,   291,   292,   773,
      36,    37,     0,     0,     0,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      53,     0,    54,    55,    56,    57,    58,     0,     0,    59,
      60,    61,    62,    63,    64,    65,     0,    66,     0,     0,
      67,     0,     0,     0,     0,    68,     0,     0,     0,     0,
       0,     0,     1,    69,     0,    70,     3,     4,     5,     6,
       7,     8,     9,    10,     0,    11,    12,    13,    14,    15,
      16,    17,    18,     0,    20,    21,    22,    23,    24,    25,
      26,    27,     0,    28,    29,    30,    31,     0,    33,    34,
      35,     0,     0,     0,     0,     0,     0,     0,     0,    36,
      37,     0,     0,     0,    38,    39,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    53,
       0,    54,    55,    56,    57,    58,     0,     0,    59,    60,
      61,    62,    63,    64,     0,     0,    66,     0,     0,    67,
       0,     0,     0,     0,    68,     0,     0,     0,     0,     0,
       0,     1,   486,     0,    70,     3,     4,     5,     6,     7,
       8,     9,    10,     0,    11,    12,    13,    14,    15,    16,
      17,    18,     0,    20,    21,    22,    23,    24,    25,    26,
      27,     0,    28,    29,    30,    31,     0,    33,    34,    35,
       0,     0,     0,     0,     0,     0,     0,     0,    36,    37,
       0,     0,     0,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,     0,
      54,    55,    56,    57,    58,     0,     0,    59,    60,    61,
      62,    63,    64,     0,     0,    66,     0,     0,    67,     0,
       0,     0,     0,    68,     0,     0,     0,     0,     0,     0,
       1,   661,     0,    70,     3,     4,     5,     6,     7,     8,
       9,    10,     0,    11,    12,    13,    14,    15,    16,    17,
      18,     0,    20,    21,    22,    23,    24,    25,    26,    27,
       0,    28,    29,    30,    31,     0,    33,    34,    35,     0,
       0,     0,     0,     0,     0,     0,     0,    36,    37,     0,
       0,     0,    38,    39,    40,    41,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,    57,    58,     0,     0,    59,    60,    61,    62,
      63,    64,     0,     0,    66,     0,     0,    67,     0,     0,
       0,     0,    68,     0,     0,     0,     0,     0,     0,     1,
     717,     0,    70,     3,     4,     5,     6,     7,     8,     9,
      10,     0,    11,    12,    13,    14,    15,    16,    17,    18,
       0,    20,    21,    22,    23,    24,    25,    26,    27,     0,
      28,    29,    30,    31,     0,    33,    34,    35,     0,     0,
       0,     0,     0,     0,     0,     0,    36,    37,     0,     0,
       0,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    53,     0,    54,    55,
      56,    57,    58,     0,     0,    59,    60,    61,    62,    63,
      64,     0,     0,     0,     0,     0,    67,     0,     0,     0,
       0,    68,     0,     0,     0,     0,     0,     0,     1,   581,
       0,    70,     3,     4,     5,     6,     7,     8,     9,    10,
       0,    11,    12,    13,    14,    15,     0,    17,    18,     0,
      20,    21,    22,    23,    24,    25,   103,    27,     0,    28,
       0,    30,    31,     0,    33,    34,    35,     0,     0,     0,
       0,     0,     0,     0,     0,    36,    37,     0,     0,     0,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    53,   669,    54,    55,    56,
      57,    58,     0,     0,    59,    60,    61,    62,     0,    64,
       0,     0,     0,     0,     0,    67,   670,     0,     0,     0,
      68,     0,     0,     0,   276,   277,   278,   279,   280,   281,
      70,   282,     0,     0,   283,   284,   285,     0,     1,     0,
       0,    91,     3,     4,     5,     6,     7,     8,    92,    10,
      93,    94,    12,    95,    96,    97,    98,    17,    18,    99,
     100,    21,   101,    23,    24,   102,   103,   104,   105,    28,
       0,    30,    31,   106,   107,   108,   109,     0,   286,   287,
     288,   289,   290,   291,   292,    36,    37,     0,     0,     0,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    53,     0,    54,    55,    56,
      57,    58,     0,     0,    59,    60,    61,    62,   110,   111,
     112,   113,     0,     1,     0,   114,    91,     3,     4,     5,
       6,     7,     8,    92,    10,    93,    94,    12,    95,    96,
      97,    98,    17,    18,    99,   100,    21,   101,    23,    24,
     102,   103,   104,   105,    28,     0,    30,    31,   106,   107,
     108,   109,     0,     0,     0,     0,     0,     0,     0,     0,
      36,    37,     0,     0,     0,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,   226,
      53,     0,    54,    55,    56,    57,    58,     0,     0,    59,
      60,    61,    62,   110,   111,   112,   113,     0,     1,     0,
     114,    91,     3,     4,     5,     6,     7,     8,    92,    10,
      93,    94,    12,    95,    96,    97,    98,    17,    18,    99,
     100,    21,   101,    23,    24,   102,   103,   104,   105,    28,
       0,    30,    31,   106,   107,   108,   109,     0,     0,     0,
       0,     0,     0,     0,     0,    36,    37,     0,     0,     0,
      38,    39,    40,    41,    42,    43,    44,    45,   258,   259,
     260,   261,   262,    51,   226,    53,     0,    54,    55,   263,
      57,    58,     0,     0,    59,    60,    61,    62,   110,   111,
     112,   113,   355,     0,     0,   114,     0,     0,   356,     0,
       0,     0,     0,     0,     0,     0,   276,   277,   278,   279,
     280,   281,     0,   282,   357,     0,   283,   284,   285,     0,
     358,     0,     0,     0,     0,     0,     0,     0,   276,   277,
     278,   279,   280,   281,     0,   282,     0,     0,   283,   284,
     285,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   359,     0,     0,     0,     0,     0,   360,
     286,   287,   288,   289,   290,   291,   292,   276,   277,   278,
     279,   280,   281,     0,   282,   361,     0,   283,   284,   285,
       0,   362,   286,   287,   288,   289,   290,   291,   292,   276,
     277,   278,   279,   280,   281,     0,   282,     0,     0,   283,
     284,   285,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   633,     0,     0,     0,     0,     0,
       0,   286,   287,   288,   289,   290,   291,   292,   276,   277,
     278,   279,   280,   281,     0,   282,   634,     0,   283,   284,
     285,     0,     0,   286,   287,   288,   289,   290,   291,   292,
     276,   277,   278,   279,   280,   281,     0,   282,     0,     0,
     283,   284,   285,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   635,     0,     0,     0,     0,
       0,     0,   286,   287,   288,   289,   290,   291,   292,   276,
     277,   278,   279,   280,   281,     0,   282,   696,     0,   283,
     284,   285,     0,     0,   286,   287,   288,   289,   290,   291,
     292,   680,   681,     0,   682,   683,   684,   301,   685,     0,
       0,   686,   687,   688,     0,     0,   276,   277,   278,   279,
     280,   281,     0,   282,     0,     0,   283,   284,   285,     0,
       0,     0,     0,   286,   287,   288,   289,   290,   291,   292,
     276,   277,   278,   279,   280,   281,     0,   282,     0,     0,
     283,   284,   285,     0,     0,   689,   690,   691,   692,   693,
     694,   695,     0,     0,     0,     0,     0,     0,     0,     0,
     286,   287,   288,   289,   290,   291,   292,   276,   277,   278,
     279,   280,   281,     0,   282,     0,     0,   283,   284,   285,
       0,     0,   506,     0,   286,   287,   288,   289,   290,   291,
     292,     0,     0,     0,     0,   507,   276,   277,   278,   279,
     280,   281,     0,   282,     0,     0,   283,   284,   285,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   535,
       0,   286,   287,   288,   289,   290,   291,   292,     0,     0,
       0,     0,   536,   276,   277,   278,   279,   280,   281,     0,
     282,     0,     0,   283,   284,   285,     0,     0,     0,     0,
     286,   287,   288,   289,   290,   291,   292,     0,     0,     0,
       0,   698,   276,   277,   278,   279,   280,   281,     0,   282,
       0,     0,   283,   284,   285,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   286,   287,   288,
     289,   290,   291,   292,     0,     0,     0,     0,   706,   276,
     277,   278,   279,   280,   281,     0,   282,     0,     0,   283,
     284,   285,     0,     0,     0,     0,   286,   287,   288,   289,
     290,   291,   292,     0,   406,     0,   368,   276,   277,   278,
     279,   280,   281,     0,   282,     0,     0,   283,   284,   285,
     276,   277,   278,   279,   280,   281,     0,   282,     0,     0,
     283,   284,   285,   286,   287,   288,   289,   290,   291,   292,
       0,   509,     0,   368,   428,   429,   430,   431,   432,   433,
       0,   434,     0,     0,   435,   436,   437,     0,     0,     0,
       0,   286,   287,   288,   289,   290,   291,   292,     0,     0,
       0,   339,     0,     0,   286,   287,   288,   289,   290,   291,
     292,     0,     0,     0,   368,   428,   429,   430,   431,   432,
     433,     0,   434,     0,     0,   435,   436,   437,   438,   439,
     440,   441,   442,   443,   444,     0,   445,   428,   429,   430,
     431,   432,   433,     0,   434,     0,     0,   435,   436,   437,
     276,   277,   278,   279,   280,   281,     0,   282,     0,     0,
     283,   284,   285,     0,     0,     0,     0,     0,     0,   438,
     439,   440,   441,   442,   443,   444,     0,   556,   276,   277,
     278,   279,   280,   281,     0,   282,     0,     0,   283,   284,
     285,   438,   439,   440,   441,   442,   443,   444,     0,   637,
       0,     0,     0,     0,   286,   287,   288,   289,   290,   291,
     292,   501,   276,   277,   278,   279,   280,   281,     0,   282,
       0,     0,   283,   284,   285,     0,     0,     0,     0,     0,
       0,     0,   286,   287,   288,   289,   290,   291,   292,   508,
     276,   277,   278,   279,   280,   281,     0,   282,     0,     0,
     283,   284,   285,   276,   277,   278,   279,   280,   281,     0,
     282,     0,     0,   283,   284,   285,   286,   287,   288,   289,
     290,   291,   292,   603,   276,   277,   278,   279,   280,   281,
       0,   282,     0,     0,   283,   284,   285,     0,     0,     0,
       0,     0,     0,     0,   286,   287,   288,   289,   290,   291,
     292,   610,     0,     0,     0,     0,     0,   286,   287,   288,
     289,   290,   291,   292,   623,   276,   277,   278,   279,   280,
     281,     0,   282,     0,     0,   283,   284,   285,   286,   287,
     288,   289,   290,   291,   292,   749,   276,   277,   278,   279,
     280,   281,     0,   282,     0,     0,   283,   284,   285,     0,
       0,     0,     0,     0,   403,   404,   428,   429,   430,   431,
     432,   433,     0,   434,     0,     0,   435,   436,   437,   286,
     287,   288,   289,   290,   291,   292,   680,   681,     0,   682,
     683,   684,     0,   685,     0,     0,   686,   687,   688,     0,
     286,   287,   288,   289,   290,   291,   292,   276,   277,   278,
     279,     0,     0,     0,   282,     0,     0,   283,   284,   285,
     438,   439,   440,   441,   442,   443,   444,   680,   681,     0,
     682,     0,     0,     0,   685,     0,     0,   686,   687,   688,
     689,   690,   691,   692,   693,   694,   695,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   286,   287,   288,   289,   290,   291,   292,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   689,   690,   691,   692,   693,   694,   695
};

static const yytype_int16 yycheck[] =
{
       0,   168,     0,     2,   296,    35,   240,   132,    67,     1,
      27,   449,   179,     9,    13,   255,   168,   580,     1,    15,
      19,     1,     9,   190,   472,     9,    47,   179,    15,   269,
     656,    27,    18,    32,    64,     1,    35,    71,   190,   206,
      27,    34,    34,     1,     1,    79,     1,   107,     1,    96,
       1,   343,     1,     1,   206,     1,     1,     1,     1,     1,
     106,   108,    25,   106,     1,    64,    65,    67,    37,    68,
       9,     1,    72,     1,    72,     1,    15,    96,    47,     1,
       1,    14,     1,    16,    47,   106,     0,    20,   255,   108,
     382,    31,    25,   112,   720,   123,   124,   125,   661,    37,
      33,    34,   269,   255,    90,    89,    58,    47,    60,    47,
      62,   106,    64,   405,   106,   106,   241,   269,   146,   147,
      52,    71,   106,   106,    71,   106,   106,   106,   754,    79,
      63,   130,    79,   132,     6,   427,    31,    70,   155,    25,
     106,   381,   580,   173,    77,    31,   584,    31,   106,   106,
     452,   106,   151,   106,   717,   106,     1,   106,   106,    71,
     106,   106,   106,   106,   106,   467,   196,    79,   293,   106,
     102,   103,   104,   105,   173,    52,   106,    31,   106,   110,
     106,   180,   484,   182,   106,   106,    52,   106,   112,    55,
      52,   493,    37,   126,   127,   128,   129,   196,   131,    52,
      45,    46,    47,    48,    49,    50,   107,    52,   112,   110,
      55,    56,    57,   212,   381,   148,   149,    39,    40,   152,
      94,    95,   155,   661,   241,   102,   103,   104,   105,   381,
     112,   679,   112,    71,   110,   101,   102,   103,   104,   105,
     532,    79,   104,   105,   107,   106,   107,     6,   181,   106,
     107,   104,   105,   252,    99,   100,   101,   102,   103,   104,
     105,   106,    94,    95,    94,    95,   106,   559,    31,    25,
     203,   505,   106,   332,    37,   208,   209,    33,    34,   717,
     213,   406,   730,   106,    47,   587,    31,   579,    31,   538,
     539,   540,   541,   310,   311,   312,   545,   106,   600,   106,
     534,   301,    29,   301,    94,    95,   106,   107,   106,   107,
     243,   106,   614,   106,   310,   311,   312,   311,   312,   106,
     445,    77,   106,   310,   311,   312,   106,   494,   495,   496,
     497,   106,   332,   333,   106,   106,   628,   122,   123,   124,
     125,   106,   106,   276,   277,   278,   279,   280,   281,   282,
     283,   284,   285,   286,   287,   288,   289,   290,   291,   292,
     652,   146,   147,   107,    52,   150,   668,    55,   153,   154,
     106,   310,   311,   312,   106,    96,   375,    15,    15,    15,
      96,    29,   106,    18,   509,   318,   319,   106,   106,   106,
      92,   324,   106,   106,   106,    47,    91,     9,   109,   109,
     109,   106,   106,   106,    31,   338,   106,    92,   106,    73,
     109,    90,   704,   101,   102,   103,   104,   105,   109,   721,
     106,    37,   106,   356,    91,   358,   728,   360,   106,   362,
     106,   556,     9,    73,   109,   109,   369,   370,   371,   372,
      73,   374,   375,   106,    91,   378,   495,   496,   497,   449,
     106,   109,   452,   106,    72,   106,   106,    91,   760,    91,
     762,   106,    91,    91,   106,    91,   471,   467,   477,    34,
     185,   773,   774,   472,   473,   106,   409,   779,   489,   584,
     649,   106,   106,   468,   484,   402,   375,    -1,    -1,   489,
      -1,     1,    -1,   493,    -1,   428,   429,   430,   431,   432,
     433,   434,   435,   436,   437,   438,   439,   440,   441,   442,
     443,   444,   637,   680,   681,   682,   683,   684,   685,   686,
     687,   688,   689,   690,   691,   692,   693,   694,   695,    -1,
      -1,   464,   465,    -1,    -1,    45,    46,    47,    48,    49,
      50,    -1,    52,    -1,    -1,    55,    56,    57,    -1,    -1,
      -1,    -1,   337,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   502,
     355,    -1,   357,   506,   359,    -1,   361,    -1,   608,    -1,
     580,   748,    -1,    -1,   584,    -1,   586,   587,   586,    99,
     100,   101,   102,   103,   104,   105,   106,    -1,    -1,    -1,
     600,    -1,   535,    -1,   537,    -1,    -1,    -1,    -1,   608,
      -1,    -1,    -1,    -1,   614,    -1,   401,   402,   403,   404,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   680,   681,   682,   683,   684,   685,   686,   687,   688,
     689,   690,   691,   692,   693,   694,   695,     1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   657,    -1,   657,
      -1,   661,    -1,    -1,    -1,    -1,    -1,    -1,   668,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     679,    -1,    -1,   468,    -1,    -1,    -1,    -1,    -1,   622,
      -1,    45,    46,    47,    48,    49,    50,    -1,    52,   748,
      -1,    55,    56,    57,    -1,    -1,    -1,    -1,    -1,   494,
     495,   496,   497,    -1,    -1,    -1,    -1,   717,    -1,    -1,
      -1,   721,    -1,    -1,    -1,   510,   511,   512,   728,    -1,
      -1,   730,    -1,    -1,    -1,    -1,    -1,   670,   523,    -1,
       1,    -1,    -1,    -1,    -1,    99,   100,   101,   102,   103,
     104,   105,   106,    -1,    -1,    -1,    -1,   542,    -1,   544,
     760,    -1,   762,   548,   549,     1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   773,   774,    -1,    -1,    -1,     1,   779,
      -1,    -1,    -1,    -1,    45,    46,    47,    48,    49,    50,
     723,    52,    -1,    -1,    55,    56,    57,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    45,
      46,    47,    48,    49,    50,    -1,    52,    -1,    -1,    55,
      56,    57,    45,    46,    47,    48,    49,    50,    -1,    52,
      -1,    -1,    55,    56,    57,    -1,    -1,    -1,    99,   100,
     101,   102,   103,   104,   105,   106,    -1,   632,   633,   634,
     635,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   643,   644,
     645,   646,    -1,    99,   100,   101,   102,   103,   104,   105,
     106,    -1,    -1,    -1,    -1,    -1,    99,   100,   101,   102,
     103,   104,   105,   106,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   680,   681,   682,   683,   684,
     685,   686,   687,   688,   689,   690,   691,   692,   693,   694,
     695,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   712,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   748,    -1,     1,    -1,   752,     4,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    -1,    39,    40,    41,    42,    43,    44,    -1,
      -1,    -1,    -1,    -1,    -1,    51,    -1,    53,    54,    -1,
      -1,    -1,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    -1,    75,
      76,    77,    78,    79,    -1,    -1,    82,    83,    84,    85,
      86,    87,    88,    89,    -1,    -1,    -1,    93,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   102,   103,    -1,    -1,
     106,    -1,   108,    -1,    -1,   111,     4,     5,     6,     7,
       8,     9,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    19,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      -1,    39,    40,    41,    42,    43,    44,    -1,    -1,    -1,
      -1,    -1,    -1,    51,    -1,    53,    54,    -1,    -1,    -1,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    -1,    75,    76,    77,
      78,    79,    -1,    -1,    82,    83,    84,    85,    86,    87,
      88,    89,    -1,    -1,    -1,    93,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   102,   103,    -1,    -1,    -1,    -1,
     108,    -1,    -1,   111,   112,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    -1,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,    54,    55,    56,    57,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    -1,    75,    76,    77,    78,
      79,    -1,    -1,    82,    83,    84,    85,    86,    87,    88,
      89,    -1,    -1,    -1,    93,    -1,    -1,    -1,    -1,    -1,
      99,   100,   101,   102,   103,   104,   105,    -1,   107,   108,
      -1,    -1,   111,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,    54,    55,    56,    57,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    82,    83,    84,    85,    86,    87,    88,    89,    -1,
      -1,    -1,    93,    -1,    -1,    -1,    -1,    -1,    99,   100,
     101,   102,   103,   104,   105,    -1,   107,   108,    -1,    -1,
     111,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    -1,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      53,    54,    55,    56,    57,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    -1,    75,    76,    77,    78,    79,    -1,    -1,    82,
      83,    84,    85,    86,    87,    88,    89,    -1,    -1,    -1,
      93,    -1,    -1,    -1,    -1,    -1,    99,   100,   101,   102,
     103,   104,   105,    -1,   107,   108,    -1,    -1,   111,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    -1,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
      55,    56,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    -1,
      75,    76,    77,    78,    79,    -1,    -1,    82,    83,    84,
      85,    86,    87,    88,    89,    -1,    -1,    -1,    93,    -1,
      -1,    -1,    -1,    -1,    99,   100,   101,   102,   103,   104,
     105,    -1,   107,   108,    -1,    -1,   111,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    -1,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    53,    54,    55,    56,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    -1,    75,    76,
      77,    78,    79,    -1,    -1,    82,    83,    84,    85,    86,
      87,    88,    89,    -1,    -1,    -1,    93,    -1,    -1,    -1,
      -1,    -1,    99,   100,   101,   102,   103,   104,   105,    -1,
      -1,   108,    -1,    -1,   111,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    -1,
      39,    40,    41,    42,    43,    44,    -1,    -1,    47,    -1,
      -1,    -1,    51,    -1,    53,    54,    -1,    -1,    -1,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    -1,    75,    76,    77,    78,
      79,    -1,    -1,    82,    83,    84,    85,    86,    87,    88,
      89,    -1,    -1,    -1,    93,    94,    95,    96,    -1,    -1,
      -1,    -1,    -1,   102,   103,    -1,    -1,    -1,    -1,   108,
      -1,    -1,   111,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,
      51,    -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    75,    76,    77,    78,    79,    80,
      81,    82,    83,    84,    85,    86,    87,    88,    89,    -1,
      -1,    -1,    93,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   102,   103,    -1,    -1,    -1,    -1,   108,    -1,    -1,
     111,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    -1,    39,    40,    41,    42,
      43,    44,    -1,    -1,    -1,    -1,    -1,    -1,    51,    -1,
      53,    54,    -1,    -1,    -1,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    -1,    75,    76,    77,    78,    79,    -1,    -1,    82,
      83,    84,    85,    86,    87,    88,    89,    -1,    -1,    -1,
      93,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   102,
     103,    -1,    -1,    -1,    -1,   108,   109,    -1,   111,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    -1,    39,    40,    41,    42,    43,    44,
      -1,    -1,    -1,    -1,    -1,    -1,    51,    -1,    53,    54,
      -1,    -1,    -1,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    -1,
      75,    76,    77,    78,    79,    -1,    -1,    82,    83,    84,
      85,    86,    87,    88,    89,    -1,    -1,    -1,    93,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   102,   103,    -1,
      -1,    -1,    -1,   108,   109,    -1,   111,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    -1,    39,    40,    41,    42,    43,    44,    -1,    -1,
      -1,    -1,    -1,    -1,    51,    -1,    53,    54,    -1,    -1,
      -1,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    -1,    75,    76,
      77,    78,    79,    -1,    -1,    82,    83,    84,    85,    86,
      87,    88,    89,    -1,    -1,    -1,    93,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   102,   103,    -1,    -1,    -1,
      -1,   108,   109,    -1,   111,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    -1,
      39,    40,    41,    42,    43,    44,    -1,    -1,    -1,    -1,
      -1,    -1,    51,    -1,    53,    54,    -1,    -1,    -1,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    -1,    75,    76,    77,    78,
      79,    -1,    -1,    82,    83,    84,    85,    86,    87,    88,
      89,    -1,    -1,    -1,    93,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   102,   103,    -1,    -1,    -1,    -1,   108,
     109,    -1,   111,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,
      51,    -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    82,    83,    84,    85,    86,    87,    88,    89,    -1,
      -1,    -1,    93,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   102,   103,    -1,    -1,    -1,    -1,   108,   109,    -1,
     111,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    -1,    39,    40,    41,    42,
      43,    44,    -1,    -1,    -1,    -1,    -1,    -1,    51,    -1,
      53,    54,    -1,    -1,    -1,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    -1,    75,    76,    77,    78,    79,    -1,    -1,    82,
      83,    84,    85,    86,    87,    88,    89,    -1,    -1,    -1,
      93,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   102,
     103,    -1,    -1,    -1,    -1,   108,   109,    -1,   111,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    -1,    39,    40,    41,    42,    43,    44,
      -1,    -1,    -1,    -1,    -1,    -1,    51,    -1,    53,    54,
      -1,    -1,    -1,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    -1,
      75,    76,    77,    78,    79,    -1,    -1,    82,    83,    84,
      85,    86,    87,    88,    89,    -1,    -1,    -1,    93,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   102,   103,    -1,
      -1,    -1,    -1,   108,    -1,    -1,   111,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    -1,    39,    40,    41,    42,    43,    44,    -1,    -1,
      -1,    -1,    -1,    -1,    51,    -1,    53,    54,    -1,    -1,
      -1,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    -1,    75,    76,
      77,    78,    79,    -1,    -1,    82,    83,    84,    85,    86,
      87,    88,    89,    -1,    -1,    -1,    93,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   102,   103,    -1,    -1,    -1,
      -1,   108,    -1,    -1,   111,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    -1,
      39,    40,    41,    42,    43,    44,    -1,    -1,    -1,    -1,
      -1,    -1,    51,    -1,    53,    54,    -1,    -1,    -1,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    -1,    75,    76,    77,    78,
      79,    -1,    -1,    82,    83,    84,    85,    86,    87,    88,
      89,    -1,    -1,    -1,    93,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   102,   103,    -1,    -1,    -1,    -1,   108,
      -1,    -1,   111,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,
      51,    -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    82,    83,    84,    85,    86,    87,    88,    89,    -1,
      -1,    -1,    93,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   102,   103,    -1,    -1,    -1,    -1,   108,    -1,    -1,
     111,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    -1,    39,    40,    41,    42,
      43,    44,    -1,    -1,    -1,    -1,    -1,    -1,    51,    -1,
      53,    54,    -1,    -1,    -1,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    -1,    75,    76,    77,    78,    79,    -1,    -1,    82,
      83,    84,    85,    86,    87,    88,    89,    -1,    -1,    -1,
      93,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   102,
     103,    -1,    -1,    -1,    -1,   108,    -1,    -1,   111,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    -1,    39,    40,    41,    42,    43,    44,
      -1,    -1,    -1,    -1,    -1,    -1,    51,    -1,    53,    54,
      -1,    -1,    -1,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    -1,
      75,    76,    77,    78,    79,    -1,    -1,    82,    83,    84,
      85,    86,    87,    88,    89,    -1,    -1,    -1,    93,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   102,   103,    -1,
      -1,    -1,    -1,   108,    -1,    -1,   111,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    -1,    39,    40,    41,    42,    43,    44,    -1,    -1,
      -1,    -1,    -1,    -1,    51,    -1,    53,    54,    -1,    -1,
      -1,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    -1,    75,    76,
      77,    78,    79,    -1,    -1,    82,    83,    84,    85,    86,
      87,    88,    89,    -1,    -1,    -1,    93,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   102,   103,    -1,    -1,    -1,
      -1,   108,    -1,    -1,   111,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    -1,
      39,    40,    41,    42,    43,    44,    -1,    -1,    -1,    -1,
      -1,    -1,    51,    -1,    53,    54,    -1,    -1,    -1,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    -1,    75,    76,    77,    78,
      79,    -1,    -1,    82,    83,    84,    85,    86,    87,    88,
      89,    -1,    -1,    -1,    93,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   102,   103,    -1,    -1,    -1,    -1,   108,
      -1,    -1,   111,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,
      51,    -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    82,    83,    84,    85,    86,    87,    88,    89,    -1,
      -1,    -1,    93,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   108,    -1,    -1,
     111,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    -1,    39,    40,    41,    42,
      43,    44,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      53,    54,    -1,    -1,    -1,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    -1,    75,    76,    77,    78,    79,    -1,    -1,    82,
      83,    84,    85,    86,    87,    88,    89,    -1,    -1,    -1,
      93,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   108,    -1,    -1,   111,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    -1,    39,    40,    41,    42,    43,    44,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    53,    54,
      -1,    -1,    -1,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    -1,
      75,    76,    77,    78,    79,    -1,    31,    82,    83,    84,
      85,    86,    87,    88,    89,    -1,    -1,    -1,    93,    -1,
      45,    46,    47,    48,    49,    50,    -1,    52,    -1,     1,
      55,    56,    57,   108,     6,    -1,   111,    -1,    10,    11,
      12,    13,    14,    15,    16,    17,    -1,    19,    20,    21,
      22,    23,    24,    25,    26,    -1,    28,    29,    30,    31,
      32,    33,    34,    35,    -1,    37,    38,    39,    40,    -1,
      42,    43,    44,    -1,    99,   100,   101,   102,   103,   104,
     105,    53,    54,    -1,     1,    -1,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    -1,    75,    76,    77,    78,    79,    -1,    -1,
      82,    83,    84,    85,    86,    87,    -1,    -1,    90,    -1,
      -1,    93,    -1,    -1,    -1,    -1,    98,    -1,    45,    46,
      47,    48,    49,    50,   106,    52,   108,    -1,    55,    56,
      57,    -1,    -1,     6,    -1,    -1,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    -1,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    -1,    37,    38,    39,    40,    41,    42,
      43,    44,    99,   100,   101,   102,   103,   104,   105,   106,
      53,    54,    -1,    -1,    -1,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    -1,    75,    76,    77,    78,    79,    -1,    -1,    82,
      83,    84,    85,    86,    87,    88,    -1,    90,    -1,    -1,
      93,    -1,    -1,    -1,    -1,    98,    -1,    -1,    -1,    -1,
      -1,    -1,     6,   106,    -1,   108,    10,    11,    12,    13,
      14,    15,    16,    17,    -1,    19,    20,    21,    22,    23,
      24,    25,    26,    -1,    28,    29,    30,    31,    32,    33,
      34,    35,    -1,    37,    38,    39,    40,    -1,    42,    43,
      44,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    53,
      54,    -1,    -1,    -1,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      -1,    75,    76,    77,    78,    79,    -1,    -1,    82,    83,
      84,    85,    86,    87,    -1,    -1,    90,    -1,    -1,    93,
      -1,    -1,    -1,    -1,    98,    -1,    -1,    -1,    -1,    -1,
      -1,     6,   106,    -1,   108,    10,    11,    12,    13,    14,
      15,    16,    17,    -1,    19,    20,    21,    22,    23,    24,
      25,    26,    -1,    28,    29,    30,    31,    32,    33,    34,
      35,    -1,    37,    38,    39,    40,    -1,    42,    43,    44,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    53,    54,
      -1,    -1,    -1,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    -1,
      75,    76,    77,    78,    79,    -1,    -1,    82,    83,    84,
      85,    86,    87,    -1,    -1,    90,    -1,    -1,    93,    -1,
      -1,    -1,    -1,    98,    -1,    -1,    -1,    -1,    -1,    -1,
       6,   106,    -1,   108,    10,    11,    12,    13,    14,    15,
      16,    17,    -1,    19,    20,    21,    22,    23,    24,    25,
      26,    -1,    28,    29,    30,    31,    32,    33,    34,    35,
      -1,    37,    38,    39,    40,    -1,    42,    43,    44,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    53,    54,    -1,
      -1,    -1,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    -1,    75,
      76,    77,    78,    79,    -1,    -1,    82,    83,    84,    85,
      86,    87,    -1,    -1,    90,    -1,    -1,    93,    -1,    -1,
      -1,    -1,    98,    -1,    -1,    -1,    -1,    -1,    -1,     6,
     106,    -1,   108,    10,    11,    12,    13,    14,    15,    16,
      17,    -1,    19,    20,    21,    22,    23,    24,    25,    26,
      -1,    28,    29,    30,    31,    32,    33,    34,    35,    -1,
      37,    38,    39,    40,    -1,    42,    43,    44,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    53,    54,    -1,    -1,
      -1,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    -1,    75,    76,
      77,    78,    79,    -1,    -1,    82,    83,    84,    85,    86,
      87,    -1,    -1,    -1,    -1,    -1,    93,    -1,    -1,    -1,
      -1,    98,    -1,    -1,    -1,    -1,    -1,    -1,     6,   106,
      -1,   108,    10,    11,    12,    13,    14,    15,    16,    17,
      -1,    19,    20,    21,    22,    23,    -1,    25,    26,    -1,
      28,    29,    30,    31,    32,    33,    34,    35,    -1,    37,
      -1,    39,    40,    -1,    42,    43,    44,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    53,    54,    -1,    -1,    -1,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    17,    75,    76,    77,
      78,    79,    -1,    -1,    82,    83,    84,    85,    -1,    87,
      -1,    -1,    -1,    -1,    -1,    93,    37,    -1,    -1,    -1,
      98,    -1,    -1,    -1,    45,    46,    47,    48,    49,    50,
     108,    52,    -1,    -1,    55,    56,    57,    -1,     6,    -1,
      -1,     9,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    19,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      -1,    39,    40,    41,    42,    43,    44,    -1,    99,   100,
     101,   102,   103,   104,   105,    53,    54,    -1,    -1,    -1,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    -1,    75,    76,    77,
      78,    79,    -1,    -1,    82,    83,    84,    85,    86,    87,
      88,    89,    -1,     6,    -1,    93,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    -1,    39,    40,    41,    42,
      43,    44,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      53,    54,    -1,    -1,    -1,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    -1,    75,    76,    77,    78,    79,    -1,    -1,    82,
      83,    84,    85,    86,    87,    88,    89,    -1,     6,    -1,
      93,     9,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    19,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      -1,    39,    40,    41,    42,    43,    44,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    53,    54,    -1,    -1,    -1,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    -1,    75,    76,    77,
      78,    79,    -1,    -1,    82,    83,    84,    85,    86,    87,
      88,    89,    31,    -1,    -1,    93,    -1,    -1,    37,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    45,    46,    47,    48,
      49,    50,    -1,    52,    31,    -1,    55,    56,    57,    -1,
      37,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    45,    46,
      47,    48,    49,    50,    -1,    52,    -1,    -1,    55,    56,
      57,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    31,    -1,    -1,    -1,    -1,    -1,    37,
      99,   100,   101,   102,   103,   104,   105,    45,    46,    47,
      48,    49,    50,    -1,    52,    31,    -1,    55,    56,    57,
      -1,    37,    99,   100,   101,   102,   103,   104,   105,    45,
      46,    47,    48,    49,    50,    -1,    52,    -1,    -1,    55,
      56,    57,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    31,    -1,    -1,    -1,    -1,    -1,
      -1,    99,   100,   101,   102,   103,   104,   105,    45,    46,
      47,    48,    49,    50,    -1,    52,    31,    -1,    55,    56,
      57,    -1,    -1,    99,   100,   101,   102,   103,   104,   105,
      45,    46,    47,    48,    49,    50,    -1,    52,    -1,    -1,
      55,    56,    57,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    31,    -1,    -1,    -1,    -1,
      -1,    -1,    99,   100,   101,   102,   103,   104,   105,    45,
      46,    47,    48,    49,    50,    -1,    52,    31,    -1,    55,
      56,    57,    -1,    -1,    99,   100,   101,   102,   103,   104,
     105,    45,    46,    -1,    48,    49,    50,    36,    52,    -1,
      -1,    55,    56,    57,    -1,    -1,    45,    46,    47,    48,
      49,    50,    -1,    52,    -1,    -1,    55,    56,    57,    -1,
      -1,    -1,    -1,    99,   100,   101,   102,   103,   104,   105,
      45,    46,    47,    48,    49,    50,    -1,    52,    -1,    -1,
      55,    56,    57,    -1,    -1,    99,   100,   101,   102,   103,
     104,   105,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      99,   100,   101,   102,   103,   104,   105,    45,    46,    47,
      48,    49,    50,    -1,    52,    -1,    -1,    55,    56,    57,
      -1,    -1,    97,    -1,    99,   100,   101,   102,   103,   104,
     105,    -1,    -1,    -1,    -1,   110,    45,    46,    47,    48,
      49,    50,    -1,    52,    -1,    -1,    55,    56,    57,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    97,
      -1,    99,   100,   101,   102,   103,   104,   105,    -1,    -1,
      -1,    -1,   110,    45,    46,    47,    48,    49,    50,    -1,
      52,    -1,    -1,    55,    56,    57,    -1,    -1,    -1,    -1,
      99,   100,   101,   102,   103,   104,   105,    -1,    -1,    -1,
      -1,   110,    45,    46,    47,    48,    49,    50,    -1,    52,
      -1,    -1,    55,    56,    57,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    99,   100,   101,
     102,   103,   104,   105,    -1,    -1,    -1,    -1,   110,    45,
      46,    47,    48,    49,    50,    -1,    52,    -1,    -1,    55,
      56,    57,    -1,    -1,    -1,    -1,    99,   100,   101,   102,
     103,   104,   105,    -1,   107,    -1,   109,    45,    46,    47,
      48,    49,    50,    -1,    52,    -1,    -1,    55,    56,    57,
      45,    46,    47,    48,    49,    50,    -1,    52,    -1,    -1,
      55,    56,    57,    99,   100,   101,   102,   103,   104,   105,
      -1,   107,    -1,   109,    45,    46,    47,    48,    49,    50,
      -1,    52,    -1,    -1,    55,    56,    57,    -1,    -1,    -1,
      -1,    99,   100,   101,   102,   103,   104,   105,    -1,    -1,
      -1,   109,    -1,    -1,    99,   100,   101,   102,   103,   104,
     105,    -1,    -1,    -1,   109,    45,    46,    47,    48,    49,
      50,    -1,    52,    -1,    -1,    55,    56,    57,    99,   100,
     101,   102,   103,   104,   105,    -1,   107,    45,    46,    47,
      48,    49,    50,    -1,    52,    -1,    -1,    55,    56,    57,
      45,    46,    47,    48,    49,    50,    -1,    52,    -1,    -1,
      55,    56,    57,    -1,    -1,    -1,    -1,    -1,    -1,    99,
     100,   101,   102,   103,   104,   105,    -1,   107,    45,    46,
      47,    48,    49,    50,    -1,    52,    -1,    -1,    55,    56,
      57,    99,   100,   101,   102,   103,   104,   105,    -1,   107,
      -1,    -1,    -1,    -1,    99,   100,   101,   102,   103,   104,
     105,   106,    45,    46,    47,    48,    49,    50,    -1,    52,
      -1,    -1,    55,    56,    57,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    99,   100,   101,   102,   103,   104,   105,   106,
      45,    46,    47,    48,    49,    50,    -1,    52,    -1,    -1,
      55,    56,    57,    45,    46,    47,    48,    49,    50,    -1,
      52,    -1,    -1,    55,    56,    57,    99,   100,   101,   102,
     103,   104,   105,   106,    45,    46,    47,    48,    49,    50,
      -1,    52,    -1,    -1,    55,    56,    57,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    99,   100,   101,   102,   103,   104,
     105,   106,    -1,    -1,    -1,    -1,    -1,    99,   100,   101,
     102,   103,   104,   105,   106,    45,    46,    47,    48,    49,
      50,    -1,    52,    -1,    -1,    55,    56,    57,    99,   100,
     101,   102,   103,   104,   105,   106,    45,    46,    47,    48,
      49,    50,    -1,    52,    -1,    -1,    55,    56,    57,    -1,
      -1,    -1,    -1,    -1,    84,    85,    45,    46,    47,    48,
      49,    50,    -1,    52,    -1,    -1,    55,    56,    57,    99,
     100,   101,   102,   103,   104,   105,    45,    46,    -1,    48,
      49,    50,    -1,    52,    -1,    -1,    55,    56,    57,    -1,
      99,   100,   101,   102,   103,   104,   105,    45,    46,    47,
      48,    -1,    -1,    -1,    52,    -1,    -1,    55,    56,    57,
      99,   100,   101,   102,   103,   104,   105,    45,    46,    -1,
      48,    -1,    -1,    -1,    52,    -1,    -1,    55,    56,    57,
      99,   100,   101,   102,   103,   104,   105,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    99,   100,   101,   102,   103,   104,   105,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    99,   100,   101,   102,   103,   104,   105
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
      83,    84,    85,    86,    87,    88,    90,    93,    98,   106,
     108,   114,   115,   116,   117,   118,   123,   125,   129,   130,
     131,   132,   136,   138,   139,   140,   142,   143,   144,   156,
     157,     9,    16,    18,    19,    21,    22,    23,    24,    27,
      28,    30,    33,    34,    35,    36,    41,    42,    43,    44,
      86,    87,    88,    89,    93,   124,   125,   126,     4,     5,
       7,     8,    10,    11,    14,    15,    58,    60,    62,    64,
      78,   108,   111,   126,   152,   153,   154,   158,   161,   173,
       1,    34,   106,   126,   127,   128,    12,    13,    20,    29,
      51,    78,    83,   102,   103,   108,   133,   135,   151,   152,
     154,   161,   163,   165,   168,   169,   176,   177,   178,   181,
     154,   161,   178,   126,     1,   106,   178,    34,   133,   178,
      39,    40,    78,   154,   158,   160,   171,   106,   126,   133,
     178,   133,   135,   127,   178,   127,   126,   106,   131,   126,
     178,     0,   116,    47,    96,   133,   178,    94,    95,    47,
     106,   106,   107,   108,   164,   177,   164,   177,   164,   177,
     164,   177,   178,   178,   178,   178,    72,   126,   178,     4,
       5,     7,     8,   112,   126,   174,   175,   178,   182,   183,
      96,   108,    94,    95,   106,     1,   106,   106,     1,   106,
       1,   106,   107,   164,   164,   178,   178,   177,    66,    67,
      68,    69,    70,    77,   126,   178,   177,   177,   109,   158,
     178,     1,   106,     1,   106,    31,    45,    46,    47,    48,
      49,    50,    52,    55,    56,    57,    99,   100,   101,   102,
     103,   104,   105,   107,   134,   151,   179,   181,   106,     1,
     106,    36,   127,   106,     1,   106,     1,   106,     1,   106,
      26,    53,    54,   126,   178,   126,    37,    47,   137,   137,
       1,   106,     1,   106,    39,     1,   106,     1,   106,     1,
     106,     1,    37,   106,     1,   106,   127,    31,    47,   109,
     178,   109,   155,   183,     1,   106,     6,   178,   178,   126,
     109,   178,    31,    31,    31,    31,    37,    31,    37,    31,
      37,    31,    37,    58,    60,    62,    64,   162,   109,   112,
     112,   112,   112,   110,   112,   107,   110,   110,   107,   155,
     109,   158,   183,     6,   178,   106,   106,   106,   126,    31,
     179,    71,    79,    71,    79,    71,    79,    71,    79,    71,
      79,    31,    31,    84,    85,   179,   107,   106,   106,    29,
     178,   178,   178,   178,   178,   178,   178,   178,   178,   178,
     178,   178,   178,   178,   178,   178,   178,   183,    45,    46,
      47,    48,    49,    50,    52,    55,    56,    57,    99,   100,
     101,   102,   103,   104,   105,   107,   134,   106,     1,   106,
     129,     1,   106,   106,   106,   106,   154,   158,   159,   161,
     154,   159,   154,   159,    25,    47,     1,   106,    31,   178,
     178,   106,     9,    89,   106,   119,   120,   121,   122,   106,
     178,   106,   106,   106,   106,   131,   106,   129,   145,   146,
     147,   106,     1,   106,    73,    75,    82,    83,   172,   177,
     178,   106,   107,   134,   106,    96,    97,   110,   106,   107,
      15,    15,    15,   177,   178,   177,   178,   177,   178,   177,
     178,    25,    31,   170,   178,   178,   178,   178,   178,   175,
     178,   178,   179,   134,    96,    97,   110,    29,    59,    61,
      63,    65,    73,    74,    75,    76,    80,    81,    82,    83,
     166,   167,   177,   166,   177,   177,   107,   134,   109,   183,
     178,   134,   178,   178,   178,   178,   178,   178,   178,   178,
     178,   178,   178,   178,   178,   178,   178,   178,   178,   183,
     106,   106,   130,   148,   149,   150,    18,   106,   145,   106,
       1,   106,   106,     1,   106,   106,     1,   106,   178,   178,
     106,   145,   172,   106,     1,   106,   120,   124,   126,   122,
     106,   145,    92,   147,   106,   145,   177,   180,   181,   180,
     180,   180,    47,   106,   109,   155,   178,   109,   183,   177,
     177,   177,    31,    31,    31,    31,   177,   107,   134,   109,
     155,   178,   178,   170,   170,   170,   170,   177,   177,   170,
     177,   177,   183,   109,   134,   134,   148,    18,    90,   141,
     150,   106,   129,   145,   106,   106,   106,     1,   106,    17,
      37,   145,    91,   106,   106,   127,    92,   106,   145,     9,
      45,    46,    48,    49,    50,    52,    55,    56,    57,    99,
     100,   101,   102,   103,   104,   105,    31,   178,   110,   134,
     177,   177,   177,   177,   183,   109,   110,   177,   177,   177,
     177,    31,    73,   167,   134,   109,   141,   106,   129,   106,
     148,   106,   145,    37,   178,    91,   106,     1,   106,   106,
       9,   124,   180,   180,   180,   180,   180,   180,   180,   180,
     180,   180,   180,   180,   180,   180,   180,   180,    73,   106,
     109,   134,    73,   109,   148,   141,   145,    91,   178,     1,
     106,   106,   106,   145,   124,   106,   180,   109,   177,   141,
      91,   106,     1,   106,   106,   145,   145,   106,   106,   106,
     145,   145,    91,   145,    91,    91,   106,    91,   106,   106,
     106
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_uint8 yyr1[] =
{
       0,   113,   114,   115,   115,   116,   116,   116,   116,   116,
     116,   117,   117,   118,   118,   119,   119,   120,   120,   121,
     121,   122,   122,   122,   123,   123,   123,   123,   124,   124,
     124,   125,   125,   125,   125,   125,   125,   125,   125,   125,
     125,   125,   125,   125,   125,   125,   125,   125,   125,   125,
     125,   125,   125,   125,   125,   125,   125,   125,   125,   125,
     125,   125,   125,   125,   125,   125,   125,   125,   125,   125,
     125,   125,   125,   125,   125,   125,   125,   125,   125,   125,
     126,   126,   126,   126,   126,   126,   126,   126,   126,   126,
     126,   126,   126,   126,   126,   126,   126,   126,   126,   126,
     127,   127,   127,   128,   128,   129,   129,   130,   130,   130,
     130,   130,   130,   131,   131,   131,   132,   132,   132,   132,
     132,   132,   132,   132,   132,   132,   132,   132,   132,   132,
     132,   132,   132,   132,   132,   132,   132,   132,   132,   132,
     132,   132,   132,   132,   132,   132,   132,   132,   132,   133,
     133,   133,   133,   133,   133,   133,   133,   133,   133,   134,
     134,   135,   135,   135,   135,   135,   136,   136,   136,   136,
     136,   136,   136,   136,   136,   136,   136,   136,   136,   136,
     136,   136,   137,   137,   138,   138,   138,   138,   138,   138,
     139,   139,   139,   140,   140,   140,   140,   141,   141,   142,
     142,   142,   142,   142,   142,   142,   142,   143,   143,   143,
     144,   145,   145,   146,   146,   147,   147,   148,   148,   149,
     149,   150,   150,   151,   151,   151,   151,   151,   151,   152,
     152,   152,   152,   152,   152,   152,   152,   152,   152,   152,
     152,   152,   153,   153,   154,   154,   154,   154,   155,   155,
     156,   156,   156,   156,   156,   157,   157,   157,   157,   158,
     159,   159,   160,   160,   161,   161,   161,   161,   161,   161,
     161,   161,   161,   161,   161,   161,   161,   161,   161,   161,
     162,   162,   162,   162,   163,   163,   164,   164,   164,   164,
     165,   165,   165,   165,   166,   166,   166,   166,   166,   167,
     168,   168,   168,   168,   168,   168,   168,   168,   168,   168,
     169,   169,   169,   169,   169,   169,   169,   169,   170,   170,
     171,   171,   172,   172,   172,   172,   172,   173,   173,   173,
     174,   174,   174,   175,   175,   175,   175,   175,   176,   176,
     177,   177,   178,   178,   178,   178,   178,   178,   178,   178,
     178,   178,   178,   178,   178,   178,   178,   178,   178,   178,
     178,   179,   179,   179,   179,   179,   179,   179,   179,   179,
     179,   179,   179,   179,   179,   179,   179,   179,   179,   179,
     180,   180,   180,   180,   180,   180,   180,   180,   180,   180,
     180,   180,   180,   180,   180,   180,   180,   180,   181,   181,
     182,   182,   183,   183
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
       1,     1,     1,     1,     1,     1,     3,     4,     3,     4,
       3,     4,     3,     4,     3,     4,     3,     4,     3,     4,
       5,     3,     4,     3,     4,     2,     3,     2,     3,     3,
       4,     3,     4,     3,     4,     2,     2,     3,     3,     0,
       2,     4,     3,     5,     2,     4,     6,     5,     7,     0,
       1,     2,     2,     5,     4,     3,     5,     6,     5,     6,
       5,     6,     5,     6,     4,     4,     5,     7,     5,     5,
       5,     5,     1,     1,     3,     4,     3,     4,     3,     4,
       4,     6,     7,     6,     8,     7,     9,     0,     2,     7,
       8,    11,    12,    12,    13,     9,    10,     4,     6,     7,
       2,     0,     1,     1,     2,     1,     1,     0,     1,     1,
       2,     1,     1,     1,     1,     2,     1,     1,     1,     1,
       1,     1,     1,     3,     5,     6,     8,     3,     3,     2,
       1,     1,     1,     1,     3,     5,     4,     6,     1,     3,
       1,     3,     2,     3,     1,     3,     5,     4,     6,     1,
       1,     1,     1,     1,     5,     2,     5,     2,     5,     2,
       2,     4,     6,     4,     6,     4,     6,     4,     6,     5,
       1,     1,     1,     1,     2,     2,     1,     2,     4,     6,
       4,     4,     1,     1,     1,     1,     5,     2,     2,     2,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       6,     6,     6,     6,     6,     4,     4,     4,     1,     1,
       2,     4,     1,     2,     5,     2,     2,     3,     3,     3,
       1,     3,     3,     3,     3,     3,     3,     3,     2,     2,
       1,     1,     1,     1,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     1,     1,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       1,     1,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     4,     4,
       0,     1,     1,     3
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
#line 340 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2760 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tSTRING: /* tSTRING  */
#line 340 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2766 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tSYMBOL: /* tSYMBOL  */
#line 340 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2772 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tENDCLAUSE: /* tENDCLAUSE  */
#line 340 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2778 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_script: /* script  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2784 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_scriptpart: /* scriptpart  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2790 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_macro: /* macro  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2796 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_factory: /* factory  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2802 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_method: /* method  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2808 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_methodlistline: /* methodlistline  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2814 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_handler: /* handler  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2820 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_CMDID: /* CMDID  */
#line 340 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2826 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_ID: /* ID  */
#line 340 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2832 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmt: /* stmt  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2838 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmt_insideif: /* stmt_insideif  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2844 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtoneliner: /* stmtoneliner  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2850 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_proc: /* proc  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2856 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_asgn: /* asgn  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2862 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_definevars: /* definevars  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2868 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_ifstmt: /* ifstmt  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2874 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_ifelsestmt: /* ifelsestmt  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2880 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_loop: /* loop  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2886 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tell: /* tell  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2892 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_when: /* when  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2898 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtlistline: /* stmtlistline  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2904 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtlistline_insideif: /* stmtlistline_insideif  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2910 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_simpleexpr_nounarymath: /* simpleexpr_nounarymath  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2916 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_primary: /* primary  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2922 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_dotbase: /* dotbase  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2928 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_dotted: /* dotted  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2934 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_cmdbase: /* cmdbase  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2940 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_cmddotted: /* cmddotted  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2946 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_var: /* var  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2952 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_varorchunk: /* varorchunk  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2958 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_varorthe: /* varorthe  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2964 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_chunk: /* chunk  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2970 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_object: /* object  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2976 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_the: /* the  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2982 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_theobj: /* theobj  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2988 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_menu: /* menu  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2994 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_thedatetime: /* thedatetime  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3000 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_thenumberof: /* thenumberof  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3006 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_writablethe: /* writablethe  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3012 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_writabletheobj: /* writabletheobj  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3018 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_list: /* list  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3024 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_proppair: /* proppair  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3030 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_unarymath: /* unarymath  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3036 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_simpleexpr: /* simpleexpr  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3042 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_expr: /* expr  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3048 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_expr_nounarymath: /* expr_nounarymath  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3054 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_expr_noeq: /* expr_noeq  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3060 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_sprite: /* sprite  */
#line 341 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3066 "engines/director/lingo/lingo-gr.cpp"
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
#line 347 "engines/director/lingo/lingo-gr.y"
                                                        { g_lingo->_compiler->_assemblyAST = Common::SharedPtr<Node>(new ScriptNode((yyvsp[0].nodelist))); (yyval.node) = nullptr; }
#line 3336 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 3: /* scriptpartlist: scriptpart  */
#line 349 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 3347 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 4: /* scriptpartlist: scriptpartlist scriptpart  */
#line 355 "engines/director/lingo/lingo-gr.y"
                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 3357 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 5: /* scriptpart: '\n'  */
#line 362 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = nullptr; }
#line 3363 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 10: /* scriptpart: tENDCLAUSE endargdef '\n'  */
#line 367 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = nullptr; delete (yyvsp[-2].s); }
#line 3369 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 11: /* macro: tMACRO ID idlist '\n' stmtlist  */
#line 396 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new HandlerNode((yyvsp[-3].s), (yyvsp[-2].idlist), (yyvsp[0].nodelist)); }
#line 3375 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 12: /* macro: tMACRO ID idlist error '\n' stmtlist  */
#line 397 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-4].s), (yyvsp[-3].idlist), (yyvsp[0].nodelist))); }
#line 3381 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 13: /* factory: tFACTORY ID '\n' methodlist  */
#line 402 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FactoryNode((yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 3387 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 14: /* factory: tFACTORY ID error '\n' methodlist  */
#line 403 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new FactoryNode((yyvsp[-3].s), (yyvsp[0].nodelist))); }
#line 3393 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 15: /* method: tMETHOD ID idlist '\n' stmtlist  */
#line 406 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new HandlerNode((yyvsp[-3].s), (yyvsp[-2].idlist), (yyvsp[0].nodelist)); }
#line 3399 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 16: /* method: tMETHOD ID idlist error '\n' stmtlist  */
#line 407 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-4].s), (yyvsp[-3].idlist), (yyvsp[0].nodelist))); }
#line 3405 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 17: /* methodlist: %empty  */
#line 410 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = new NodeList; }
#line 3411 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 19: /* nonemptymethodlist: methodlistline  */
#line 414 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 3422 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 20: /* nonemptymethodlist: nonemptymethodlist methodlistline  */
#line 420 "engines/director/lingo/lingo-gr.y"
                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 3432 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 21: /* methodlistline: '\n'  */
#line 427 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = nullptr; }
#line 3438 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 23: /* methodlistline: tENDCLAUSE endargdef '\n'  */
#line 429 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = nullptr; delete (yyvsp[-2].s); }
#line 3444 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 24: /* handler: tON ID idlist '\n' stmtlist tENDCLAUSE endargdef '\n'  */
#line 434 "engines/director/lingo/lingo-gr.y"
                                                               {	// D3
		(yyval.node) = new HandlerNode((yyvsp[-6].s), (yyvsp[-5].idlist), (yyvsp[-3].nodelist));
		checkEnd((yyvsp[-2].s), (yyvsp[-6].s), false);
		delete (yyvsp[-2].s); }
#line 3453 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 25: /* handler: tON ID idlist error '\n' stmtlist tENDCLAUSE endargdef '\n'  */
#line 438 "engines/director/lingo/lingo-gr.y"
                                                                      {	// D3
		TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-7].s), (yyvsp[-6].idlist), (yyvsp[-3].nodelist)));
		checkEnd((yyvsp[-2].s), (yyvsp[-7].s), false);
		delete (yyvsp[-2].s); }
#line 3462 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 26: /* handler: tON ID idlist '\n' stmtlist  */
#line 442 "engines/director/lingo/lingo-gr.y"
                                      {	// D4. No 'end' clause
		(yyval.node) = new HandlerNode((yyvsp[-3].s), (yyvsp[-2].idlist), (yyvsp[0].nodelist)); }
#line 3469 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 27: /* handler: tON ID idlist error '\n' stmtlist  */
#line 444 "engines/director/lingo/lingo-gr.y"
                                            {	// D4. No 'end' clause
		TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-4].s), (yyvsp[-3].idlist), (yyvsp[0].nodelist))); }
#line 3476 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 29: /* endargdef: ID  */
#line 449 "engines/director/lingo/lingo-gr.y"
                                                        { delete (yyvsp[0].s); }
#line 3482 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 30: /* endargdef: endargdef ',' ID  */
#line 450 "engines/director/lingo/lingo-gr.y"
                                                { delete (yyvsp[0].s); }
#line 3488 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 32: /* CMDID: tABBREVIATED  */
#line 458 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("abbreviated"); }
#line 3494 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 33: /* CMDID: tABBREV  */
#line 459 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("abbrev"); }
#line 3500 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 34: /* CMDID: tABBR  */
#line 460 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("abbr"); }
#line 3506 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 35: /* CMDID: tAFTER  */
#line 461 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("after"); }
#line 3512 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 36: /* CMDID: tBEFORE  */
#line 462 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("before"); }
#line 3518 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 37: /* CMDID: tCAST  */
#line 463 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("cast"); }
#line 3524 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 38: /* CMDID: tCASTLIB  */
#line 464 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("castLib"); }
#line 3530 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 39: /* CMDID: tCHAR  */
#line 465 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("char"); }
#line 3536 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 40: /* CMDID: tCHARS  */
#line 466 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("chars"); }
#line 3542 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 41: /* CMDID: tDATE  */
#line 467 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("date"); }
#line 3548 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 42: /* CMDID: tDELETE  */
#line 468 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("delete"); }
#line 3554 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 43: /* CMDID: tDOWN  */
#line 469 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("down"); }
#line 3560 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 44: /* CMDID: tFIELD  */
#line 470 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("field"); }
#line 3566 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 45: /* CMDID: tFRAME  */
#line 471 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("frame"); }
#line 3572 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 46: /* CMDID: tHILITE  */
#line 472 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("hilite"); }
#line 3578 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 47: /* CMDID: tIN  */
#line 473 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("in"); }
#line 3584 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 48: /* CMDID: tINTERSECTS  */
#line 474 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("intersects"); }
#line 3590 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 49: /* CMDID: tINTO  */
#line 475 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("into"); }
#line 3596 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 50: /* CMDID: tITEM  */
#line 476 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("item"); }
#line 3602 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 51: /* CMDID: tITEMS  */
#line 477 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("items"); }
#line 3608 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 52: /* CMDID: tLAST  */
#line 478 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("last"); }
#line 3614 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 53: /* CMDID: tLINE  */
#line 479 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("line"); }
#line 3620 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 54: /* CMDID: tLINES  */
#line 480 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("lines"); }
#line 3626 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 55: /* CMDID: tLONG  */
#line 481 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("long"); }
#line 3632 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 56: /* CMDID: tMEMBER  */
#line 482 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("member"); }
#line 3638 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 57: /* CMDID: tMENU  */
#line 483 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("menu"); }
#line 3644 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 58: /* CMDID: tMENUITEM  */
#line 484 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("menuItem"); }
#line 3650 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 59: /* CMDID: tMENUITEMS  */
#line 485 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("menuItems"); }
#line 3656 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 60: /* CMDID: tMOVIE  */
#line 486 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("movie"); }
#line 3662 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 61: /* CMDID: tNEXT  */
#line 487 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("next"); }
#line 3668 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 62: /* CMDID: tNUMBER  */
#line 488 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("number"); }
#line 3674 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 63: /* CMDID: tOF  */
#line 489 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("of"); }
#line 3680 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 64: /* CMDID: tPREVIOUS  */
#line 490 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("previous"); }
#line 3686 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 65: /* CMDID: tREPEAT  */
#line 491 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("repeat"); }
#line 3692 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 66: /* CMDID: tSCRIPT  */
#line 492 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("script"); }
#line 3698 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 67: /* CMDID: tASSERTERROR  */
#line 493 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("scummvmAssertError"); }
#line 3704 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 68: /* CMDID: tSHORT  */
#line 494 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("short"); }
#line 3710 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 69: /* CMDID: tSOUND  */
#line 495 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("sound"); }
#line 3716 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 70: /* CMDID: tSPRITE  */
#line 496 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("sprite"); }
#line 3722 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 71: /* CMDID: tTHE  */
#line 497 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("the"); }
#line 3728 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 72: /* CMDID: tTIME  */
#line 498 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("time"); }
#line 3734 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 73: /* CMDID: tTO  */
#line 499 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("to"); }
#line 3740 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 74: /* CMDID: tWHILE  */
#line 500 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("while"); }
#line 3746 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 75: /* CMDID: tWINDOW  */
#line 501 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("window"); }
#line 3752 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 76: /* CMDID: tWITH  */
#line 502 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("with"); }
#line 3758 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 77: /* CMDID: tWITHIN  */
#line 503 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("within"); }
#line 3764 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 78: /* CMDID: tWORD  */
#line 504 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("word"); }
#line 3770 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 79: /* CMDID: tWORDS  */
#line 505 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("words"); }
#line 3776 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 81: /* ID: tELSE  */
#line 509 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("else"); }
#line 3782 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 82: /* ID: tENDCLAUSE  */
#line 510 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("end"); delete (yyvsp[0].s); }
#line 3788 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 83: /* ID: tEXIT  */
#line 511 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("exit"); }
#line 3794 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 84: /* ID: tFACTORY  */
#line 512 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("factory"); }
#line 3800 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 85: /* ID: tGLOBAL  */
#line 513 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("global"); }
#line 3806 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 86: /* ID: tGO  */
#line 514 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("go"); }
#line 3812 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 87: /* ID: tIF  */
#line 515 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("if"); }
#line 3818 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 88: /* ID: tINSTANCE  */
#line 516 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("instance"); }
#line 3824 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 89: /* ID: tMACRO  */
#line 517 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("macro"); }
#line 3830 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 90: /* ID: tMETHOD  */
#line 518 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("method"); }
#line 3836 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 91: /* ID: tON  */
#line 519 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("on"); }
#line 3842 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 92: /* ID: tOPEN  */
#line 520 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("open"); }
#line 3848 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 93: /* ID: tPLAY  */
#line 521 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("play"); }
#line 3854 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 94: /* ID: tPROPERTY  */
#line 522 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("property"); }
#line 3860 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 95: /* ID: tPUT  */
#line 523 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("put"); }
#line 3866 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 96: /* ID: tRETURN  */
#line 524 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("return"); }
#line 3872 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 97: /* ID: tSET  */
#line 525 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("set"); }
#line 3878 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 98: /* ID: tTELL  */
#line 526 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("tell"); }
#line 3884 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 99: /* ID: tTHEN  */
#line 527 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("then"); }
#line 3890 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 100: /* idlist: %empty  */
#line 530 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.idlist) = new IDList; }
#line 3896 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 103: /* nonemptyidlist: ID  */
#line 535 "engines/director/lingo/lingo-gr.y"
                                                                {
		Common::Array<Common::String *> *list = new IDList;
		list->push_back((yyvsp[0].s));
		(yyval.idlist) = list; }
#line 3905 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 104: /* nonemptyidlist: nonemptyidlist ',' ID  */
#line 539 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyvsp[-2].idlist)->push_back((yyvsp[0].s));
		(yyval.idlist) = (yyvsp[-2].idlist); }
#line 3913 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 106: /* stmt: tENDIF '\n'  */
#line 550 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = nullptr; }
#line 3919 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 116: /* proc: CMDID cmdargs '\n'  */
#line 566 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode((yyvsp[-2].s), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 3925 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 117: /* proc: CMDID cmdargs error '\n'  */
#line 567 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new CmdNode((yyvsp[-3].s), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 3931 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 118: /* proc: tPUT cmdargs '\n'  */
#line 568 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new CmdNode(new Common::String("put"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 3937 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 119: /* proc: tPUT cmdargs error '\n'  */
#line 569 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("put"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 3943 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 120: /* proc: tGO cmdargs '\n'  */
#line 570 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new CmdNode(new Common::String("go"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 3949 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 121: /* proc: tGO cmdargs error '\n'  */
#line 571 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("go"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 3955 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 122: /* proc: tGO frameargs '\n'  */
#line 572 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("go"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 3961 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 123: /* proc: tGO frameargs error '\n'  */
#line 573 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("go"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 3967 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 124: /* proc: tPLAY cmdargs '\n'  */
#line 574 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("play"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 3973 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 125: /* proc: tPLAY cmdargs error '\n'  */
#line 575 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("play"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 3979 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 126: /* proc: tPLAY frameargs '\n'  */
#line 576 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("play"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 3985 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 127: /* proc: tPLAY frameargs error '\n'  */
#line 577 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("play"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 3991 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 128: /* proc: tOPEN cmdargs '\n'  */
#line 578 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("open"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 3997 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 129: /* proc: tOPEN cmdargs error '\n'  */
#line 579 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("open"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4003 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 130: /* proc: tOPEN expr tWITH expr '\n'  */
#line 580 "engines/director/lingo/lingo-gr.y"
                                                 {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[-1].node));
		(yyval.node) = new CmdNode(new Common::String("open"), args, g_lingo->_compiler->_linenumber - 1); }
#line 4013 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 131: /* proc: tNEXT tREPEAT '\n'  */
#line 585 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new NextRepeatNode(); }
#line 4019 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 132: /* proc: tNEXT tREPEAT error '\n'  */
#line 586 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new NextRepeatNode()); }
#line 4025 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 133: /* proc: tEXIT tREPEAT '\n'  */
#line 587 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new ExitRepeatNode(); }
#line 4031 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 134: /* proc: tEXIT tREPEAT error '\n'  */
#line 588 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new ExitRepeatNode()); }
#line 4037 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 135: /* proc: tEXIT '\n'  */
#line 589 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new ExitNode(); }
#line 4043 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 136: /* proc: tEXIT error '\n'  */
#line 590 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new ExitNode()); }
#line 4049 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 137: /* proc: tRETURN '\n'  */
#line 591 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new ReturnNode(nullptr); }
#line 4055 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 138: /* proc: tRETURN error '\n'  */
#line 592 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new ReturnNode(nullptr)); }
#line 4061 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 139: /* proc: tRETURN expr '\n'  */
#line 593 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new ReturnNode((yyvsp[-1].node)); }
#line 4067 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 140: /* proc: tRETURN expr error '\n'  */
#line 594 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new ReturnNode((yyvsp[-2].node))); }
#line 4073 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 141: /* proc: tDELETE chunk '\n'  */
#line 595 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new DeleteNode((yyvsp[-1].node)); }
#line 4079 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 142: /* proc: tDELETE chunk error '\n'  */
#line 596 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new DeleteNode((yyvsp[-2].node))); }
#line 4085 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 143: /* proc: tHILITE chunk '\n'  */
#line 597 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new HiliteNode((yyvsp[-1].node)); }
#line 4091 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 144: /* proc: tHILITE chunk error '\n'  */
#line 598 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new HiliteNode((yyvsp[-2].node))); }
#line 4097 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 145: /* proc: tASSERTERROR stmtoneliner  */
#line 599 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new AssertErrorNode((yyvsp[0].node)); }
#line 4103 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 146: /* proc: cmddotted '\n'  */
#line 600 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = dotCmd((yyvsp[-1].node)); if (!(yyval.node)) YYABORT; }
#line 4109 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 147: /* proc: tDELETE dotted '\n'  */
#line 601 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new DeleteNode(dotTarget((yyvsp[-1].node))); }
#line 4115 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 148: /* proc: tHILITE dotted '\n'  */
#line 602 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new HiliteNode(dotTarget((yyvsp[-1].node))); }
#line 4121 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 149: /* cmdargs: %empty  */
#line 605 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `cmd`
		(yyval.nodelist) = new NodeList; }
#line 4129 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 150: /* cmdargs: expr trailingcomma  */
#line 608 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `cmd arg` and `cmd(arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-1].node));
		(yyval.nodelist) = args; }
#line 4139 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 151: /* cmdargs: expr ',' nonemptyexprlist trailingcomma  */
#line 613 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `cmd arg, ...)
		(yyvsp[-1].nodelist)->insert_at(0, (yyvsp[-3].node));
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4148 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 152: /* cmdargs: expr expr_nounarymath trailingcomma  */
#line 617 "engines/director/lingo/lingo-gr.y"
                                                                        {
		// This matches `cmd arg arg`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-2].node));
		args->push_back((yyvsp[-1].node));
		(yyval.nodelist) = args; }
#line 4159 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 153: /* cmdargs: expr expr_nounarymath ',' nonemptyexprlist trailingcomma  */
#line 623 "engines/director/lingo/lingo-gr.y"
                                                                                {
		// This matches `cmd arg arg, ...`
		(yyvsp[-1].nodelist)->insert_at(0, (yyvsp[-3].node));
		(yyvsp[-1].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4169 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 154: /* cmdargs: '(' ')'  */
#line 628 "engines/director/lingo/lingo-gr.y"
                                                                        {
		// This matches `cmd()`
		(yyval.nodelist) = new NodeList; }
#line 4177 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 155: /* cmdargs: '(' expr ',' ')'  */
#line 631 "engines/director/lingo/lingo-gr.y"
                           {
		// This matches `cmd(arg,)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-2].node));
		(yyval.nodelist) = args; }
#line 4187 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 156: /* cmdargs: '(' expr ',' nonemptyexprlist trailingcomma ')'  */
#line 636 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `cmd(arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4196 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 157: /* cmdargs: '(' var expr_nounarymath trailingcomma ')'  */
#line 640 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `obj(method arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[-2].node));
		(yyval.nodelist) = args; }
#line 4207 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 158: /* cmdargs: '(' var expr_nounarymath ',' nonemptyexprlist trailingcomma ')'  */
#line 646 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `obj(method arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-5].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4217 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 161: /* frameargs: tFRAME expr  */
#line 659 "engines/director/lingo/lingo-gr.y"
                                                                        {
		// This matches `play frame arg`
		NodeList *args = new NodeList;
		args->push_back(new FrameNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4227 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 162: /* frameargs: tMOVIE expr  */
#line 664 "engines/director/lingo/lingo-gr.y"
                                                                                {
		// This matches `play movie arg`
		NodeList *args = new NodeList;
		args->push_back(new IntNode(1));
		args->push_back(new MovieNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4238 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 163: /* frameargs: tFRAME expr tOF tMOVIE expr  */
#line 670 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `play frame arg of movie arg`
		NodeList *args = new NodeList;
		args->push_back(new FrameNode((yyvsp[-3].node)));
		args->push_back(new MovieNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4249 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 164: /* frameargs: expr tOF tMOVIE expr  */
#line 676 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `play arg of movie arg` (weird but valid)
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back(new MovieNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4260 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 165: /* frameargs: tFRAME expr expr_nounarymath  */
#line 682 "engines/director/lingo/lingo-gr.y"
                                                        {
		// This matches `play frame arg arg` (also weird but valid)
		NodeList *args = new NodeList;
		args->push_back(new FrameNode((yyvsp[-1].node)));
		args->push_back((yyvsp[0].node));
		(yyval.nodelist) = args; }
#line 4271 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 166: /* asgn: tPUT expr tINTO varorchunk '\n'  */
#line 690 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new PutIntoNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4277 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 167: /* asgn: tPUT expr tINTO varorchunk error '\n'  */
#line 691 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new PutIntoNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4283 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 168: /* asgn: tPUT expr tAFTER varorchunk '\n'  */
#line 692 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutAfterNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4289 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 169: /* asgn: tPUT expr tAFTER varorchunk error '\n'  */
#line 693 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new PutAfterNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4295 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 170: /* asgn: tPUT expr tBEFORE varorchunk '\n'  */
#line 694 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutBeforeNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4301 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 171: /* asgn: tPUT expr tBEFORE varorchunk error '\n'  */
#line 695 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new PutBeforeNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4307 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 172: /* asgn: tSET varorthe to expr '\n'  */
#line 696 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new SetNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4313 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 173: /* asgn: tSET varorthe to expr error '\n'  */
#line 697 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new SetNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4319 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 174: /* asgn: CMDID tEQ expr '\n'  */
#line 698 "engines/director/lingo/lingo-gr.y"
                                                        { // D7
		if (g_director->getVersion() >= 700) {
			(yyval.node) = new SetNode(new VarNode((yyvsp[-3].s)), (yyvsp[-1].node));
		} else {
			yyerror("syntax error, unexpected tEQ");
			delete (yyvsp[-1].node);
			TRIM_GARBAGE((yyval.node), new CmdNode((yyvsp[-3].s), new NodeList, g_lingo->_compiler->_linenumber - 1));
		} }
#line 4332 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 175: /* asgn: cmddotted tEQ expr '\n'  */
#line 706 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = dotAssign((yyvsp[-3].node), (yyvsp[-1].node)); if (!(yyval.node)) YYABORT; }
#line 4338 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 176: /* asgn: tCMDTHE ID tEQ expr '\n'  */
#line 707 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SetNode(new TheNode((yyvsp[-3].s)), (yyvsp[-1].node)); }
#line 4344 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 177: /* asgn: tCMDTHE ID tOF writabletheobj tEQ expr '\n'  */
#line 708 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SetNode(new TheOfNode((yyvsp[-5].s), (yyvsp[-3].node)), (yyvsp[-1].node)); }
#line 4350 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 178: /* asgn: tSET dotted to expr '\n'  */
#line 709 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = dotAssign((yyvsp[-3].node), (yyvsp[-1].node)); if (!(yyval.node)) YYABORT; }
#line 4356 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 179: /* asgn: tPUT expr tINTO dotted '\n'  */
#line 710 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutIntoNode((yyvsp[-3].node), dotTarget((yyvsp[-1].node))); }
#line 4362 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 180: /* asgn: tPUT expr tAFTER dotted '\n'  */
#line 711 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutAfterNode((yyvsp[-3].node), dotTarget((yyvsp[-1].node))); }
#line 4368 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 181: /* asgn: tPUT expr tBEFORE dotted '\n'  */
#line 712 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutBeforeNode((yyvsp[-3].node), dotTarget((yyvsp[-1].node))); }
#line 4374 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 184: /* definevars: tGLOBAL idlist '\n'  */
#line 717 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new GlobalNode((yyvsp[-1].idlist)); }
#line 4380 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 185: /* definevars: tGLOBAL idlist error '\n'  */
#line 718 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new GlobalNode((yyvsp[-2].idlist))); }
#line 4386 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 186: /* definevars: tPROPERTY idlist '\n'  */
#line 719 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new PropertyNode((yyvsp[-1].idlist)); }
#line 4392 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 187: /* definevars: tPROPERTY idlist error '\n'  */
#line 720 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new PropertyNode((yyvsp[-2].idlist))); }
#line 4398 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 188: /* definevars: tINSTANCE idlist '\n'  */
#line 721 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new InstanceNode((yyvsp[-1].idlist)); }
#line 4404 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 189: /* definevars: tINSTANCE idlist error '\n'  */
#line 722 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new InstanceNode((yyvsp[-2].idlist))); }
#line 4410 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 190: /* ifstmt: tIF expr tTHEN stmt  */
#line 725 "engines/director/lingo/lingo-gr.y"
                            {
		NodeList *stmtlist = new NodeList;
		stmtlist->push_back((yyvsp[0].node));
		(yyval.node) = new IfStmtNode((yyvsp[-2].node), stmtlist); }
#line 4419 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 191: /* ifstmt: tIF expr tTHEN '\n' stmtlist_insideif endif  */
#line 729 "engines/director/lingo/lingo-gr.y"
                                                      {
		(yyval.node) = new IfStmtNode((yyvsp[-4].node), (yyvsp[-1].nodelist)); }
#line 4426 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 192: /* ifstmt: tIF expr tTHEN error '\n' stmtlist_insideif endif  */
#line 731 "engines/director/lingo/lingo-gr.y"
                                                            {
		TRIM_GARBAGE((yyval.node), new IfStmtNode((yyvsp[-5].node), (yyvsp[-1].nodelist))); }
#line 4433 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 193: /* ifelsestmt: tIF expr tTHEN stmt tELSE stmt  */
#line 735 "engines/director/lingo/lingo-gr.y"
                                                         {
		NodeList *stmtlist1 = new NodeList;
		stmtlist1->push_back((yyvsp[-2].node));
		NodeList *stmtlist2 = new NodeList;
		stmtlist2->push_back((yyvsp[0].node));
		(yyval.node) = new IfElseStmtNode((yyvsp[-4].node), stmtlist1, stmtlist2); }
#line 4444 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 194: /* ifelsestmt: tIF expr tTHEN stmt tELSE '\n' stmtlist_insideif endif  */
#line 741 "engines/director/lingo/lingo-gr.y"
                                                                                   {
		NodeList *stmtlist1 = new NodeList;
		stmtlist1->push_back((yyvsp[-4].node));
		(yyval.node) = new IfElseStmtNode((yyvsp[-6].node), stmtlist1, (yyvsp[-1].nodelist)); }
#line 4453 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 195: /* ifelsestmt: tIF expr tTHEN '\n' stmtlist_insideif tELSE stmt  */
#line 745 "engines/director/lingo/lingo-gr.y"
                                                                             {
		NodeList *stmtlist2 = new NodeList;
		stmtlist2->push_back((yyvsp[0].node));
		(yyval.node) = new IfElseStmtNode((yyvsp[-5].node), (yyvsp[-2].nodelist), stmtlist2); }
#line 4462 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 196: /* ifelsestmt: tIF expr tTHEN '\n' stmtlist_insideif tELSE '\n' stmtlist_insideif endif  */
#line 749 "engines/director/lingo/lingo-gr.y"
                                                                                                         {
		(yyval.node) = new IfElseStmtNode((yyvsp[-7].node), (yyvsp[-4].nodelist), (yyvsp[-1].nodelist)); }
#line 4469 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 197: /* endif: %empty  */
#line 753 "engines/director/lingo/lingo-gr.y"
                        {
		LingoCompiler *compiler = g_lingo->_compiler;
		warning("LingoCompiler::parse: no end if at line %d col %d in %s id: %d",
			compiler->_linenumber, compiler->_colnumber, scriptType2str(compiler->_assemblyContext->_scriptType),
			compiler->_assemblyContext->_id);

		}
#line 4481 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 199: /* loop: tREPEAT tWHILE expr '\n' stmtlist tENDREPEAT '\n'  */
#line 762 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyval.node) = new RepeatWhileNode((yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4488 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 200: /* loop: tREPEAT tWHILE expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 764 "engines/director/lingo/lingo-gr.y"
                                                                  {
		TRIM_GARBAGE((yyval.node), new RepeatWhileNode((yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4495 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 201: /* loop: tREPEAT tWITH ID tEQ expr tTO expr '\n' stmtlist tENDREPEAT '\n'  */
#line 766 "engines/director/lingo/lingo-gr.y"
                                                                                       {
		(yyval.node) = new RepeatWithToNode((yyvsp[-8].s), (yyvsp[-6].node), false, (yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4502 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 202: /* loop: tREPEAT tWITH ID tEQ expr tTO expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 768 "engines/director/lingo/lingo-gr.y"
                                                                                             {
		TRIM_GARBAGE((yyval.node), new RepeatWithToNode((yyvsp[-9].s), (yyvsp[-7].node), false, (yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4509 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 203: /* loop: tREPEAT tWITH ID tEQ expr tDOWN tTO expr '\n' stmtlist tENDREPEAT '\n'  */
#line 770 "engines/director/lingo/lingo-gr.y"
                                                                                             {
		(yyval.node) = new RepeatWithToNode((yyvsp[-9].s), (yyvsp[-7].node), true, (yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4516 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 204: /* loop: tREPEAT tWITH ID tEQ expr tDOWN tTO expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 772 "engines/director/lingo/lingo-gr.y"
                                                                                                   {
		TRIM_GARBAGE((yyval.node), new RepeatWithToNode((yyvsp[-10].s), (yyvsp[-8].node), true, (yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4523 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 205: /* loop: tREPEAT tWITH ID tIN expr '\n' stmtlist tENDREPEAT '\n'  */
#line 774 "engines/director/lingo/lingo-gr.y"
                                                                  {
		(yyval.node) = new RepeatWithInNode((yyvsp[-6].s), (yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4530 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 206: /* loop: tREPEAT tWITH ID tIN expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 776 "engines/director/lingo/lingo-gr.y"
                                                                        {
		TRIM_GARBAGE((yyval.node), new RepeatWithInNode((yyvsp[-7].s), (yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4537 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 207: /* tell: tTELL expr tTO stmtoneliner  */
#line 780 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *stmtlist = new NodeList;
		stmtlist->push_back((yyvsp[0].node));
		(yyval.node) = new TellNode((yyvsp[-2].node), stmtlist); }
#line 4546 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 208: /* tell: tTELL expr '\n' stmtlist tENDTELL '\n'  */
#line 784 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyval.node) = new TellNode((yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4553 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 209: /* tell: tTELL expr error '\n' stmtlist tENDTELL '\n'  */
#line 786 "engines/director/lingo/lingo-gr.y"
                                                        {
		TRIM_GARBAGE((yyval.node), new TellNode((yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4560 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 210: /* when: tWHEN '\n'  */
#line 790 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new WhenNode((yyvsp[-1].w).eventName, (yyvsp[-1].w).stmt); }
#line 4566 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 211: /* stmtlist: %empty  */
#line 792 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = new NodeList; }
#line 4572 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 213: /* nonemptystmtlist: stmtlistline  */
#line 797 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 4583 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 214: /* nonemptystmtlist: nonemptystmtlist stmtlistline  */
#line 803 "engines/director/lingo/lingo-gr.y"
                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4593 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 215: /* stmtlistline: '\n'  */
#line 810 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = nullptr; }
#line 4599 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 217: /* stmtlist_insideif: %empty  */
#line 814 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.nodelist) = new NodeList; }
#line 4605 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 219: /* nonemptystmtlist_insideif: stmtlistline_insideif  */
#line 819 "engines/director/lingo/lingo-gr.y"
                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 4616 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 220: /* nonemptystmtlist_insideif: nonemptystmtlist_insideif stmtlistline_insideif  */
#line 825 "engines/director/lingo/lingo-gr.y"
                                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4626 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 221: /* stmtlistline_insideif: '\n'  */
#line 832 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = nullptr; }
#line 4632 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 225: /* simpleexpr_nounarymath: tNOT simpleexpr  */
#line 840 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new UnaryOpNode(LC::c_not, (yyvsp[0].node)); }
#line 4638 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 229: /* primary: tINT  */
#line 848 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new IntNode((yyvsp[0].i)); }
#line 4644 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 230: /* primary: tFLOAT  */
#line 849 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new FloatNode((yyvsp[0].f)); }
#line 4650 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 231: /* primary: tSYMBOL  */
#line 850 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new SymbolNode((yyvsp[0].s)); }
#line 4656 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 232: /* primary: tSTRING  */
#line 851 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new StringNode((yyvsp[0].s)); }
#line 4662 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 233: /* primary: ID '(' ')'  */
#line 852 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new FuncNode((yyvsp[-2].s), new NodeList); }
#line 4668 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 234: /* primary: ID '(' nonemptyexprlist trailingcomma ')'  */
#line 853 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new FuncNode((yyvsp[-4].s), (yyvsp[-2].nodelist)); }
#line 4674 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 235: /* primary: ID '(' var expr_nounarymath trailingcomma ')'  */
#line 854 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `obj(method arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[-2].node));
		(yyval.node) = new FuncNode((yyvsp[-5].s), args); }
#line 4685 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 236: /* primary: ID '(' var expr_nounarymath ',' nonemptyexprlist trailingcomma ')'  */
#line 860 "engines/director/lingo/lingo-gr.y"
                                                                                                {
		// This matches `obj(method arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-5].node));
		(yyval.node) = new FuncNode((yyvsp[-7].s), (yyvsp[-2].nodelist)); }
#line 4695 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 237: /* primary: ID tREFPAREN dotargs  */
#line 865 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode((yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 4701 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 238: /* primary: '(' expr ')'  */
#line 866 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = (yyvsp[-1].node); }
#line 4707 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 239: /* primary: tTHE ID  */
#line 867 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheNode((yyvsp[0].s)); }
#line 4713 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 244: /* dotted: dotbase tDOT tVARID  */
#line 879 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotProp((yyvsp[-2].node), (yyvsp[0].s)); }
#line 4719 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 245: /* dotted: dotbase tDOT tVARID tREFPAREN dotargs  */
#line 880 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotMethod((yyvsp[-4].node), (yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 4725 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 246: /* dotted: dotbase tINDEX expr ']'  */
#line 881 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotIndex((yyvsp[-3].node), (yyvsp[-1].node), nullptr); }
#line 4731 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 247: /* dotted: dotbase tINDEX expr tRANGE expr ']'  */
#line 882 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = dotIndex((yyvsp[-5].node), (yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4737 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 248: /* dotargs: ')'  */
#line 885 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.nodelist) = new NodeList; }
#line 4743 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 249: /* dotargs: nonemptyexprlist trailingcomma ')'  */
#line 886 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4749 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 250: /* cmdbase: CMDID  */
#line 890 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new VarNode((yyvsp[0].s)); }
#line 4755 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 251: /* cmdbase: CMDID tREFPAREN dotargs  */
#line 891 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode((yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 4761 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 252: /* cmdbase: tCMDTHE ID  */
#line 892 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNode((yyvsp[0].s)); }
#line 4767 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 253: /* cmdbase: '(' expr ')'  */
#line 893 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = (yyvsp[-1].node); }
#line 4773 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 255: /* cmddotted: cmdbase tDOT tVARID  */
#line 897 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotProp((yyvsp[-2].node), (yyvsp[0].s)); }
#line 4779 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 256: /* cmddotted: cmdbase tDOT tVARID tREFPAREN dotargs  */
#line 898 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotMethod((yyvsp[-4].node), (yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 4785 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 257: /* cmddotted: cmdbase tINDEX expr ']'  */
#line 899 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotIndex((yyvsp[-3].node), (yyvsp[-1].node), nullptr); }
#line 4791 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 258: /* cmddotted: cmdbase tINDEX expr tRANGE expr ']'  */
#line 900 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = dotIndex((yyvsp[-5].node), (yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4797 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 259: /* var: ID  */
#line 903 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new VarNode((yyvsp[0].s)); }
#line 4803 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 264: /* chunk: tFIELD simpleexpr tOF tCASTLIB simpleexpr  */
#line 913 "engines/director/lingo/lingo-gr.y"
                                                       {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[0].node));
		(yyval.node) = new FuncNode(new Common::String("field"), args);	}
#line 4813 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 265: /* chunk: tFIELD refargs  */
#line 918 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("field"), (yyvsp[0].nodelist)); }
#line 4819 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 266: /* chunk: tCAST simpleexpr tOF tCASTLIB simpleexpr  */
#line 919 "engines/director/lingo/lingo-gr.y"
                                                         {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[0].node));
		(yyval.node) = new FuncNode(new Common::String("cast"), args);	}
#line 4829 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 267: /* chunk: tCAST refargs  */
#line 924 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("cast"), (yyvsp[0].nodelist)); }
#line 4835 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 268: /* chunk: tMEMBER simpleexpr tOF tCASTLIB simpleexpr  */
#line 925 "engines/director/lingo/lingo-gr.y"
                                                           {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[0].node));
		(yyval.node) = new FuncNode(new Common::String("member"), args);	}
#line 4845 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 269: /* chunk: tMEMBER refargs  */
#line 930 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("member"), (yyvsp[0].nodelist)); }
#line 4851 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 270: /* chunk: tCASTLIB refargs  */
#line 931 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("castLib"), (yyvsp[0].nodelist)); }
#line 4857 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 271: /* chunk: tCHAR expr tOF simpleexpr  */
#line 932 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkChar, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 4864 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 272: /* chunk: tCHAR expr tTO expr tOF simpleexpr  */
#line 934 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkChar, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4871 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 273: /* chunk: tWORD expr tOF simpleexpr  */
#line 936 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkWord, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 4878 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 274: /* chunk: tWORD expr tTO expr tOF simpleexpr  */
#line 938 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkWord, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4885 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 275: /* chunk: tITEM expr tOF simpleexpr  */
#line 940 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkItem, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 4892 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 276: /* chunk: tITEM expr tTO expr tOF simpleexpr  */
#line 942 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkItem, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4899 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 277: /* chunk: tLINE expr tOF simpleexpr  */
#line 944 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkLine, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 4906 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 278: /* chunk: tLINE expr tTO expr tOF simpleexpr  */
#line 946 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkLine, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4913 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 279: /* chunk: tTHE tLAST chunktype inof simpleexpr  */
#line 948 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new TheLastNode((yyvsp[-2].chunktype), (yyvsp[0].node)); }
#line 4919 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 280: /* chunktype: tCHAR  */
#line 951 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.chunktype) = kChunkChar; }
#line 4925 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 281: /* chunktype: tWORD  */
#line 952 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.chunktype) = kChunkWord; }
#line 4931 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 282: /* chunktype: tITEM  */
#line 953 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.chunktype) = kChunkItem; }
#line 4937 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 283: /* chunktype: tLINE  */
#line 954 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.chunktype) = kChunkLine; }
#line 4943 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 284: /* object: tSCRIPT refargs  */
#line 957 "engines/director/lingo/lingo-gr.y"
                                { (yyval.node) = new FuncNode(new Common::String("script"), (yyvsp[0].nodelist)); }
#line 4949 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 285: /* object: tWINDOW refargs  */
#line 958 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("window"), (yyvsp[0].nodelist)); }
#line 4955 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 286: /* refargs: simpleexpr  */
#line 961 "engines/director/lingo/lingo-gr.y"
                                                                                {
		// This matches `ref arg` and `ref(arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[0].node));
		(yyval.nodelist) = args; }
#line 4965 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 287: /* refargs: '(' ')'  */
#line 966 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `ref()`
		(yyval.nodelist) = new NodeList; }
#line 4973 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 288: /* refargs: '(' expr ',' ')'  */
#line 969 "engines/director/lingo/lingo-gr.y"
                           {
		// This matches `ref(arg,)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-2].node));
		(yyval.nodelist) = args; }
#line 4983 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 289: /* refargs: '(' expr ',' nonemptyexprlist trailingcomma ')'  */
#line 974 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `ref(arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4992 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 290: /* the: tTHE ID tOF theobj  */
#line 980 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new TheOfNode((yyvsp[-2].s), (yyvsp[0].node)); }
#line 4998 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 291: /* the: tTHE tNUMBER tOF theobj  */
#line 981 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheOfNode(new Common::String("number"), (yyvsp[0].node)); }
#line 5004 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 296: /* theobj: tMENUITEM simpleexpr tOF tMENU simpleexpr  */
#line 988 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new MenuItemNode((yyvsp[-3].node), (yyvsp[0].node)); }
#line 5010 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 297: /* theobj: tSOUND simpleexpr  */
#line 989 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SoundNode((yyvsp[0].node)); }
#line 5016 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 298: /* theobj: tSPRITE simpleexpr  */
#line 990 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SpriteNode((yyvsp[0].node)); }
#line 5022 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 299: /* menu: tMENU simpleexpr  */
#line 993 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new MenuNode((yyvsp[0].node)); }
#line 5028 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 300: /* thedatetime: tTHE tABBREVIATED tDATE  */
#line 995 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheDate); }
#line 5034 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 301: /* thedatetime: tTHE tABBREVIATED tTIME  */
#line 996 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheTime); }
#line 5040 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 302: /* thedatetime: tTHE tABBREV tDATE  */
#line 997 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheDate); }
#line 5046 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 303: /* thedatetime: tTHE tABBREV tTIME  */
#line 998 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheTime); }
#line 5052 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 304: /* thedatetime: tTHE tABBR tDATE  */
#line 999 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheDate); }
#line 5058 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 305: /* thedatetime: tTHE tABBR tTIME  */
#line 1000 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheTime); }
#line 5064 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 306: /* thedatetime: tTHE tLONG tDATE  */
#line 1001 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheLong, kTheDate); }
#line 5070 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 307: /* thedatetime: tTHE tLONG tTIME  */
#line 1002 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheLong, kTheTime); }
#line 5076 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 308: /* thedatetime: tTHE tSHORT tDATE  */
#line 1003 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheShort, kTheDate); }
#line 5082 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 309: /* thedatetime: tTHE tSHORT tTIME  */
#line 1004 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheShort, kTheTime); }
#line 5088 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 310: /* thenumberof: tTHE tNUMBER tOF tCHARS inof simpleexpr  */
#line 1008 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfChars, (yyvsp[0].node)); }
#line 5094 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 311: /* thenumberof: tTHE tNUMBER tOF tWORDS inof simpleexpr  */
#line 1009 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfWords, (yyvsp[0].node)); }
#line 5100 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 312: /* thenumberof: tTHE tNUMBER tOF tITEMS inof simpleexpr  */
#line 1010 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfItems, (yyvsp[0].node)); }
#line 5106 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 313: /* thenumberof: tTHE tNUMBER tOF tLINES inof simpleexpr  */
#line 1011 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfLines, (yyvsp[0].node)); }
#line 5112 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 314: /* thenumberof: tTHE tNUMBER tOF tMENUITEMS inof menu  */
#line 1012 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfMenuItems, (yyvsp[0].node)); }
#line 5118 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 315: /* thenumberof: tTHE tNUMBER tOF tMENUS  */
#line 1013 "engines/director/lingo/lingo-gr.y"
                                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfMenus, nullptr); }
#line 5124 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 316: /* thenumberof: tTHE tNUMBER tOF tXTRAS  */
#line 1014 "engines/director/lingo/lingo-gr.y"
                                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfXtras, nullptr); }
#line 5130 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 317: /* thenumberof: tTHE tNUMBER tOF tCASTLIBS  */
#line 1015 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheNumberOfNode(kNumberOfCastlibs, nullptr); }
#line 5136 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 320: /* writablethe: tTHE ID  */
#line 1020 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNode((yyvsp[0].s)); }
#line 5142 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 321: /* writablethe: tTHE ID tOF writabletheobj  */
#line 1021 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new TheOfNode((yyvsp[-2].s), (yyvsp[0].node)); }
#line 5148 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 323: /* writabletheobj: tMENU expr_noeq  */
#line 1025 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new MenuNode((yyvsp[0].node)); }
#line 5154 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 324: /* writabletheobj: tMENUITEM expr_noeq tOF tMENU expr_noeq  */
#line 1026 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new MenuItemNode((yyvsp[-3].node), (yyvsp[0].node)); }
#line 5160 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 325: /* writabletheobj: tSOUND expr_noeq  */
#line 1027 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SoundNode((yyvsp[0].node)); }
#line 5166 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 326: /* writabletheobj: tSPRITE expr_noeq  */
#line 1028 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SpriteNode((yyvsp[0].node)); }
#line 5172 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 327: /* list: '[' exprlist ']'  */
#line 1031 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new ListNode((yyvsp[-1].nodelist)); }
#line 5178 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 328: /* list: '[' ':' ']'  */
#line 1032 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropListNode(new NodeList); }
#line 5184 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 329: /* list: '[' proplist ']'  */
#line 1033 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropListNode((yyvsp[-1].nodelist)); }
#line 5190 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 330: /* proplist: proppair  */
#line 1039 "engines/director/lingo/lingo-gr.y"
                                                        {
		NodeList *list = new NodeList;
		list->push_back((yyvsp[0].node));
		(yyval.nodelist) = list; }
#line 5199 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 331: /* proplist: proplist ',' proppair  */
#line 1043 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5207 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 332: /* proplist: proplist ',' expr  */
#line 1046 "engines/director/lingo/lingo-gr.y"
                                        {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5215 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 333: /* proppair: tSYMBOL ':' expr  */
#line 1051 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new PropPairNode(new SymbolNode((yyvsp[-2].s)), (yyvsp[0].node)); }
#line 5221 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 334: /* proppair: ID ':' expr  */
#line 1052 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropPairNode(new SymbolNode((yyvsp[-2].s)), (yyvsp[0].node)); }
#line 5227 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 335: /* proppair: tSTRING ':' expr  */
#line 1053 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropPairNode(new StringNode((yyvsp[-2].s)), (yyvsp[0].node)); }
#line 5233 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 336: /* proppair: tINT ':' expr  */
#line 1054 "engines/director/lingo/lingo-gr.y"
                                    { (yyval.node) = new PropPairNode(new IntNode((yyvsp[-2].i)), (yyvsp[0].node)); }
#line 5239 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 337: /* proppair: tFLOAT ':' expr  */
#line 1055 "engines/director/lingo/lingo-gr.y"
                                    { (yyval.node) = new PropPairNode(new FloatNode((yyvsp[-2].f)), (yyvsp[0].node)); }
#line 5245 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 338: /* unarymath: '+' simpleexpr  */
#line 1058 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = (yyvsp[0].node); }
#line 5251 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 339: /* unarymath: '-' simpleexpr  */
#line 1059 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new UnaryOpNode(LC::c_negate, (yyvsp[0].node)); }
#line 5257 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 344: /* expr: expr '+' expr  */
#line 1069 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_add, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5263 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 345: /* expr: expr '-' expr  */
#line 1070 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_sub, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5269 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 346: /* expr: expr '*' expr  */
#line 1071 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_mul, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5275 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 347: /* expr: expr '/' expr  */
#line 1072 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_div, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5281 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 348: /* expr: expr tMOD expr  */
#line 1073 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_mod, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5287 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 349: /* expr: expr '>' expr  */
#line 1074 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_gt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5293 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 350: /* expr: expr '<' expr  */
#line 1075 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_lt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5299 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 351: /* expr: expr tEQ expr  */
#line 1076 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_eq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5305 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 352: /* expr: expr tNEQ expr  */
#line 1077 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_neq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5311 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 353: /* expr: expr tGE expr  */
#line 1078 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_ge, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5317 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 354: /* expr: expr tLE expr  */
#line 1079 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_le, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5323 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 355: /* expr: expr tAND expr  */
#line 1080 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_and, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5329 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 356: /* expr: expr tOR expr  */
#line 1081 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_or, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5335 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 357: /* expr: expr '&' expr  */
#line 1082 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_ampersand, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5341 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 358: /* expr: expr tCONCAT expr  */
#line 1083 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_concat, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5347 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 359: /* expr: expr tCONTAINS expr  */
#line 1084 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_contains, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5353 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 360: /* expr: expr tSTARTS expr  */
#line 1085 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_starts, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5359 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 363: /* expr_nounarymath: expr_nounarymath '+' expr  */
#line 1094 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_add, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5365 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 364: /* expr_nounarymath: expr_nounarymath '-' expr  */
#line 1095 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_sub, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5371 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 365: /* expr_nounarymath: expr_nounarymath '*' expr  */
#line 1096 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mul, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5377 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 366: /* expr_nounarymath: expr_nounarymath '/' expr  */
#line 1097 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_div, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5383 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 367: /* expr_nounarymath: expr_nounarymath tMOD expr  */
#line 1098 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mod, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5389 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 368: /* expr_nounarymath: expr_nounarymath '>' expr  */
#line 1099 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_gt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5395 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 369: /* expr_nounarymath: expr_nounarymath '<' expr  */
#line 1100 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_lt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5401 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 370: /* expr_nounarymath: expr_nounarymath tEQ expr  */
#line 1101 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_eq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5407 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 371: /* expr_nounarymath: expr_nounarymath tNEQ expr  */
#line 1102 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_neq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5413 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 372: /* expr_nounarymath: expr_nounarymath tGE expr  */
#line 1103 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ge, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5419 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 373: /* expr_nounarymath: expr_nounarymath tLE expr  */
#line 1104 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_le, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5425 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 374: /* expr_nounarymath: expr_nounarymath tAND expr  */
#line 1105 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_and, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5431 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 375: /* expr_nounarymath: expr_nounarymath tOR expr  */
#line 1106 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_or, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5437 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 376: /* expr_nounarymath: expr_nounarymath '&' expr  */
#line 1107 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ampersand, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5443 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 377: /* expr_nounarymath: expr_nounarymath tCONCAT expr  */
#line 1108 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_concat, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5449 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 378: /* expr_nounarymath: expr_nounarymath tCONTAINS expr  */
#line 1109 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_contains, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5455 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 379: /* expr_nounarymath: expr_nounarymath tSTARTS expr  */
#line 1110 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_starts, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5461 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 382: /* expr_noeq: expr_noeq '+' expr_noeq  */
#line 1115 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_add, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5467 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 383: /* expr_noeq: expr_noeq '-' expr_noeq  */
#line 1116 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_sub, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5473 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 384: /* expr_noeq: expr_noeq '*' expr_noeq  */
#line 1117 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mul, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5479 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 385: /* expr_noeq: expr_noeq '/' expr_noeq  */
#line 1118 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_div, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5485 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 386: /* expr_noeq: expr_noeq tMOD expr_noeq  */
#line 1119 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mod, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5491 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 387: /* expr_noeq: expr_noeq '>' expr_noeq  */
#line 1120 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_gt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5497 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 388: /* expr_noeq: expr_noeq '<' expr_noeq  */
#line 1121 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_lt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5503 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 389: /* expr_noeq: expr_noeq tNEQ expr_noeq  */
#line 1122 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_neq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5509 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 390: /* expr_noeq: expr_noeq tGE expr_noeq  */
#line 1123 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ge, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5515 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 391: /* expr_noeq: expr_noeq tLE expr_noeq  */
#line 1124 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_le, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5521 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 392: /* expr_noeq: expr_noeq tAND expr_noeq  */
#line 1125 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_and, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5527 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 393: /* expr_noeq: expr_noeq tOR expr_noeq  */
#line 1126 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_or, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5533 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 394: /* expr_noeq: expr_noeq '&' expr_noeq  */
#line 1127 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ampersand, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5539 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 395: /* expr_noeq: expr_noeq tCONCAT expr_noeq  */
#line 1128 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_concat, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5545 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 396: /* expr_noeq: expr_noeq tCONTAINS expr_noeq  */
#line 1129 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_contains, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5551 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 397: /* expr_noeq: expr_noeq tSTARTS expr_noeq  */
#line 1130 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_starts, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5557 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 398: /* sprite: tSPRITE expr tINTERSECTS simpleexpr  */
#line 1133 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new IntersectsNode((yyvsp[-2].node), (yyvsp[0].node)); }
#line 5563 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 399: /* sprite: tSPRITE expr tWITHIN simpleexpr  */
#line 1134 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new WithinNode((yyvsp[-2].node), (yyvsp[0].node)); }
#line 5569 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 400: /* exprlist: %empty  */
#line 1137 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.nodelist) = new NodeList; }
#line 5575 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 402: /* nonemptyexprlist: expr  */
#line 1141 "engines/director/lingo/lingo-gr.y"
                                                        {
		NodeList *list = new NodeList;
		list->push_back((yyvsp[0].node));
		(yyval.nodelist) = list; }
#line 5584 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 403: /* nonemptyexprlist: nonemptyexprlist ',' expr  */
#line 1145 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5592 "engines/director/lingo/lingo-gr.cpp"
    break;


#line 5596 "engines/director/lingo/lingo-gr.cpp"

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

#line 1150 "engines/director/lingo/lingo-gr.y"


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
