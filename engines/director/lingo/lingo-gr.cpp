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
  YYSYMBOL_tXTRA = 16,                     /* tXTRA  */
  YYSYMBOL_tDELETE = 17,                   /* tDELETE  */
  YYSYMBOL_tDOWN = 18,                     /* tDOWN  */
  YYSYMBOL_tELSE = 19,                     /* tELSE  */
  YYSYMBOL_tEXIT = 20,                     /* tEXIT  */
  YYSYMBOL_tFRAME = 21,                    /* tFRAME  */
  YYSYMBOL_tGLOBAL = 22,                   /* tGLOBAL  */
  YYSYMBOL_tGO = 23,                       /* tGO  */
  YYSYMBOL_tHILITE = 24,                   /* tHILITE  */
  YYSYMBOL_tIF = 25,                       /* tIF  */
  YYSYMBOL_tIN = 26,                       /* tIN  */
  YYSYMBOL_tINTO = 27,                     /* tINTO  */
  YYSYMBOL_tMACRO = 28,                    /* tMACRO  */
  YYSYMBOL_tRETURN = 29,                   /* tRETURN  */
  YYSYMBOL_tMOVIE = 30,                    /* tMOVIE  */
  YYSYMBOL_tNEXT = 31,                     /* tNEXT  */
  YYSYMBOL_tOF = 32,                       /* tOF  */
  YYSYMBOL_tPREVIOUS = 33,                 /* tPREVIOUS  */
  YYSYMBOL_tPUT = 34,                      /* tPUT  */
  YYSYMBOL_tREPEAT = 35,                   /* tREPEAT  */
  YYSYMBOL_tSET = 36,                      /* tSET  */
  YYSYMBOL_tTHEN = 37,                     /* tTHEN  */
  YYSYMBOL_tTO = 38,                       /* tTO  */
  YYSYMBOL_tWHEN = 39,                     /* tWHEN  */
  YYSYMBOL_tWITH = 40,                     /* tWITH  */
  YYSYMBOL_tWHILE = 41,                    /* tWHILE  */
  YYSYMBOL_tFACTORY = 42,                  /* tFACTORY  */
  YYSYMBOL_tOPEN = 43,                     /* tOPEN  */
  YYSYMBOL_tPLAY = 44,                     /* tPLAY  */
  YYSYMBOL_tINSTANCE = 45,                 /* tINSTANCE  */
  YYSYMBOL_tGE = 46,                       /* tGE  */
  YYSYMBOL_tLE = 47,                       /* tLE  */
  YYSYMBOL_tEQ = 48,                       /* tEQ  */
  YYSYMBOL_tNEQ = 49,                      /* tNEQ  */
  YYSYMBOL_tAND = 50,                      /* tAND  */
  YYSYMBOL_tOR = 51,                       /* tOR  */
  YYSYMBOL_tNOT = 52,                      /* tNOT  */
  YYSYMBOL_tMOD = 53,                      /* tMOD  */
  YYSYMBOL_tAFTER = 54,                    /* tAFTER  */
  YYSYMBOL_tBEFORE = 55,                   /* tBEFORE  */
  YYSYMBOL_tCONCAT = 56,                   /* tCONCAT  */
  YYSYMBOL_tCONTAINS = 57,                 /* tCONTAINS  */
  YYSYMBOL_tSTARTS = 58,                   /* tSTARTS  */
  YYSYMBOL_tCHAR = 59,                     /* tCHAR  */
  YYSYMBOL_tCHARS = 60,                    /* tCHARS  */
  YYSYMBOL_tITEM = 61,                     /* tITEM  */
  YYSYMBOL_tITEMS = 62,                    /* tITEMS  */
  YYSYMBOL_tLINE = 63,                     /* tLINE  */
  YYSYMBOL_tLINES = 64,                    /* tLINES  */
  YYSYMBOL_tWORD = 65,                     /* tWORD  */
  YYSYMBOL_tWORDS = 66,                    /* tWORDS  */
  YYSYMBOL_tABBREVIATED = 67,              /* tABBREVIATED  */
  YYSYMBOL_tABBREV = 68,                   /* tABBREV  */
  YYSYMBOL_tABBR = 69,                     /* tABBR  */
  YYSYMBOL_tLONG = 70,                     /* tLONG  */
  YYSYMBOL_tSHORT = 71,                    /* tSHORT  */
  YYSYMBOL_tDATE = 72,                     /* tDATE  */
  YYSYMBOL_tLAST = 73,                     /* tLAST  */
  YYSYMBOL_tMENU = 74,                     /* tMENU  */
  YYSYMBOL_tMENUS = 75,                    /* tMENUS  */
  YYSYMBOL_tMENUITEM = 76,                 /* tMENUITEM  */
  YYSYMBOL_tMENUITEMS = 77,                /* tMENUITEMS  */
  YYSYMBOL_tNUMBER = 78,                   /* tNUMBER  */
  YYSYMBOL_tTHE = 79,                      /* tTHE  */
  YYSYMBOL_tTIME = 80,                     /* tTIME  */
  YYSYMBOL_tXTRAS = 81,                    /* tXTRAS  */
  YYSYMBOL_tCASTLIBS = 82,                 /* tCASTLIBS  */
  YYSYMBOL_tMEMBERS = 83,                  /* tMEMBERS  */
  YYSYMBOL_tSOUND = 84,                    /* tSOUND  */
  YYSYMBOL_tSPRITE = 85,                   /* tSPRITE  */
  YYSYMBOL_tINTERSECTS = 86,               /* tINTERSECTS  */
  YYSYMBOL_tWITHIN = 87,                   /* tWITHIN  */
  YYSYMBOL_tTELL = 88,                     /* tTELL  */
  YYSYMBOL_tPROPERTY = 89,                 /* tPROPERTY  */
  YYSYMBOL_tON = 90,                       /* tON  */
  YYSYMBOL_tMETHOD = 91,                   /* tMETHOD  */
  YYSYMBOL_tENDIF = 92,                    /* tENDIF  */
  YYSYMBOL_tENDREPEAT = 93,                /* tENDREPEAT  */
  YYSYMBOL_tENDTELL = 94,                  /* tENDTELL  */
  YYSYMBOL_tASSERTERROR = 95,              /* tASSERTERROR  */
  YYSYMBOL_tDOT = 96,                      /* tDOT  */
  YYSYMBOL_tINDEX = 97,                    /* tINDEX  */
  YYSYMBOL_tREFPAREN = 98,                 /* tREFPAREN  */
  YYSYMBOL_tRANGE = 99,                    /* tRANGE  */
  YYSYMBOL_tCMDTHE = 100,                  /* tCMDTHE  */
  YYSYMBOL_tCASE = 101,                    /* tCASE  */
  YYSYMBOL_tCASEOF = 102,                  /* tCASEOF  */
  YYSYMBOL_tCASELABEL = 103,               /* tCASELABEL  */
  YYSYMBOL_tOTHERWISE = 104,               /* tOTHERWISE  */
  YYSYMBOL_tENDCASE = 105,                 /* tENDCASE  */
  YYSYMBOL_106_ = 106,                     /* '<'  */
  YYSYMBOL_107_ = 107,                     /* '>'  */
  YYSYMBOL_108_ = 108,                     /* '&'  */
  YYSYMBOL_109_ = 109,                     /* '+'  */
  YYSYMBOL_110_ = 110,                     /* '-'  */
  YYSYMBOL_111_ = 111,                     /* '*'  */
  YYSYMBOL_112_ = 112,                     /* '/'  */
  YYSYMBOL_113_n_ = 113,                   /* '\n'  */
  YYSYMBOL_114_ = 114,                     /* ','  */
  YYSYMBOL_115_ = 115,                     /* '('  */
  YYSYMBOL_116_ = 116,                     /* ')'  */
  YYSYMBOL_117_ = 117,                     /* ':'  */
  YYSYMBOL_118_ = 118,                     /* ']'  */
  YYSYMBOL_119_ = 119,                     /* '['  */
  YYSYMBOL_YYACCEPT = 120,                 /* $accept  */
  YYSYMBOL_script = 121,                   /* script  */
  YYSYMBOL_scriptpartlist = 122,           /* scriptpartlist  */
  YYSYMBOL_scriptpart = 123,               /* scriptpart  */
  YYSYMBOL_macro = 124,                    /* macro  */
  YYSYMBOL_factory = 125,                  /* factory  */
  YYSYMBOL_method = 126,                   /* method  */
  YYSYMBOL_methodlist = 127,               /* methodlist  */
  YYSYMBOL_nonemptymethodlist = 128,       /* nonemptymethodlist  */
  YYSYMBOL_methodlistline = 129,           /* methodlistline  */
  YYSYMBOL_handler = 130,                  /* handler  */
  YYSYMBOL_endargdef = 131,                /* endargdef  */
  YYSYMBOL_CMDID = 132,                    /* CMDID  */
  YYSYMBOL_ID = 133,                       /* ID  */
  YYSYMBOL_idlist = 134,                   /* idlist  */
  YYSYMBOL_nonemptyidlist = 135,           /* nonemptyidlist  */
  YYSYMBOL_stmt = 136,                     /* stmt  */
  YYSYMBOL_stmt_insideif = 137,            /* stmt_insideif  */
  YYSYMBOL_stmtoneliner = 138,             /* stmtoneliner  */
  YYSYMBOL_proc = 139,                     /* proc  */
  YYSYMBOL_cmdargs = 140,                  /* cmdargs  */
  YYSYMBOL_trailingcomma = 141,            /* trailingcomma  */
  YYSYMBOL_frameargs = 142,                /* frameargs  */
  YYSYMBOL_asgn = 143,                     /* asgn  */
  YYSYMBOL_to = 144,                       /* to  */
  YYSYMBOL_definevars = 145,               /* definevars  */
  YYSYMBOL_ifstmt = 146,                   /* ifstmt  */
  YYSYMBOL_ifelsestmt = 147,               /* ifelsestmt  */
  YYSYMBOL_endif = 148,                    /* endif  */
  YYSYMBOL_case = 149,                     /* case  */
  YYSYMBOL_caselist = 150,                 /* caselist  */
  YYSYMBOL_otherwise = 151,                /* otherwise  */
  YYSYMBOL_loop = 152,                     /* loop  */
  YYSYMBOL_tell = 153,                     /* tell  */
  YYSYMBOL_when = 154,                     /* when  */
  YYSYMBOL_stmtlist = 155,                 /* stmtlist  */
  YYSYMBOL_nonemptystmtlist = 156,         /* nonemptystmtlist  */
  YYSYMBOL_stmtlistline = 157,             /* stmtlistline  */
  YYSYMBOL_stmtlist_insideif = 158,        /* stmtlist_insideif  */
  YYSYMBOL_nonemptystmtlist_insideif = 159, /* nonemptystmtlist_insideif  */
  YYSYMBOL_stmtlistline_insideif = 160,    /* stmtlistline_insideif  */
  YYSYMBOL_simpleexpr_nounarymath = 161,   /* simpleexpr_nounarymath  */
  YYSYMBOL_primary = 162,                  /* primary  */
  YYSYMBOL_dotbase = 163,                  /* dotbase  */
  YYSYMBOL_dotted = 164,                   /* dotted  */
  YYSYMBOL_dotargs = 165,                  /* dotargs  */
  YYSYMBOL_cmdbase = 166,                  /* cmdbase  */
  YYSYMBOL_cmddotted = 167,                /* cmddotted  */
  YYSYMBOL_var = 168,                      /* var  */
  YYSYMBOL_varorchunk = 169,               /* varorchunk  */
  YYSYMBOL_varorthe = 170,                 /* varorthe  */
  YYSYMBOL_chunk = 171,                    /* chunk  */
  YYSYMBOL_chunktype = 172,                /* chunktype  */
  YYSYMBOL_object = 173,                   /* object  */
  YYSYMBOL_wordargs = 174,                 /* wordargs  */
  YYSYMBOL_refargs = 175,                  /* refargs  */
  YYSYMBOL_parenargs = 176,                /* parenargs  */
  YYSYMBOL_the = 177,                      /* the  */
  YYSYMBOL_theobj = 178,                   /* theobj  */
  YYSYMBOL_menu = 179,                     /* menu  */
  YYSYMBOL_thedatetime = 180,              /* thedatetime  */
  YYSYMBOL_thenumberof = 181,              /* thenumberof  */
  YYSYMBOL_inof = 182,                     /* inof  */
  YYSYMBOL_writablethe = 183,              /* writablethe  */
  YYSYMBOL_writabletheobj = 184,           /* writabletheobj  */
  YYSYMBOL_list = 185,                     /* list  */
  YYSYMBOL_proplist = 186,                 /* proplist  */
  YYSYMBOL_proppair = 187,                 /* proppair  */
  YYSYMBOL_unarymath = 188,                /* unarymath  */
  YYSYMBOL_simpleexpr = 189,               /* simpleexpr  */
  YYSYMBOL_expr = 190,                     /* expr  */
  YYSYMBOL_expr_nounarymath = 191,         /* expr_nounarymath  */
  YYSYMBOL_expr_noeq = 192,                /* expr_noeq  */
  YYSYMBOL_sprite = 193,                   /* sprite  */
  YYSYMBOL_exprlist = 194,                 /* exprlist  */
  YYSYMBOL_nonemptyexprlist = 195          /* nonemptyexprlist  */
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
#define YYFINAL  206
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   6091

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  120
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  76
/* YYNRULES -- Number of rules.  */
#define YYNRULES  420
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  819

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   360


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
     113,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   108,     2,
     115,   116,   111,   109,   114,   110,     2,   112,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   117,     2,
     106,     2,   107,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   119,     2,   118,     2,     2,     2,     2,     2,     2,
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
      95,    96,    97,    98,    99,   100,   101,   102,   103,   104,
     105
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
     509,   512,   513,   514,   515,   516,   517,   518,   519,   520,
     521,   522,   523,   524,   525,   526,   527,   528,   529,   530,
     531,   534,   535,   536,   539,   543,   553,   554,   557,   558,
     559,   560,   561,   562,   563,   566,   567,   568,   571,   572,
     573,   574,   575,   576,   577,   578,   579,   580,   581,   582,
     583,   584,   585,   590,   591,   592,   593,   594,   595,   596,
     597,   604,   605,   612,   613,   614,   615,   616,   617,   618,
     619,   622,   625,   630,   634,   640,   645,   648,   653,   657,
     663,   670,   670,   676,   681,   687,   693,   699,   707,   708,
     709,   710,   711,   712,   713,   714,   715,   723,   724,   725,
     726,   727,   728,   729,   732,   732,   734,   735,   736,   737,
     738,   739,   742,   746,   748,   752,   758,   762,   766,   770,
     777,   781,   783,   784,   785,   791,   792,   793,   796,   798,
     800,   802,   804,   806,   808,   810,   814,   818,   820,   824,
     826,   827,   831,   837,   844,   845,   848,   849,   853,   859,
     866,   867,   872,   873,   874,   875,   876,   877,   882,   883,
     884,   885,   886,   887,   888,   894,   899,   900,   901,   902,
     903,   906,   907,   913,   914,   915,   916,   919,   920,   924,
     925,   926,   927,   928,   931,   932,   933,   934,   937,   939,
     940,   943,   944,   947,   952,   953,   958,   959,   964,   965,
     966,   968,   970,   972,   974,   976,   978,   980,   982,   985,
     986,   987,   988,   991,   992,   993,   998,  1002,  1005,  1010,
    1013,  1016,  1021,  1027,  1028,  1029,  1030,  1033,  1034,  1035,
    1036,  1037,  1040,  1042,  1043,  1044,  1045,  1046,  1047,  1048,
    1049,  1050,  1051,  1055,  1056,  1057,  1058,  1059,  1060,  1061,
    1062,  1063,  1064,  1067,  1067,  1069,  1070,  1073,  1074,  1075,
    1076,  1077,  1078,  1081,  1082,  1083,  1089,  1093,  1096,  1101,
    1102,  1103,  1104,  1105,  1108,  1109,  1112,  1113,  1117,  1118,
    1119,  1120,  1121,  1122,  1123,  1124,  1125,  1126,  1127,  1128,
    1129,  1130,  1131,  1132,  1133,  1134,  1135,  1142,  1143,  1144,
    1145,  1146,  1147,  1148,  1149,  1150,  1151,  1152,  1153,  1154,
    1155,  1156,  1157,  1158,  1159,  1160,  1163,  1164,  1165,  1166,
    1167,  1168,  1169,  1170,  1171,  1172,  1173,  1174,  1175,  1176,
    1177,  1178,  1179,  1180,  1183,  1184,  1186,  1189,  1190,  1193,
    1197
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
  "tSCRIPT", "tWINDOW", "tMEMBER", "tCASTLIB", "tXTRA", "tDELETE", "tDOWN",
  "tELSE", "tEXIT", "tFRAME", "tGLOBAL", "tGO", "tHILITE", "tIF", "tIN",
  "tINTO", "tMACRO", "tRETURN", "tMOVIE", "tNEXT", "tOF", "tPREVIOUS",
  "tPUT", "tREPEAT", "tSET", "tTHEN", "tTO", "tWHEN", "tWITH", "tWHILE",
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
  "varorthe", "chunk", "chunktype", "object", "wordargs", "refargs",
  "parenargs", "the", "theobj", "menu", "thedatetime", "thenumberof",
  "inof", "writablethe", "writabletheobj", "list", "proplist", "proppair",
  "unarymath", "simpleexpr", "expr", "expr_nounarymath", "expr_noeq",
  "sprite", "exprlist", "nonemptyexprlist", YY_NULLPTR
  };
  return yy_sname[yysymbol];
}
#endif

#define YYPACT_NINF (-650)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-359)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    4321,  -650,  4973,  -650,  -650,  -650,  -650,  -650,  -650,  -650,
    3775,  -650,     5,  -650,  4973,  2731,  3775,  2847,  -650,  -650,
    4973,   875,  -650,    21,  -650,  -650,  2963,    87,  3891,  -650,
     -50,  -650,  -650,  4973,  2963,  2731,  4973,  -650,  -650,  -650,
    -650,  -650,  -650,  -650,  -650,  -650,  -650,  -650,  -650,  -650,
    -650,  -650,  -650,  -650,  -650,  -650,  -650,  -650,  -650,  -650,
    -650,  -650,  -650,  -650,  2847,  4973,  4973,   -41,  4851,  4973,
    2847,  -650,  2847,    95,  4321,  -650,  -650,  -650,  -650,  1571,
    -650,  -650,  -650,  -650,  -650,  -650,  -650,  -650,  -650,  -650,
    -650,  -650,    69,   -40,  -650,  -650,  -650,  -650,  -650,  -650,
    -650,  -650,  -650,  -650,  -650,  -650,  -650,  -650,  -650,  -650,
    -650,  -650,  -650,  -650,  -650,  -650,  -650,  -650,    68,  -650,
    -650,  -650,  -650,  -650,  -650,  3543,  3079,  3543,  3543,  2847,
    2847,  2847,  2847,  5060,  2847,  1803,   -14,  -650,   174,   -23,
    -650,    17,  -650,   -11,    18,  -650,  -650,    41,    37,  3543,
    3543,  3543,  2847,  2847,  3195,  5147,  2847,  3195,  3195,  1919,
      45,    47,  -650,   200,   211,  -650,  -650,  -650,  -650,  -650,
    -650,  -650,   991,  -650,     3,    48,  5356,  4973,    82,  -650,
     496,    49,    50,  1107,  4973,  2847,  4973,   102,   164,   102,
    -650,  -650,    51,    54,  1223,    56,    57,    60,   609,    63,
    4973,  -650,  -650,    11,  5912,  5568,  -650,  -650,  2847,  2035,
      64,  1339,   165,  2847,  2847,  -650,  -650,  4973,  2151,   148,
    -650,  -650,  -650,  -650,   178,   185,  -650,  -650,  -650,   344,
    4062,  5207,  5229,   194,  -650,  5581,   103,   110,   112,   119,
     138,    90,   181,  -650,  5939,   140,    83,  2035,  2267,   295,
    2847,  -650,   192,  -650,  -650,   196,  -650,   198,  -650,  4973,
    -650,  -650,  -650,  1455,  5939,  -650,    43,    67,   154,   166,
     171,   281,   290,  5870,  5897,  -650,  -650,  -650,  3659,  5497,
     212,  -650,   220,  -650,   294,  2847,  2847,  2847,  2847,  2847,
    2847,  2847,  2847,  2847,  2847,  2847,  2847,  2847,  2847,  2847,
    2847,  2847,  2847,  -650,  -650,  5607,  -650,  -650,   227,  -650,
    4001,    70,  -650,   230,  -650,   238,  -650,   240,  -650,  3775,
    3775,  3775,    61,  3715,   187,  -650,  -650,  2847,  2847,   241,
      22,   242,  -650,  2847,   244,  -650,   246,  -650,   250,  -650,
     252,  4851,  4427,   253,  -650,    76,  2383,  2847,   254,  -650,
    5689,  -650,  -650,   259,   255,  -650,   283,  5377,  5721,  -650,
    -650,  5536,   368,   369,   370,  3195,  2847,  3195,  2847,  3195,
    2847,  3195,  2847,  -650,  -650,  -650,  -650,   100,  -650,  2847,
    2847,  2847,  2847,  -650,  2847,  3311,  -650,  -650,  2847,  -650,
    -650,  3659,   259,   289,  5424,  -650,  -650,  -650,  -650,   358,
    5979,  -650,  -650,  -650,  -650,  -650,  -650,  -650,  -650,  -650,
    -650,  1687,  3427,  3195,  3195,  5652,  2499,  -650,  -650,  2847,
     -12,   -12,   -12,   -12,  4261,  4261,  -650,    -6,   -12,   -12,
     -12,   -12,    -6,   121,   121,  -650,  -650,   259,  2847,  2847,
    2847,  2847,  2847,  2847,  2847,  2847,  2847,  2847,  2847,  2847,
    2847,  2847,  2847,  2847,  2847,  2847,  -650,  -650,   286,  4745,
     377,   291,  4427,  -650,  -650,  -650,   292,    77,    78,  -650,
     293,    79,   297,    80,  2847,  2847,   298,  4427,  2383,  5757,
    3831,    22,  4973,  4973,  -650,  -650,  -650,    22,  -650,  -650,
    5789,  -650,  -650,  -650,  4427,  -650,  -650,  -650,   309,  4427,
    -650,  -650,   299,  4427,  2847,  2847,  -650,  2847,  2847,   359,
    -650,  5802,  -650,  -650,  2847,   300,  -650,  2035,  2847,  -650,
    -650,  2615,  3195,  3195,  3195,  -650,  3941,  -650,  5242,  -650,
    5274,  -650,  5310,  -650,  -650,  3195,  5939,  5939,  5939,  5939,
    5939,  -650,  5939,  5939,  5676,   302,  2035,  2847,  -650,  2847,
     100,   100,   100,   100,  3195,  -650,  3195,   100,  -650,  -650,
     376,  3195,  3195,  -650,  -650,  -650,  -650,  -650,  -650,  2847,
     303,  -650,   259,  5939,  -650,   -12,   -12,   -12,   -12,  4261,
    4261,  -650,    -6,   -12,   -12,   -12,   -12,    -6,   121,   121,
    -650,  -650,   259,  4745,  -650,  -650,    -9,  4745,  -650,  4533,
    4427,  -650,  -650,   301,  -650,  -650,   307,  -650,  -650,   308,
    -650,  4075,  4914,  4427,   320,  -650,  -650,   310,  -650,  -650,
     202,  4973,  -650,  -650,   321,   311,  -650,  4427,   413,  -650,
     723,  -650,  5341,   723,   723,  2847,  -650,     4,  -650,  -650,
    5450,  -650,   259,  -650,  -650,  -650,  3195,  3195,  3195,  3195,
    -650,  2847,   331,  -650,  -650,  5463,  5939,  3195,  3195,  3195,
    3195,  -650,   393,   352,  3195,  -650,  -650,   259,  -650,   341,
    -650,   335,  4639,   345,  -650,  -650,  4745,  -650,  -650,  -650,
    -650,  -650,   347,  4427,   423,  2847,   373,   350,  -650,  -650,
      81,   354,  -650,   459,  4973,  2847,  2847,  2847,  2847,  2847,
    2847,  2847,  2847,  2847,  2847,  2847,  2847,  2847,  2847,  2847,
    2847,   395,  5825,  2847,  4211,  -650,   365,  -650,   355,  -650,
    -650,  -650,  -650,   259,  -650,  -650,  -650,  -650,  -650,  -650,
     398,  3195,  -650,  -650,   357,  -650,  -650,  4745,  -650,  -650,
     335,  4427,   381,  2847,  4090,   363,  -650,   366,  4427,  -650,
    4973,   206,   153,   153,   153,   762,   762,  -650,   104,   153,
     153,   153,   153,   104,   133,   133,  -650,  -650,  2847,  -650,
     -85,  4427,  -650,   367,  -650,   362,  3195,  -650,   335,  -650,
     388,   372,  4103,   374,  4427,  -650,  4427,  -650,   225,  -650,
     723,  4427,  -650,  -650,  -650,  -650,  -650,   375,  -650,   378,
    4427,  4427,   396,  -650,  -650,  -650,  -650,  4427,   397,   400,
     382,   403,   385,   387,  -650,   389,  -650,  -650,  -650
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,    31,    28,    37,    44,    66,    75,    56,    38,    76,
      42,    43,     0,    45,   101,   151,    46,     0,    47,    49,
       0,     0,    60,    61,    63,    64,   151,    65,     0,    73,
       0,    77,    74,     0,   151,   151,   101,    35,    36,    39,
      40,    50,    51,    53,    54,    79,    80,    32,    33,    34,
      55,    68,    41,    52,    57,    58,    59,    62,    71,    72,
      69,    70,    48,    78,     0,   101,     0,     0,    67,     0,
       0,     5,     0,     0,     2,     3,     6,     7,     8,   151,
       9,   106,   108,   115,   116,   117,   109,   110,   111,   112,
     113,   114,     0,   263,    83,    42,    82,    84,    86,    87,
      46,    88,    90,    97,    61,    96,    65,    98,   100,    85,
      93,    94,    89,    99,    95,    92,    91,    67,     0,    81,
      29,   238,   239,   241,   240,    37,    44,    56,    38,    39,
      50,    53,    79,    71,     0,   417,   268,   251,     0,   252,
     249,     0,   250,     0,     0,   137,   104,     0,   102,    66,
      75,    76,    45,    60,     0,    71,    70,     0,     0,     0,
       0,     0,   356,   232,   233,   235,   236,   237,   305,   306,
     357,   358,   161,   359,   252,     0,     0,   101,     0,   139,
       0,     0,     0,   161,     0,     0,    71,   252,   249,     0,
     272,   219,     0,     0,   161,     0,     0,     0,     0,     0,
     101,   107,   147,   261,     0,     0,     1,     4,     0,     0,
       0,   161,     0,     0,     0,   148,    10,     0,     0,   296,
     276,   297,   274,   299,   298,   296,   278,   296,   279,     0,
       0,     0,     0,    52,   248,     0,   238,   239,   241,   240,
       0,   268,     0,   346,   419,     0,   418,     0,     0,     0,
       0,   149,     0,   143,   138,     0,   135,     0,   186,   103,
     293,   294,   295,   163,   164,   234,    32,    33,    34,    55,
      68,    62,   248,   416,     0,   354,   355,   156,   249,     0,
       0,   122,     0,   124,    63,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   162,   152,   377,   161,   378,   150,     0,   145,
       0,     0,   140,     0,   141,     0,   133,     0,   120,    49,
      35,    36,     0,     0,   248,   184,   185,     0,     0,     0,
      17,     0,   130,    77,     0,   126,     0,   128,     0,   190,
       0,     0,   220,     0,   188,     0,     0,     0,     0,   262,
       0,   257,   260,   161,     0,   118,   264,     0,     0,    30,
     300,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   289,   291,   292,   290,     0,   247,     0,
       0,     0,     0,   344,     0,     0,   345,   343,     0,   246,
     242,   249,   161,   253,     0,   144,   136,   187,   105,    63,
     167,   313,   314,   315,   316,   317,   318,   319,   320,   321,
     322,     0,     0,     0,     0,   161,     0,   123,   125,     0,
     369,   370,   367,   368,   371,   372,   364,   374,   375,   376,
     366,   365,   373,   360,   361,   362,   363,   161,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   162,   154,   146,     0,   226,
     192,     0,   220,   142,   134,   121,   252,   249,     0,   270,
     252,     0,   252,     0,     0,     0,     0,   220,     0,     0,
       0,    17,    28,     0,    21,    22,    13,    18,    19,   131,
       0,   127,   129,   191,   220,   216,   224,   225,     0,   221,
     222,   189,     0,   220,    57,    58,   342,    69,    70,     0,
     337,     0,   202,   176,   162,     0,   119,     0,     0,   266,
     177,     0,     0,     0,     0,   280,     0,   284,     0,   286,
       0,   282,     0,   333,   334,     0,   352,   353,   351,   349,
     350,   347,   348,   420,   161,     0,     0,     0,   255,     0,
      40,    51,    54,    80,    57,   328,    58,    59,   329,   330,
     331,    69,    70,   304,   308,   307,   303,   414,   415,   162,
       0,   157,   161,   166,   153,   388,   389,   386,   387,   390,
     391,   383,   393,   394,   395,   385,   384,   392,   379,   380,
     381,   382,   161,   226,   230,   231,   199,   227,   228,     0,
     220,    11,   181,     0,   168,   182,     0,   170,   183,     0,
     172,     0,     0,   220,     0,   336,   180,     0,   174,    14,
       0,   101,    20,   132,     0,     0,   223,   220,    26,   396,
     338,   397,     0,   340,   341,     0,   178,   205,   258,   265,
       0,   301,   161,   275,   273,   277,     0,     0,     0,     0,
     288,   162,     0,   243,   254,     0,   165,     0,     0,     0,
       0,   312,     0,     0,     0,   310,   311,   161,   159,     0,
     155,   199,     0,     0,   193,   229,   226,   195,    12,   169,
     171,   173,     0,   220,     0,     0,     0,     0,   175,    23,
       0,     0,   217,    27,    28,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   220,   203,     0,   267,     0,   281,
     285,   287,   283,   161,   244,   256,   323,   325,   326,   324,
       0,     0,   327,   332,     0,   158,   194,   226,   197,   200,
     199,   220,     0,     0,     0,     0,   208,     0,   220,   218,
      28,     0,   406,   407,   405,   408,   409,   402,   411,   412,
     413,   404,   403,   410,   398,   399,   400,   401,     0,   179,
       0,   220,   207,     0,   302,     0,     0,   160,   199,   196,
       0,     0,     0,     0,   220,   209,   220,    15,     0,    24,
     339,   220,   206,   201,   245,   309,   198,     0,   214,     0,
     220,   220,     0,    16,    25,   204,   215,   220,     0,     0,
       0,     0,     0,     0,   210,     0,   212,   211,   213
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -650,  -650,  -650,   412,  -650,  -650,  -650,    20,  -650,    19,
    -650,  -452,     0,     1,   -32,  -650,     2,  -445,   -67,  -650,
      59,  -278,   472,  -650,   323,  -650,  -650,  -650,  -649,  -650,
    -650,  -650,  -650,  -650,  -650,  -266,  -650,    15,  -584,  -650,
     -88,   -39,     7,  -650,    10,  -211,  -650,  -650,    25,   -53,
    -650,    29,  -650,  -650,    72,  -650,   384,  -650,   107,  -147,
    -650,  -650,  -303,  -650,    44,  -650,  -650,   136,  -650,   146,
     -10,  -250,  -128,    58,  -650,  -123
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,    73,    74,    75,    76,    77,   485,   486,   487,   488,
      78,   118,   119,   136,   147,   148,   497,    81,    82,    83,
     160,   303,   161,    84,   327,    85,    86,    87,   674,    88,
     637,   716,    89,    90,    91,   498,   499,   500,   596,   597,
     598,   162,   163,   138,   164,   352,    92,    93,   140,   468,
     189,   165,   377,   166,   220,   222,   221,   167,   563,   564,
     168,   169,   535,   190,   509,   142,   242,   243,   170,   171,
     244,   305,   630,   173,   245,   353
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      79,   202,    80,   120,   197,   172,   143,   176,   214,   671,
     672,   180,   246,   400,   595,   146,   183,   137,   252,   255,
     139,   177,   736,   137,   194,   172,   174,   456,   415,   388,
     620,   482,   791,   199,   192,   137,   389,   146,   187,   141,
     144,   291,   257,   346,   292,   175,   280,   291,   282,   308,
     315,   317,   329,   188,   198,   331,   181,   334,   336,   347,
     204,   338,   205,   191,   343,   354,   146,   200,    79,   211,
     203,   461,   201,   215,    79,   515,    80,   502,  -269,   603,
     606,   609,   747,   673,   247,   182,   219,   474,   225,   227,
     251,   779,   740,   193,   195,   206,   297,   298,   299,   300,
     301,   248,   254,   298,   299,   300,   301,   713,   714,   475,
     227,   227,   227,   483,   545,   401,   307,   715,   145,   229,
     230,   231,   232,   402,   235,   392,   533,   184,   185,   796,
     253,   256,   534,   304,   234,   484,   241,   570,   210,   403,
     325,   544,   263,   264,   304,   311,   274,   404,   595,   279,
     326,   259,   595,   778,   258,   304,   272,   700,   281,   574,
     283,   309,   316,   318,   330,   212,   213,   332,   345,   335,
     337,   356,   304,   339,   291,   323,   344,   355,   146,   437,
     362,   216,   217,   462,   278,   322,   700,   324,   247,   503,
    -269,   604,   607,   610,   748,   312,   601,   388,   350,   226,
     228,   146,  -271,   357,   358,   248,   700,   384,   361,   701,
     363,   614,  -271,   707,   708,   709,   710,   364,   359,   478,
     379,   260,   261,   262,   304,  -335,   405,   380,   624,   381,
     306,   595,   300,   301,   406,  -335,   382,   628,   407,   304,
     394,   306,   751,   409,   709,   710,   408,   657,   658,   659,
     660,   410,   306,   373,   663,   374,   383,   375,   387,   376,
     398,   706,   707,   708,   709,   710,   652,   471,   473,   306,
     249,   250,   224,   391,   495,   420,   421,   422,   423,   424,
     425,   426,   427,   428,   429,   430,   431,   432,   433,   434,
     435,   436,   595,   572,   669,   385,  -251,  -251,   788,   386,
     265,   393,   273,   275,   276,   395,   639,  -252,  -252,   396,
      79,   397,   460,   411,   670,   689,   217,   479,   480,   789,
     217,   306,   412,   490,   419,   417,   137,   137,   137,   466,
     470,   472,   592,   418,   678,   654,   306,   511,   804,   217,
     457,    79,    79,   463,   467,   467,   467,   686,   469,   469,
     469,   464,   304,   465,   481,   489,   526,   491,   528,   492,
     530,   693,   532,   493,   718,   494,   501,   512,   516,   536,
     537,   538,   539,   514,   540,   542,   365,   632,   543,   633,
     634,   517,   366,   522,   523,   524,   241,   546,   549,   734,
     285,   286,   287,   288,   289,   290,   599,   291,   642,   593,
     292,   293,   294,   625,   600,   602,   605,   635,   664,   573,
     608,   613,   627,   687,   679,   691,   638,   742,   653,   668,
     680,   681,   694,   688,   692,   730,   731,   673,   575,   576,
     577,   578,   579,   580,   581,   582,   583,   584,   585,   586,
     587,   588,   589,   590,   591,   775,   667,   724,   772,   306,
     295,   296,   297,   298,   299,   300,   301,   735,   739,    79,
     741,   743,    79,   746,   611,   612,   745,   749,   750,   768,
     773,   774,   776,   777,   781,   780,   785,    79,   794,   786,
     793,   797,   787,   120,   621,   798,   207,   801,   806,   810,
     812,   807,   510,   813,    79,   814,   815,   313,   816,    79,
     817,   619,   818,    79,   543,   792,   622,   196,   640,   675,
     223,   525,   328,   527,   626,   529,   732,   531,   802,   566,
     803,   541,   615,     0,     0,   805,     0,     0,   723,     0,
       0,     0,     0,     0,   808,   809,     0,   655,     0,   656,
       0,   811,   285,   286,   287,   288,   289,   290,     0,   291,
       0,     0,   292,   293,   294,     0,     0,   565,   565,   567,
     568,     0,   631,   631,     0,   631,   631,   752,   753,   754,
     755,   756,   757,   758,   759,   760,   761,   762,   763,   764,
     765,   766,   767,     0,     0,     0,     0,     0,     0,   690,
     770,     0,     0,    79,     0,     0,     0,    79,     0,    79,
      79,   677,   295,   296,   297,   298,   299,   300,   301,   314,
     340,     0,     0,    79,     0,     0,     0,     0,     0,     0,
       0,     0,   146,     0,   510,   712,     0,    79,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     790,     0,     0,     0,     0,     0,     0,   341,     0,     0,
     629,   629,     0,   629,   629,   285,   286,   287,   288,   289,
     290,     0,   291,     0,     0,   292,   293,   294,   643,   644,
     645,     0,    79,     0,   738,   744,    79,     0,     0,     0,
       0,   650,     0,    79,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   120,     0,     0,     0,     0,
     661,     0,   662,     0,     0,     0,     0,   665,   666,     0,
       0,     0,     0,     0,    79,   295,   296,   297,   298,   299,
     300,   301,   342,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   782,     0,     0,     0,    79,     0,     0,
       0,    79,     0,     0,     0,     0,     0,     0,    79,     0,
       0,   120,     0,   631,   631,   631,   631,   631,   631,   631,
     631,   631,   631,   631,   631,   631,   631,   631,   631,   695,
     696,    79,   697,   698,   699,     0,   700,     0,     0,   701,
     702,   703,     0,     0,    79,     0,    79,     0,     0,     0,
       0,    79,   719,   720,   721,   722,     0,     0,     0,     0,
      79,    79,     0,   726,   727,   728,   729,    79,   695,   696,
     733,   697,     0,     0,     0,   700,     0,     0,   701,   702,
     703,     0,     0,     0,     0,     0,   631,     0,     0,   704,
     705,   706,   707,   708,   709,   710,     0,     0,     0,     0,
       0,   629,   629,   629,   629,   629,   629,   629,   629,   629,
     629,   629,   629,   629,   629,   629,   629,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   704,   705,
     706,   707,   708,   709,   710,     0,   178,   661,     0,   121,
     122,     1,   123,   124,    94,   125,   126,   149,   150,   127,
     128,   151,    95,    11,    96,    97,    13,    98,    99,   100,
     101,    18,    19,   102,   103,    22,   104,    24,    25,   105,
     106,   107,   108,    29,   629,    31,    32,   109,   110,   111,
     112,     0,   795,     0,     0,     0,     0,   154,     0,    37,
      38,     0,     0,     0,   129,    40,   130,    42,   131,    44,
     132,    46,    47,    48,    49,    50,    51,    52,    53,    54,
       0,    55,    56,    57,   155,    59,     0,     0,     0,    60,
     156,    62,    63,   113,   114,   115,   116,     0,     0,     0,
     117,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   157,   158,     0,     0,   179,     0,
     134,     0,     0,     0,   135,   121,   122,     1,   123,   124,
      94,   125,   126,   149,   150,   127,   128,   151,    95,    11,
      96,    97,    13,    98,    99,   100,   101,    18,    19,   102,
     103,    22,   104,   284,    25,   105,   106,   107,   108,    29,
       0,    31,    32,   109,   110,   111,   112,   285,   286,   287,
     288,   289,   290,   154,   291,    37,    38,   292,   293,   294,
     129,    40,   130,    42,   131,    44,   132,    46,    47,    48,
      49,    50,    51,    52,    53,    54,     0,    55,    56,    57,
     155,    59,     0,     0,     0,    60,   156,    62,    63,   113,
     114,   115,   116,     0,     0,     0,   117,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   295,   296,   297,
     298,   299,   300,   301,     0,   302,   134,     0,     0,     0,
     135,   121,   122,     1,   123,   124,    94,   125,   126,   149,
     150,   127,   128,   151,    95,    11,    96,    97,    13,    98,
      99,   100,   101,    18,   319,   102,   103,    22,   104,    24,
      25,   105,   106,   107,   108,    29,     0,    31,    32,   109,
     110,   111,   112,   285,   286,   287,   288,   289,   290,   154,
     291,   320,   321,   292,   293,   294,   129,    40,   130,    42,
     131,    44,   132,    46,    47,    48,    49,    50,    51,    52,
      53,    54,     0,    55,    56,    57,   155,    59,     0,     0,
       0,    60,   156,    62,    63,   113,   114,   115,   116,     0,
       0,     0,   117,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   295,   296,   297,   298,   299,   300,   301,
       0,   302,   134,     0,     0,     0,   135,   121,   122,     1,
     123,   124,    94,   125,   126,   149,   150,   127,   128,   151,
      95,    11,    96,    97,    13,    98,    99,   100,   101,    18,
      19,   102,   103,    22,   104,    24,    25,   105,   106,   107,
     108,    29,     0,   333,    32,   109,   110,   111,   112,   285,
     286,   287,   288,   289,   290,   154,   291,    37,    38,   292,
     293,   294,   129,    40,   130,    42,   131,    44,   132,    46,
      47,    48,    49,    50,    51,    52,    53,    54,     0,    55,
      56,    57,   155,    59,     0,     0,     0,    60,   156,    62,
      63,   113,   114,   115,   116,     0,     0,     0,   117,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   295,
     296,   297,   298,   299,   300,   301,     0,   302,   134,     0,
       0,     0,   135,   121,   122,     1,   123,   124,    94,   125,
     126,   149,   150,   127,   128,   151,    95,    11,    96,    97,
      13,    98,    99,   100,   101,    18,    19,   102,   103,    22,
     104,    24,    25,   105,   106,   107,   108,    29,     0,    31,
      32,   109,   110,   111,   112,   285,   286,   287,   288,   289,
     290,   154,   291,    37,    38,   292,   293,   294,   129,    40,
     130,    42,   131,    44,   132,    46,    47,    48,    49,    50,
      51,    52,    53,    54,     0,    55,    56,    57,   155,    59,
       0,     0,     0,    60,   156,    62,    63,   113,   114,   115,
     116,     0,     0,     0,   117,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   295,   296,   297,   298,   299,
     300,   301,     0,   302,   134,     0,     0,     0,   135,   121,
     122,     1,   123,   124,    94,   125,   126,   149,   150,   127,
     128,   151,    95,    11,    96,    97,    13,    98,    99,   100,
     101,    18,    19,   102,   103,    22,   104,   399,    25,   105,
     106,   107,   108,    29,     0,    31,    32,   109,   110,   111,
     112,   285,   286,   287,   288,   289,   290,   154,   291,    37,
      38,   292,   293,   294,   129,    40,   130,    42,   131,    44,
     132,    46,    47,    48,    49,    50,    51,    52,    53,    54,
       0,    55,    56,    57,   155,    59,     0,     0,     0,    60,
     156,    62,    63,   113,   114,   115,   116,     0,     0,     0,
     117,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   295,   296,   297,   298,   299,   300,   301,     0,     0,
     134,     0,     0,     0,   135,   121,   122,     1,   123,   124,
      94,   125,   126,   149,   150,   127,   128,   151,    95,    11,
      96,    97,    13,    98,    99,   100,   101,    18,    19,   102,
     103,    22,   104,    24,    25,   105,   106,   107,   108,    29,
       0,    31,    32,   109,   110,   111,   112,     0,     0,   208,
       0,     0,     0,   154,     0,    37,    38,     0,     0,     0,
     129,    40,   130,    42,   131,    44,   132,    46,    47,    48,
      49,    50,    51,    52,    53,    54,     0,    55,    56,    57,
     155,    59,     0,     0,     0,    60,   156,    62,    63,   113,
     114,   115,   116,     0,     0,     0,   117,  -259,  -259,   209,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     157,   158,     0,     0,     0,     0,   159,     0,     0,     0,
     135,   121,   122,     1,   123,   124,    94,   125,   126,   149,
     150,   127,   128,   151,    95,    11,    96,    97,    13,    98,
      99,   100,   101,    18,    19,   102,   103,    22,   104,    24,
      25,   105,   106,   107,   108,    29,     0,    31,    32,   109,
     110,   111,   112,     0,     0,     0,     0,     0,     0,   154,
       0,    37,    38,     0,     0,     0,   129,   550,   130,   551,
     131,   552,   132,   553,    47,    48,    49,    50,    51,    52,
      53,   554,   555,   556,   557,    57,   155,    59,   558,   559,
     560,   561,   562,    62,    63,   113,   114,   115,   116,     0,
       0,     0,   117,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   157,   158,     0,     0,
       0,     0,   134,     0,     0,     0,   135,   236,   237,     1,
     238,   239,    94,   125,   126,   149,   150,   127,   128,   151,
      95,    11,    96,    97,    13,    98,    99,   100,   101,    18,
      19,   102,   103,    22,   104,    24,    25,   105,   106,   107,
     108,    29,     0,    31,    32,   109,   110,   111,   112,     0,
       0,     0,     0,     0,     0,   154,     0,    37,    38,     0,
       0,     0,   129,    40,   130,    42,   131,    44,   132,    46,
      47,    48,    49,    50,    51,    52,    53,    54,     0,    55,
      56,    57,   155,    59,     0,     0,     0,    60,   156,    62,
      63,   113,   114,   115,   116,     0,     0,     0,   117,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   157,   158,     0,     0,     0,     0,   134,     0,
     240,     0,   135,   121,   122,     1,   123,   124,    94,   125,
     126,   149,   150,   127,   128,   151,    95,    11,    96,    97,
      13,    98,    99,   100,   101,    18,    19,   102,   103,    22,
     104,    24,    25,   105,   106,   107,   108,    29,     0,    31,
      32,   109,   110,   111,   112,     0,     0,     0,     0,     0,
       0,   154,     0,    37,    38,     0,     0,     0,   129,    40,
     130,    42,   131,    44,   132,    46,    47,    48,    49,    50,
      51,    52,    53,    54,     0,    55,    56,    57,   155,    59,
       0,     0,     0,    60,   156,    62,    63,   113,   114,   115,
     116,     0,     0,     0,   117,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   157,   158,
       0,     0,     0,     0,   134,   277,     0,     0,   135,   121,
     122,     1,   123,   124,    94,   125,   126,   149,   150,   127,
     128,   151,    95,    11,    96,    97,    13,    98,    99,   100,
     101,    18,    19,   102,   103,    22,   104,    24,    25,   105,
     106,   107,   108,    29,     0,    31,    32,   109,   110,   111,
     112,     0,     0,     0,     0,     0,     0,   154,     0,    37,
      38,     0,     0,     0,   129,    40,   130,    42,   131,    44,
     132,    46,    47,    48,    49,    50,    51,    52,    53,    54,
       0,    55,    56,    57,   155,    59,     0,     0,     0,    60,
     156,    62,    63,   113,   114,   115,   116,     0,     0,     0,
     117,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   157,   158,     0,     0,     0,     0,
     134,   351,     0,     0,   135,   121,   122,     1,   123,   124,
      94,   125,   126,   149,   150,   127,   128,   151,    95,    11,
      96,    97,    13,    98,    99,   100,   101,    18,    19,   102,
     103,    22,   104,    24,    25,   105,   106,   107,   108,    29,
       0,    31,    32,   109,   110,   111,   112,     0,     0,     0,
       0,     0,     0,   154,     0,    37,    38,     0,     0,     0,
     129,    40,   130,    42,   131,    44,   132,    46,    47,    48,
      49,    50,    51,    52,    53,    54,     0,    55,    56,    57,
     155,    59,     0,     0,     0,    60,   156,    62,    63,   113,
     114,   115,   116,     0,     0,     0,   117,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     157,   158,     0,     0,     0,     0,   134,   360,     0,     0,
     135,   121,   122,     1,   123,   124,    94,   125,   126,   149,
     150,   127,   128,   151,    95,    11,    96,    97,    13,    98,
      99,   100,   101,    18,    19,   102,   103,    22,   104,    24,
      25,   105,   106,   107,   108,    29,     0,    31,    32,   109,
     110,   111,   112,     0,     0,     0,     0,     0,     0,   154,
       0,    37,    38,     0,     0,     0,   129,    40,   130,    42,
     131,    44,   132,    46,    47,    48,    49,    50,    51,    52,
      53,    54,     0,    55,    56,    57,   155,    59,     0,     0,
       0,    60,   156,    62,    63,   113,   114,   115,   116,     0,
       0,     0,   117,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   157,   158,     0,     0,
       0,     0,   134,   390,     0,     0,   135,   121,   122,     1,
     123,   124,    94,   125,   126,   149,   150,   127,   128,   151,
      95,    11,    96,    97,    13,    98,    99,   100,   101,    18,
      19,   102,   103,    22,   104,    24,    25,   105,   106,   107,
     108,    29,     0,    31,    32,   109,   110,   111,   112,     0,
       0,     0,     0,     0,     0,   154,     0,    37,    38,     0,
       0,     0,   129,    40,   130,    42,   131,    44,   132,    46,
      47,    48,    49,    50,    51,    52,    53,   504,     0,   505,
      56,    57,   155,    59,     0,     0,   506,   507,   508,    62,
      63,   113,   114,   115,   116,     0,     0,     0,   117,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   157,   158,     0,     0,     0,     0,   134,     0,
       0,     0,   135,   121,   122,     1,   123,   124,    94,   125,
     126,   149,   150,   127,   128,   151,    95,    11,    96,    97,
      13,    98,    99,   100,   101,    18,    19,   102,   103,    22,
     104,    24,    25,   105,   106,   107,   108,    29,     0,    31,
      32,   109,   110,   111,   112,     0,     0,     0,     0,     0,
       0,   154,     0,    37,    38,     0,     0,     0,   129,    40,
     130,    42,   131,    44,   132,    46,    47,    48,    49,    50,
      51,    52,    53,    54,     0,    55,    56,    57,   155,    59,
       0,     0,     0,    60,   156,    62,    63,   113,   114,   115,
     116,     0,     0,     0,   117,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   157,   158,
       0,     0,     0,     0,   134,   571,     0,     0,   135,   121,
     122,     1,   123,   124,    94,   125,   126,   149,   150,   127,
     128,   151,    95,    11,    96,    97,    13,    98,    99,   100,
     101,    18,    19,   102,   103,    22,   104,    24,    25,   105,
     106,   107,   108,    29,     0,    31,    32,   109,   110,   111,
     112,     0,     0,     0,     0,     0,     0,   154,     0,    37,
      38,     0,     0,     0,   129,    40,   130,    42,   131,    44,
     132,    46,    47,    48,    49,    50,    51,    52,    53,    54,
       0,    55,    56,    57,   155,    59,     0,     0,     0,    60,
     156,    62,    63,   113,   114,   115,   116,     0,     0,     0,
     117,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   157,   158,     0,     0,     0,     0,
     134,   641,     0,     0,   135,   121,   122,     1,   123,   124,
      94,   125,   126,   149,   150,   127,   128,   151,    95,    11,
      96,    97,   152,    98,    99,   100,   101,    18,    19,   102,
     103,   153,   104,    24,    25,   105,   106,   107,   108,    29,
       0,    31,    32,   109,   110,   111,   112,     0,     0,     0,
       0,     0,     0,   154,     0,    37,    38,     0,     0,     0,
     129,    40,   130,    42,   131,    44,   132,    46,    47,    48,
      49,    50,    51,    52,    53,    54,     0,    55,    56,    57,
     155,    59,     0,     0,     0,    60,   156,    62,    63,   113,
     114,   115,   116,     0,     0,     0,   117,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     157,   158,     0,     0,     0,     0,   159,     0,     0,     0,
     135,   121,   122,     1,   123,   124,    94,   125,   126,   149,
     150,   127,   128,   151,    95,    11,    96,    97,    13,    98,
      99,   100,   101,    18,    19,   102,   103,    22,   104,    24,
      25,   105,   106,   107,   108,    29,     0,    31,    32,   109,
     110,   111,   112,     0,     0,     0,     0,     0,     0,   154,
       0,    37,    38,     0,     0,     0,   129,    40,   130,    42,
     131,    44,   132,    46,    47,    48,    49,    50,    51,    52,
      53,    54,     0,    55,    56,    57,   155,    59,     0,     0,
       0,    60,   156,    62,    63,   113,   114,   115,   116,     0,
       0,     0,   117,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   157,   158,     0,     0,
       0,     0,   134,     0,     0,     0,   135,   121,   122,     1,
     123,   124,    94,   125,   126,   149,   150,   127,   128,   151,
      95,    11,    96,    97,    13,    98,    99,   100,   101,    18,
      19,   102,   103,    22,   104,    24,    25,   105,   106,   107,
     108,    29,     0,    31,    32,   109,   110,   111,   112,     0,
       0,     0,     0,     0,     0,   154,     0,    37,    38,     0,
       0,     0,   129,    40,   130,    42,   131,    44,   132,    46,
      47,    48,    49,    50,    51,    52,    53,    54,     0,    55,
      56,    57,   155,    59,     0,     0,     0,    60,   156,    62,
      63,   113,   114,   115,   116,     0,     0,     0,   117,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   157,   158,     0,     0,     0,     0,   159,     0,
       0,     0,   135,   121,   122,     1,   123,   124,    94,   125,
     126,   149,   150,   127,   128,   151,    95,    11,    96,    97,
      13,    98,    99,   100,   101,    18,    19,   102,   103,    22,
     104,    24,    25,   105,   106,   107,   108,    29,     0,    31,
      32,   109,   110,   111,   112,     0,     0,     0,     0,     0,
       0,   154,     0,    37,    38,     0,     0,     0,   129,    40,
     130,    42,   131,    44,   132,    46,    47,    48,    49,    50,
      51,    52,    53,    54,     0,    55,    56,    57,   155,    59,
       0,     0,     0,    60,    61,    62,    63,   113,   114,   115,
     116,     0,     0,     0,   117,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   157,   158,
       0,     0,     0,     0,   218,     0,     0,     0,   135,   121,
     122,     1,   123,   124,    94,   125,   126,   149,   150,   127,
     128,   151,    95,    11,    96,    97,    13,    98,    99,   100,
     101,    18,    19,   102,   103,    22,   104,    24,    25,   105,
     106,   107,   108,    29,     0,    31,    32,   109,   110,   111,
     112,     0,     0,     0,     0,     0,     0,   154,     0,    37,
      38,     0,     0,     0,   129,    40,   130,    42,   131,    44,
     132,    46,    47,    48,    49,    50,    51,    52,    53,    54,
       0,    55,    56,    57,   155,    59,     0,     0,     0,    60,
      61,    62,    63,   113,   114,   115,   116,     0,     0,     0,
     117,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   157,   158,     0,     0,     0,     0,
     134,     0,     0,     0,   135,   236,   237,     1,   238,   239,
      94,   125,   126,   149,   150,   127,   128,   151,    95,    11,
      96,    97,    13,    98,    99,   100,   101,    18,    19,   102,
     103,    22,   104,    24,    25,   105,   106,   107,   108,    29,
       0,    31,    32,   109,   110,   111,   112,     0,     0,     0,
       0,     0,     0,   154,     0,    37,    38,     0,     0,     0,
     129,    40,   130,    42,   131,    44,   132,    46,    47,    48,
      49,    50,    51,    52,    53,    54,     0,    55,    56,    57,
     155,    59,     0,     0,     0,    60,   156,    62,    63,   113,
     114,   115,   116,     0,     0,     0,   117,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     157,   158,     0,     0,     0,     0,   134,     0,     0,     0,
     135,   121,   122,     1,   123,   124,    94,   125,   126,   149,
     150,   127,   128,   151,    95,    11,    96,    97,    13,    98,
      99,   100,   101,    18,    19,   102,   103,    22,   104,    24,
      25,   105,   106,   107,   108,    29,     0,    31,    32,   109,
     110,   111,   112,     0,     0,     0,     0,     0,     0,   154,
       0,    37,    38,     0,     0,     0,   129,    40,   130,    42,
     131,    44,   132,    46,    47,    48,    49,    50,    51,    52,
      53,   554,     0,   556,    56,    57,   155,    59,     0,     0,
       0,   561,   562,    62,    63,   113,   114,   115,   116,     0,
       0,     0,   117,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   157,   158,     0,     0,
       0,     0,   134,     0,     0,     0,   135,   121,   122,     1,
     123,   124,    94,   125,   126,   149,   150,   127,   128,   151,
      95,    11,    96,    97,    13,    98,    99,   100,   101,    18,
      19,   102,   103,    22,   104,    24,    25,   105,   106,   107,
     108,    29,     0,    31,    32,   109,   110,   111,   112,     0,
       0,     0,     0,     0,     0,   154,     0,    37,    38,     0,
       0,     0,   129,    40,   130,    42,   131,    44,   132,    46,
      47,    48,    49,    50,    51,    52,    53,    54,     0,    55,
      56,    57,   155,    59,     0,     0,     0,    60,    61,    62,
      63,   113,   114,   115,   116,     0,     0,     0,   117,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   218,     0,
       0,     0,   135,   121,   122,     1,   123,   124,    94,   125,
     126,   149,   150,   127,   128,   151,    95,    11,    96,    97,
      13,    98,    99,   100,   101,    18,    19,   102,   103,    22,
     104,    24,    25,   105,   106,   107,   108,    29,     0,    31,
      32,   109,   110,   111,   112,     0,     0,     0,     0,     0,
       0,   154,     0,    37,    38,     0,   476,     0,   129,    40,
     130,    42,   131,    44,   132,    46,    47,    48,    49,    50,
      51,    52,    53,    54,     0,    55,    56,    57,   155,    59,
       0,     0,     0,    60,   156,    62,    63,   113,   114,   115,
     116,     0,     0,     0,   117,     0,     0,     0,     0,     0,
       0,   285,   286,   287,   288,   289,   290,     0,   291,     0,
       0,   292,   293,   294,   134,     0,     0,     0,   135,   121,
     122,     1,   123,   124,    94,   125,   126,     5,     6,   127,
     128,     9,    95,    11,    96,    97,    13,    98,    99,   100,
     101,    18,    19,   102,   103,    22,   104,    24,    25,   105,
     106,   107,   108,    29,     0,    31,    32,   109,   110,   111,
     112,   295,   296,   297,   298,   299,   300,   301,   477,    37,
      38,     0,   617,     0,   129,    40,   130,    42,   131,    44,
     132,    46,    47,    48,    49,    50,    51,    52,    53,    54,
       0,    55,    56,    57,   133,    59,     0,     0,     0,    60,
      61,    62,    63,   113,   114,   115,   116,     0,     0,     0,
     117,     0,     0,     0,     0,     0,     0,   285,   286,   287,
     288,   289,   290,     0,   291,     0,     0,   292,   293,   294,
     134,     0,     0,     0,   135,   121,   122,     1,   123,   124,
      94,     3,     4,     5,     6,     7,     8,     9,    95,    11,
      96,    97,    13,    98,    99,   100,   101,    18,    19,   102,
     103,    22,   104,    24,    25,   105,   106,   107,   108,    29,
       0,    31,    32,   109,   110,   111,   112,   295,   296,   297,
     298,   299,   300,   301,   618,    37,    38,     0,     0,     0,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,    54,     0,    55,    56,    57,
     186,    59,     0,   646,     0,    60,    61,    62,    63,   113,
     114,   115,   116,     0,     0,     0,   117,   285,   286,   287,
     288,   289,   290,     0,   291,     0,     0,   292,   293,   294,
       0,     0,   458,     0,     0,     0,   134,     1,     0,     0,
     135,     3,     4,     5,     6,     7,     8,     9,    10,    11,
       0,    12,    13,    14,    15,    16,    17,    18,    19,     0,
      21,    22,    23,    24,    25,    26,    27,    28,     0,    29,
      30,    31,    32,     0,    34,    35,    36,   295,   296,   297,
     298,   299,   300,   301,     0,    37,    38,     0,     0,     0,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,    54,   682,    55,    56,    57,
      58,    59,     0,     0,     0,    60,    61,    62,    63,    64,
      65,   783,     0,    67,   367,     0,    68,     0,     0,     0,
     368,    69,    70,     0,   799,     0,     0,     0,   285,   286,
     287,   288,   289,   290,   459,   291,    72,     0,   292,   293,
     294,   285,   286,   287,   288,   289,   290,     0,   291,     0,
       0,   292,   293,   294,     0,     0,   285,   286,   287,   288,
     289,   290,     0,   291,     0,     0,   292,   293,   294,   285,
     286,   287,   288,   289,   290,     0,   291,     0,     0,   292,
     293,   294,     0,     0,     0,     0,     0,     0,   295,   296,
     297,   298,   299,   300,   301,     0,     0,     0,     0,     0,
       0,   295,   296,   297,   298,   299,   300,   301,   683,     0,
       0,     0,     0,     0,     0,     0,   295,   296,   297,   298,
     299,   300,   301,   784,     0,     0,     0,     0,     0,   295,
     296,   297,   298,   299,   300,   301,   800,     1,     0,     0,
       0,     3,     4,     5,     6,     7,     8,     9,    10,    11,
       0,    12,    13,    14,    15,    16,    17,    18,    19,     0,
      21,    22,    23,    24,    25,    26,    27,    28,     0,    29,
      30,    31,    32,     0,    34,    35,    36,     0,     0,     0,
       0,     0,     0,     0,     0,    37,    38,     0,     0,     0,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,    54,     0,    55,    56,    57,
      58,    59,     0,     0,     0,    60,    61,    62,    63,    64,
      65,     0,     0,    67,     0,     0,    68,   285,   286,   287,
     288,    69,    70,     0,   291,     0,     0,   292,   293,   294,
       0,     0,     0,     0,   496,     0,    72,     1,   771,     0,
       2,     3,     4,     5,     6,     7,     8,     9,    10,    11,
       0,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,     0,    29,
      30,    31,    32,    33,    34,    35,    36,   295,   296,   297,
     298,   299,   300,   301,     0,    37,    38,     0,     0,     0,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,    54,     0,    55,    56,    57,
      58,    59,     0,     0,     0,    60,    61,    62,    63,    64,
      65,    66,     0,    67,     0,     0,    68,     0,     0,     0,
       0,    69,    70,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     1,    71,     0,    72,     3,     4,     5,
       6,     7,     8,     9,    10,    11,     0,    12,    13,    14,
      15,    16,    17,    18,    19,     0,    21,    22,    23,    24,
      25,    26,    27,    28,     0,    29,    30,    31,    32,     0,
      34,    35,    36,     0,     0,     0,     0,     0,     0,     0,
       0,    37,    38,     0,     0,     0,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      53,    54,     0,    55,    56,    57,    58,    59,     0,     0,
       0,    60,    61,    62,    63,    64,    65,     0,     0,    67,
       0,     0,    68,     0,     0,     0,     0,    69,    70,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     1,
     496,     0,    72,     3,     4,     5,     6,     7,     8,     9,
      10,    11,     0,    12,    13,    14,    15,    16,    17,    18,
      19,     0,    21,    22,    23,    24,    25,    26,    27,    28,
       0,    29,    30,    31,    32,     0,    34,    35,    36,     0,
       0,     0,     0,     0,     0,     0,     0,    37,    38,     0,
       0,     0,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    53,    54,     0,    55,
      56,    57,    58,    59,     0,     0,     0,    60,    61,    62,
      63,    64,    65,     0,     0,    67,     0,     0,    68,     0,
       0,     0,     0,    69,    70,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     1,   676,     0,    72,     3,
       4,     5,     6,     7,     8,     9,    10,    11,     0,    12,
      13,    14,    15,    16,    17,    18,    19,     0,    21,    22,
      23,    24,    25,    26,    27,    28,     0,    29,    30,    31,
      32,     0,    34,    35,    36,     0,     0,     0,     0,     0,
       0,     0,     0,    37,    38,     0,     0,     0,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,    54,     0,    55,    56,    57,    58,    59,
       0,     0,     0,    60,    61,    62,    63,    64,    65,     0,
       0,    67,     0,     0,    68,     0,     0,     0,     0,    69,
      70,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     1,   737,     0,    72,     3,     4,     5,     6,     7,
       8,     9,    10,    11,     0,    12,    13,    14,    15,    16,
      17,    18,    19,     0,    21,    22,    23,    24,    25,    26,
      27,    28,     0,    29,    30,    31,    32,     0,    34,    35,
      36,     0,     0,     0,     0,     0,     0,     0,     0,    37,
      38,     0,     0,     0,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
       0,    55,    56,    57,    58,    59,     0,     0,     0,    60,
      61,    62,    63,    64,    65,     0,     0,     0,     0,     0,
      68,     0,     0,     0,     0,    69,    70,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     1,   594,     0,
      72,     3,     4,     5,     6,     7,     8,     9,    10,    11,
       0,    12,    13,    14,    15,    16,     0,    18,    19,     0,
      21,    22,    23,    24,    25,    26,   106,    28,     0,    29,
       0,    31,    32,     0,    34,    35,    36,     0,     0,     0,
       0,     0,     0,     0,     0,    37,    38,     0,     0,     0,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,    54,     0,    55,    56,    57,
      58,    59,   684,     0,     0,    60,    61,    62,    63,     0,
      65,     0,     0,     0,     0,     0,    68,     0,     0,     0,
       0,    69,   685,     0,     0,     0,     0,     0,     0,     0,
     285,   286,   287,   288,   289,   290,    72,   291,     0,     0,
     292,   293,   294,     0,     0,     0,     0,     0,     0,     1,
       0,     0,    94,     3,     4,     5,     6,     7,     8,     9,
      95,    11,    96,    97,    13,    98,    99,   100,   101,    18,
      19,   102,   103,    22,   104,    24,    25,   105,   106,   107,
     108,    29,     0,    31,    32,   109,   110,   111,   112,     0,
     295,   296,   297,   298,   299,   300,   301,    37,    38,     0,
       0,     0,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    53,    54,     0,    55,
      56,    57,    58,    59,     0,     0,     0,    60,    61,    62,
      63,   113,   114,   115,   116,     0,     1,     0,   117,    94,
       3,     4,     5,     6,     7,     8,     9,    95,    11,    96,
      97,    13,    98,    99,   100,   101,    18,    19,   102,   103,
      22,   104,    24,    25,   105,   106,   107,   108,    29,     0,
      31,    32,   109,   110,   111,   112,     0,     0,     0,     0,
       0,     0,     0,     0,    37,    38,     0,     0,     0,    39,
      40,    41,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,   233,    54,     0,    55,    56,    57,    58,
      59,     0,     0,     0,    60,    61,    62,    63,   113,   114,
     115,   116,     0,     1,     0,   117,    94,     3,     4,     5,
       6,     7,     8,     9,    95,    11,    96,    97,    13,    98,
      99,   100,   101,    18,    19,   102,   103,    22,   104,    24,
      25,   105,   106,   107,   108,    29,     0,    31,    32,   109,
     110,   111,   112,     0,     0,     0,     0,     0,     0,     0,
       0,    37,    38,     0,     0,     0,    39,    40,    41,    42,
      43,    44,    45,    46,   266,   267,   268,   269,   270,    52,
     233,    54,     0,    55,    56,   271,    58,    59,     0,     0,
       0,    60,    61,    62,    63,   113,   114,   115,   116,   369,
       0,     0,   117,     0,     0,   370,     0,     0,     0,     0,
       0,     0,     0,   285,   286,   287,   288,   289,   290,     0,
     291,   371,     0,   292,   293,   294,     0,   372,     0,     0,
       0,     0,     0,     0,   647,   285,   286,   287,   288,   289,
     290,     0,   291,     0,     0,   292,   293,   294,   285,   286,
     287,   288,   289,   290,     0,   291,     0,     0,   292,   293,
     294,     0,     0,     0,     0,     0,   648,     0,     0,     0,
       0,     0,     0,   295,   296,   297,   298,   299,   300,   301,
     285,   286,   287,   288,   289,   290,     0,   291,     0,     0,
     292,   293,   294,     0,     0,   295,   296,   297,   298,   299,
     300,   301,   649,     0,     0,     0,     0,     0,   295,   296,
     297,   298,   299,   300,   301,     0,   285,   286,   287,   288,
     289,   290,     0,   291,     0,     0,   292,   293,   294,     0,
       0,     0,     0,   711,     0,     0,     0,     0,     0,     0,
     295,   296,   297,   298,   299,   300,   301,   695,   696,     0,
     697,   698,   699,   310,   700,     0,     0,   701,   702,   703,
       0,     0,   285,   286,   287,   288,   289,   290,     0,   291,
       0,     0,   292,   293,   294,     0,   295,   296,   297,   298,
     299,   300,   301,   285,   286,   287,   288,   289,   290,     0,
     291,     0,     0,   292,   293,   294,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   704,   705,   706,
     707,   708,   709,   710,     0,     0,     0,     0,     0,     0,
       0,     0,   295,   296,   297,   298,   299,   300,   301,     0,
     285,   286,   287,   288,   289,   290,   518,   291,     0,     0,
     292,   293,   294,   295,   296,   297,   298,   299,   300,   301,
       0,     0,     0,     0,     0,   519,   285,   286,   287,   288,
     289,   290,     0,   291,     0,     0,   292,   293,   294,   285,
     286,   287,   288,   289,   290,     0,   291,     0,     0,   292,
     293,   294,     0,   547,     0,     0,     0,     0,     0,     0,
     295,   296,   297,   298,   299,   300,   301,     0,     0,     0,
       0,     0,   548,   285,   286,   287,   288,   289,   290,     0,
     291,     0,     0,   292,   293,   294,   295,   296,   297,   298,
     299,   300,   301,     0,     0,     0,     0,     0,   717,   295,
     296,   297,   298,   299,   300,   301,     0,     0,     0,     0,
       0,   725,   285,   286,   287,   288,   289,   290,     0,   291,
       0,     0,   292,   293,   294,     0,     0,     0,     0,     0,
       0,     0,     0,   295,   296,   297,   298,   299,   300,   301,
       0,   416,     0,   378,   285,   286,   287,   288,   289,   290,
       0,   291,     0,     0,   292,   293,   294,   285,   286,   287,
     288,   289,   290,     0,   291,     0,     0,   292,   293,   294,
       0,     0,   295,   296,   297,   298,   299,   300,   301,     0,
     521,     0,   378,   438,   439,   440,   441,   442,   443,     0,
     444,     0,     0,   445,   446,   447,     0,     0,     0,     0,
       0,     0,     0,     0,   295,   296,   297,   298,   299,   300,
     301,     0,     0,     0,   349,     0,     0,   295,   296,   297,
     298,   299,   300,   301,     0,     0,     0,   378,   438,   439,
     440,   441,   442,   443,     0,   444,     0,     0,   445,   446,
     447,     0,     0,   448,   449,   450,   451,   452,   453,   454,
       0,   455,   438,   439,   440,   441,   442,   443,     0,   444,
       0,     0,   445,   446,   447,   285,   286,   287,   288,   289,
     290,     0,   291,     0,     0,   292,   293,   294,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   448,   449,
     450,   451,   452,   453,   454,     0,   569,   285,   286,   287,
     288,   289,   290,     0,   291,     0,     0,   292,   293,   294,
       0,     0,   448,   449,   450,   451,   452,   453,   454,     0,
     651,     0,     0,     0,     0,   295,   296,   297,   298,   299,
     300,   301,   513,   285,   286,   287,   288,   289,   290,     0,
     291,     0,     0,   292,   293,   294,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   295,   296,   297,
     298,   299,   300,   301,   520,   285,   286,   287,   288,   289,
     290,     0,   291,     0,     0,   292,   293,   294,   285,   286,
     287,   288,   289,   290,     0,   291,     0,     0,   292,   293,
     294,     0,     0,   295,   296,   297,   298,   299,   300,   301,
     616,   285,   286,   287,   288,   289,   290,     0,   291,     0,
       0,   292,   293,   294,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   295,   296,   297,   298,   299,
     300,   301,   623,     0,     0,     0,     0,     0,   295,   296,
     297,   298,   299,   300,   301,   636,  -358,  -358,  -358,  -358,
    -358,  -358,     0,  -358,     0,     0,  -358,  -358,  -358,     0,
       0,   295,   296,   297,   298,   299,   300,   301,   769,     0,
       0,     0,     0,   285,   286,   287,   288,   289,   290,     0,
     291,     0,     0,   292,   293,   294,  -358,  -358,   285,   286,
     287,   288,   289,   290,     0,   291,     0,     0,   292,   293,
     294,     0,     0,     0,     0,     0,  -358,  -358,  -358,  -358,
    -358,  -358,  -358,   413,   414,   285,   286,   287,   288,   289,
     290,     0,   291,     0,     0,   292,   293,   294,     0,     0,
       0,     0,     0,   295,   296,   297,   298,   299,   300,   301,
       0,     0,     0,     0,   348,     0,     0,     0,   295,   296,
     297,   298,   299,   300,   301,   438,   439,   440,   441,   442,
     443,     0,   444,     0,     0,   445,   446,   447,     0,     0,
       0,     0,     0,     0,     0,   295,   296,   297,   298,   299,
     300,   301,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   448,   449,   450,   451,   452,
     453,   454
};

static const yytype_int16 yycheck[] =
{
       0,    68,     0,     2,    36,    15,     1,    17,    48,   593,
      19,    21,   135,   263,   459,    14,    26,    10,     1,     1,
      10,    20,   671,    16,    34,    35,    16,   305,   278,   114,
     482,     9,   117,    65,    33,    28,   247,    36,    28,    10,
      35,    53,     1,    32,    56,    16,     1,    53,     1,     1,
       1,     1,     1,    28,    64,     1,    35,     1,     1,    48,
      70,     1,    72,   113,     1,     1,    65,    66,    68,    79,
      69,     1,   113,   113,    74,   353,    74,     1,     1,     1,
       1,     1,     1,    92,    98,    26,   125,    26,   127,   128,
     113,   740,   676,    34,    35,     0,   108,   109,   110,   111,
     112,   115,   113,   109,   110,   111,   112,   103,   104,    48,
     149,   150,   151,    91,   392,    72,   113,   113,   113,   129,
     130,   131,   132,    80,   134,   248,    26,    40,    41,   778,
     113,   113,    32,   172,   133,   113,   135,   415,    79,    72,
      38,   391,   152,   153,   183,   177,   156,    80,   593,   159,
      48,   114,   597,   737,   113,   194,   155,    53,   113,   437,
     113,   113,   113,   113,   113,    96,    97,   113,   200,   113,
     113,     6,   211,   113,    53,   185,   113,   113,   177,   302,
      32,   113,   114,   113,   159,   184,    53,   186,    98,   113,
     113,   113,   113,   113,   113,   113,   462,   114,   208,   127,
     128,   200,    38,   213,   214,   115,    53,   117,   218,    56,
      32,   477,    48,   109,   110,   111,   112,    32,   217,    32,
     117,   149,   150,   151,   263,    38,    72,   117,   494,   117,
     172,   676,   111,   112,    80,    48,   117,   503,    72,   278,
     250,   183,   694,    72,   111,   112,    80,   550,   551,   552,
     553,    80,   194,    59,   557,    61,   118,    63,   118,    65,
     259,   108,   109,   110,   111,   112,   544,   320,   321,   211,
      96,    97,   126,   248,   341,   285,   286,   287,   288,   289,
     290,   291,   292,   293,   294,   295,   296,   297,   298,   299,
     300,   301,   737,   416,   572,   114,    96,    97,   750,   118,
     154,     6,   156,   157,   158,   113,   517,    96,    97,   113,
     310,   113,   310,    32,   592,   113,   114,   327,   328,   113,
     114,   263,    32,   333,    30,   113,   319,   320,   321,   319,
     320,   321,   455,   113,   600,   546,   278,   347,   113,   114,
     113,   341,   342,   113,   319,   320,   321,   613,   319,   320,
     321,   113,   391,   113,   113,   113,   366,   113,   368,   113,
     370,   627,   372,   113,   642,   113,   113,   113,   113,   379,
     380,   381,   382,   114,   384,   385,    32,   505,   388,   507,
     508,    98,    38,    15,    15,    15,   385,    98,    30,   667,
      46,    47,    48,    49,    50,    51,    19,    53,   521,   113,
      56,    57,    58,    94,   113,   113,   113,    48,    32,   419,
     113,   113,   113,    93,   113,    94,   116,   683,   116,   116,
     113,   113,     9,   113,   113,    32,    74,    92,   438,   439,
     440,   441,   442,   443,   444,   445,   446,   447,   448,   449,
     450,   451,   452,   453,   454,   723,   569,   116,   714,   391,
     106,   107,   108,   109,   110,   111,   112,   116,   113,   459,
     113,    38,   462,   113,   474,   475,    93,   113,     9,    74,
     105,   116,    74,   116,    93,   741,   113,   477,   116,   113,
     113,    93,   748,   482,   483,   113,    74,   113,   113,    93,
      93,   113,   346,    93,   494,   113,    93,     1,   113,   499,
     113,   481,   113,   503,   514,   771,   487,    35,   518,   597,
     126,   365,   189,   367,   499,   369,   663,   371,   784,   412,
     786,   385,   478,    -1,    -1,   791,    -1,    -1,   651,    -1,
      -1,    -1,    -1,    -1,   800,   801,    -1,   547,    -1,   549,
      -1,   807,    46,    47,    48,    49,    50,    51,    -1,    53,
      -1,    -1,    56,    57,    58,    -1,    -1,   411,   412,   413,
     414,    -1,   504,   505,    -1,   507,   508,   695,   696,   697,
     698,   699,   700,   701,   702,   703,   704,   705,   706,   707,
     708,   709,   710,    -1,    -1,    -1,    -1,    -1,    -1,   621,
     713,    -1,    -1,   593,    -1,    -1,    -1,   597,    -1,   599,
     600,   599,   106,   107,   108,   109,   110,   111,   112,   113,
       1,    -1,    -1,   613,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   621,    -1,   478,   635,    -1,   627,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     768,    -1,    -1,    -1,    -1,    -1,    -1,    38,    -1,    -1,
     504,   505,    -1,   507,   508,    46,    47,    48,    49,    50,
      51,    -1,    53,    -1,    -1,    56,    57,    58,   522,   523,
     524,    -1,   672,    -1,   672,   685,   676,    -1,    -1,    -1,
      -1,   535,    -1,   683,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   694,    -1,    -1,    -1,    -1,
     554,    -1,   556,    -1,    -1,    -1,    -1,   561,   562,    -1,
      -1,    -1,    -1,    -1,   714,   106,   107,   108,   109,   110,
     111,   112,   113,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   743,    -1,    -1,    -1,   737,    -1,    -1,
      -1,   741,    -1,    -1,    -1,    -1,    -1,    -1,   748,    -1,
      -1,   750,    -1,   695,   696,   697,   698,   699,   700,   701,
     702,   703,   704,   705,   706,   707,   708,   709,   710,    46,
      47,   771,    49,    50,    51,    -1,    53,    -1,    -1,    56,
      57,    58,    -1,    -1,   784,    -1,   786,    -1,    -1,    -1,
      -1,   791,   646,   647,   648,   649,    -1,    -1,    -1,    -1,
     800,   801,    -1,   657,   658,   659,   660,   807,    46,    47,
     664,    49,    -1,    -1,    -1,    53,    -1,    -1,    56,    57,
      58,    -1,    -1,    -1,    -1,    -1,   768,    -1,    -1,   106,
     107,   108,   109,   110,   111,   112,    -1,    -1,    -1,    -1,
      -1,   695,   696,   697,   698,   699,   700,   701,   702,   703,
     704,   705,   706,   707,   708,   709,   710,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   106,   107,
     108,   109,   110,   111,   112,    -1,     1,   731,    -1,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,   768,    40,    41,    42,    43,    44,
      45,    -1,   776,    -1,    -1,    -1,    -1,    52,    -1,    54,
      55,    -1,    -1,    -1,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    -1,    84,
      85,    86,    87,    88,    89,    90,    91,    -1,    -1,    -1,
      95,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   109,   110,    -1,    -1,   113,    -1,
     115,    -1,    -1,    -1,   119,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      -1,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,    54,    55,    56,    57,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    -1,    84,    85,    86,    87,    88,
      89,    90,    91,    -1,    -1,    -1,    95,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   106,   107,   108,
     109,   110,   111,   112,    -1,   114,   115,    -1,    -1,    -1,
     119,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    -1,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      53,    54,    55,    56,    57,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      -1,    84,    85,    86,    87,    88,    89,    90,    91,    -1,
      -1,    -1,    95,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   106,   107,   108,   109,   110,   111,   112,
      -1,   114,   115,    -1,    -1,    -1,   119,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    -1,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    53,    54,    55,    56,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    -1,    84,    85,    86,
      87,    88,    89,    90,    91,    -1,    -1,    -1,    95,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   106,
     107,   108,   109,   110,   111,   112,    -1,   114,   115,    -1,
      -1,    -1,   119,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    -1,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,    54,    55,    56,    57,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    -1,    84,    85,    86,    87,    88,    89,    90,
      91,    -1,    -1,    -1,    95,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   106,   107,   108,   109,   110,
     111,   112,    -1,   114,   115,    -1,    -1,    -1,   119,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    -1,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
      55,    56,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    -1,    84,
      85,    86,    87,    88,    89,    90,    91,    -1,    -1,    -1,
      95,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   106,   107,   108,   109,   110,   111,   112,    -1,    -1,
     115,    -1,    -1,    -1,   119,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      -1,    40,    41,    42,    43,    44,    45,    -1,    -1,    48,
      -1,    -1,    -1,    52,    -1,    54,    55,    -1,    -1,    -1,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    -1,    84,    85,    86,    87,    88,
      89,    90,    91,    -1,    -1,    -1,    95,    96,    97,    98,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     109,   110,    -1,    -1,    -1,    -1,   115,    -1,    -1,    -1,
     119,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    -1,    40,    41,    42,
      43,    44,    45,    -1,    -1,    -1,    -1,    -1,    -1,    52,
      -1,    54,    55,    -1,    -1,    -1,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    75,    76,    77,    78,    79,    80,    81,    82,
      83,    84,    85,    86,    87,    88,    89,    90,    91,    -1,
      -1,    -1,    95,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   109,   110,    -1,    -1,
      -1,    -1,   115,    -1,    -1,    -1,   119,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    -1,    40,    41,    42,    43,    44,    45,    -1,
      -1,    -1,    -1,    -1,    -1,    52,    -1,    54,    55,    -1,
      -1,    -1,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    -1,    84,    85,    86,
      87,    88,    89,    90,    91,    -1,    -1,    -1,    95,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   109,   110,    -1,    -1,    -1,    -1,   115,    -1,
     117,    -1,   119,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    -1,    40,
      41,    42,    43,    44,    45,    -1,    -1,    -1,    -1,    -1,
      -1,    52,    -1,    54,    55,    -1,    -1,    -1,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    -1,    84,    85,    86,    87,    88,    89,    90,
      91,    -1,    -1,    -1,    95,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   109,   110,
      -1,    -1,    -1,    -1,   115,   116,    -1,    -1,   119,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    -1,    40,    41,    42,    43,    44,
      45,    -1,    -1,    -1,    -1,    -1,    -1,    52,    -1,    54,
      55,    -1,    -1,    -1,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    -1,    84,
      85,    86,    87,    88,    89,    90,    91,    -1,    -1,    -1,
      95,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   109,   110,    -1,    -1,    -1,    -1,
     115,   116,    -1,    -1,   119,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      -1,    40,    41,    42,    43,    44,    45,    -1,    -1,    -1,
      -1,    -1,    -1,    52,    -1,    54,    55,    -1,    -1,    -1,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    -1,    84,    85,    86,    87,    88,
      89,    90,    91,    -1,    -1,    -1,    95,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     109,   110,    -1,    -1,    -1,    -1,   115,   116,    -1,    -1,
     119,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    -1,    40,    41,    42,
      43,    44,    45,    -1,    -1,    -1,    -1,    -1,    -1,    52,
      -1,    54,    55,    -1,    -1,    -1,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      -1,    84,    85,    86,    87,    88,    89,    90,    91,    -1,
      -1,    -1,    95,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   109,   110,    -1,    -1,
      -1,    -1,   115,   116,    -1,    -1,   119,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    -1,    40,    41,    42,    43,    44,    45,    -1,
      -1,    -1,    -1,    -1,    -1,    52,    -1,    54,    55,    -1,
      -1,    -1,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    83,    84,    85,    86,
      87,    88,    89,    90,    91,    -1,    -1,    -1,    95,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   109,   110,    -1,    -1,    -1,    -1,   115,    -1,
      -1,    -1,   119,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    -1,    40,
      41,    42,    43,    44,    45,    -1,    -1,    -1,    -1,    -1,
      -1,    52,    -1,    54,    55,    -1,    -1,    -1,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    -1,    84,    85,    86,    87,    88,    89,    90,
      91,    -1,    -1,    -1,    95,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   109,   110,
      -1,    -1,    -1,    -1,   115,   116,    -1,    -1,   119,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    -1,    40,    41,    42,    43,    44,
      45,    -1,    -1,    -1,    -1,    -1,    -1,    52,    -1,    54,
      55,    -1,    -1,    -1,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    -1,    84,
      85,    86,    87,    88,    89,    90,    91,    -1,    -1,    -1,
      95,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   109,   110,    -1,    -1,    -1,    -1,
     115,   116,    -1,    -1,   119,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      -1,    40,    41,    42,    43,    44,    45,    -1,    -1,    -1,
      -1,    -1,    -1,    52,    -1,    54,    55,    -1,    -1,    -1,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    -1,    84,    85,    86,    87,    88,
      89,    90,    91,    -1,    -1,    -1,    95,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     109,   110,    -1,    -1,    -1,    -1,   115,    -1,    -1,    -1,
     119,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    -1,    40,    41,    42,
      43,    44,    45,    -1,    -1,    -1,    -1,    -1,    -1,    52,
      -1,    54,    55,    -1,    -1,    -1,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      -1,    84,    85,    86,    87,    88,    89,    90,    91,    -1,
      -1,    -1,    95,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   109,   110,    -1,    -1,
      -1,    -1,   115,    -1,    -1,    -1,   119,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    -1,    40,    41,    42,    43,    44,    45,    -1,
      -1,    -1,    -1,    -1,    -1,    52,    -1,    54,    55,    -1,
      -1,    -1,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    -1,    84,    85,    86,
      87,    88,    89,    90,    91,    -1,    -1,    -1,    95,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   109,   110,    -1,    -1,    -1,    -1,   115,    -1,
      -1,    -1,   119,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    -1,    40,
      41,    42,    43,    44,    45,    -1,    -1,    -1,    -1,    -1,
      -1,    52,    -1,    54,    55,    -1,    -1,    -1,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    -1,    84,    85,    86,    87,    88,    89,    90,
      91,    -1,    -1,    -1,    95,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   109,   110,
      -1,    -1,    -1,    -1,   115,    -1,    -1,    -1,   119,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    -1,    40,    41,    42,    43,    44,
      45,    -1,    -1,    -1,    -1,    -1,    -1,    52,    -1,    54,
      55,    -1,    -1,    -1,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    -1,    84,
      85,    86,    87,    88,    89,    90,    91,    -1,    -1,    -1,
      95,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   109,   110,    -1,    -1,    -1,    -1,
     115,    -1,    -1,    -1,   119,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      -1,    40,    41,    42,    43,    44,    45,    -1,    -1,    -1,
      -1,    -1,    -1,    52,    -1,    54,    55,    -1,    -1,    -1,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    -1,    84,    85,    86,    87,    88,
      89,    90,    91,    -1,    -1,    -1,    95,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     109,   110,    -1,    -1,    -1,    -1,   115,    -1,    -1,    -1,
     119,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    -1,    40,    41,    42,
      43,    44,    45,    -1,    -1,    -1,    -1,    -1,    -1,    52,
      -1,    54,    55,    -1,    -1,    -1,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      -1,    84,    85,    86,    87,    88,    89,    90,    91,    -1,
      -1,    -1,    95,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   109,   110,    -1,    -1,
      -1,    -1,   115,    -1,    -1,    -1,   119,     4,     5,     6,
       7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    -1,    40,    41,    42,    43,    44,    45,    -1,
      -1,    -1,    -1,    -1,    -1,    52,    -1,    54,    55,    -1,
      -1,    -1,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    -1,    84,    85,    86,
      87,    88,    89,    90,    91,    -1,    -1,    -1,    95,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   115,    -1,
      -1,    -1,   119,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    -1,    40,
      41,    42,    43,    44,    45,    -1,    -1,    -1,    -1,    -1,
      -1,    52,    -1,    54,    55,    -1,     1,    -1,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    -1,    84,    85,    86,    87,    88,    89,    90,
      91,    -1,    -1,    -1,    95,    -1,    -1,    -1,    -1,    -1,
      -1,    46,    47,    48,    49,    50,    51,    -1,    53,    -1,
      -1,    56,    57,    58,   115,    -1,    -1,    -1,   119,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    -1,    40,    41,    42,    43,    44,
      45,   106,   107,   108,   109,   110,   111,   112,   113,    54,
      55,    -1,     1,    -1,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    -1,    84,
      85,    86,    87,    88,    89,    90,    91,    -1,    -1,    -1,
      95,    -1,    -1,    -1,    -1,    -1,    -1,    46,    47,    48,
      49,    50,    51,    -1,    53,    -1,    -1,    56,    57,    58,
     115,    -1,    -1,    -1,   119,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      -1,    40,    41,    42,    43,    44,    45,   106,   107,   108,
     109,   110,   111,   112,   113,    54,    55,    -1,    -1,    -1,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    -1,    76,    77,    78,
      79,    80,    -1,    32,    -1,    84,    85,    86,    87,    88,
      89,    90,    91,    -1,    -1,    -1,    95,    46,    47,    48,
      49,    50,    51,    -1,    53,    -1,    -1,    56,    57,    58,
      -1,    -1,     1,    -1,    -1,    -1,   115,     6,    -1,    -1,
     119,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      -1,    20,    21,    22,    23,    24,    25,    26,    27,    -1,
      29,    30,    31,    32,    33,    34,    35,    36,    -1,    38,
      39,    40,    41,    -1,    43,    44,    45,   106,   107,   108,
     109,   110,   111,   112,    -1,    54,    55,    -1,    -1,    -1,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,     1,    76,    77,    78,
      79,    80,    -1,    -1,    -1,    84,    85,    86,    87,    88,
      89,     1,    -1,    92,    32,    -1,    95,    -1,    -1,    -1,
      38,   100,   101,    -1,     1,    -1,    -1,    -1,    46,    47,
      48,    49,    50,    51,   113,    53,   115,    -1,    56,    57,
      58,    46,    47,    48,    49,    50,    51,    -1,    53,    -1,
      -1,    56,    57,    58,    -1,    -1,    46,    47,    48,    49,
      50,    51,    -1,    53,    -1,    -1,    56,    57,    58,    46,
      47,    48,    49,    50,    51,    -1,    53,    -1,    -1,    56,
      57,    58,    -1,    -1,    -1,    -1,    -1,    -1,   106,   107,
     108,   109,   110,   111,   112,    -1,    -1,    -1,    -1,    -1,
      -1,   106,   107,   108,   109,   110,   111,   112,   113,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   106,   107,   108,   109,
     110,   111,   112,   113,    -1,    -1,    -1,    -1,    -1,   106,
     107,   108,   109,   110,   111,   112,   113,     6,    -1,    -1,
      -1,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      -1,    20,    21,    22,    23,    24,    25,    26,    27,    -1,
      29,    30,    31,    32,    33,    34,    35,    36,    -1,    38,
      39,    40,    41,    -1,    43,    44,    45,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    54,    55,    -1,    -1,    -1,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    -1,    84,    85,    86,    87,    88,
      89,    -1,    -1,    92,    -1,    -1,    95,    46,    47,    48,
      49,   100,   101,    -1,    53,    -1,    -1,    56,    57,    58,
      -1,    -1,    -1,    -1,   113,    -1,   115,     6,   117,    -1,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      -1,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    -1,    38,
      39,    40,    41,    42,    43,    44,    45,   106,   107,   108,
     109,   110,   111,   112,    -1,    54,    55,    -1,    -1,    -1,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    -1,    84,    85,    86,    87,    88,
      89,    90,    -1,    92,    -1,    -1,    95,    -1,    -1,    -1,
      -1,   100,   101,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,     6,   113,    -1,   115,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    -1,    20,    21,    22,
      23,    24,    25,    26,    27,    -1,    29,    30,    31,    32,
      33,    34,    35,    36,    -1,    38,    39,    40,    41,    -1,
      43,    44,    45,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    54,    55,    -1,    -1,    -1,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      -1,    84,    85,    86,    87,    88,    89,    -1,    -1,    92,
      -1,    -1,    95,    -1,    -1,    -1,    -1,   100,   101,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,     6,
     113,    -1,   115,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    -1,    20,    21,    22,    23,    24,    25,    26,
      27,    -1,    29,    30,    31,    32,    33,    34,    35,    36,
      -1,    38,    39,    40,    41,    -1,    43,    44,    45,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    54,    55,    -1,
      -1,    -1,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    -1,    84,    85,    86,
      87,    88,    89,    -1,    -1,    92,    -1,    -1,    95,    -1,
      -1,    -1,    -1,   100,   101,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,     6,   113,    -1,   115,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    -1,    20,
      21,    22,    23,    24,    25,    26,    27,    -1,    29,    30,
      31,    32,    33,    34,    35,    36,    -1,    38,    39,    40,
      41,    -1,    43,    44,    45,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    54,    55,    -1,    -1,    -1,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    -1,    84,    85,    86,    87,    88,    89,    -1,
      -1,    92,    -1,    -1,    95,    -1,    -1,    -1,    -1,   100,
     101,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,     6,   113,    -1,   115,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    -1,    20,    21,    22,    23,    24,
      25,    26,    27,    -1,    29,    30,    31,    32,    33,    34,
      35,    36,    -1,    38,    39,    40,    41,    -1,    43,    44,
      45,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    54,
      55,    -1,    -1,    -1,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    -1,    84,
      85,    86,    87,    88,    89,    -1,    -1,    -1,    -1,    -1,
      95,    -1,    -1,    -1,    -1,   100,   101,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,     6,   113,    -1,
     115,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      -1,    20,    21,    22,    23,    24,    -1,    26,    27,    -1,
      29,    30,    31,    32,    33,    34,    35,    36,    -1,    38,
      -1,    40,    41,    -1,    43,    44,    45,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    54,    55,    -1,    -1,    -1,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    -1,    76,    77,    78,
      79,    80,    18,    -1,    -1,    84,    85,    86,    87,    -1,
      89,    -1,    -1,    -1,    -1,    -1,    95,    -1,    -1,    -1,
      -1,   100,    38,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      46,    47,    48,    49,    50,    51,   115,    53,    -1,    -1,
      56,    57,    58,    -1,    -1,    -1,    -1,    -1,    -1,     6,
      -1,    -1,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    -1,    40,    41,    42,    43,    44,    45,    -1,
     106,   107,   108,   109,   110,   111,   112,    54,    55,    -1,
      -1,    -1,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    -1,    84,    85,    86,
      87,    88,    89,    90,    91,    -1,     6,    -1,    95,     9,
      10,    11,    12,    13,    14,    15,    16,    17,    18,    19,
      20,    21,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    36,    37,    38,    -1,
      40,    41,    42,    43,    44,    45,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    54,    55,    -1,    -1,    -1,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    -1,    76,    77,    78,    79,
      80,    -1,    -1,    -1,    84,    85,    86,    87,    88,    89,
      90,    91,    -1,     6,    -1,    95,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    -1,    40,    41,    42,
      43,    44,    45,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    54,    55,    -1,    -1,    -1,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      -1,    84,    85,    86,    87,    88,    89,    90,    91,    32,
      -1,    -1,    95,    -1,    -1,    38,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    46,    47,    48,    49,    50,    51,    -1,
      53,    32,    -1,    56,    57,    58,    -1,    38,    -1,    -1,
      -1,    -1,    -1,    -1,    32,    46,    47,    48,    49,    50,
      51,    -1,    53,    -1,    -1,    56,    57,    58,    46,    47,
      48,    49,    50,    51,    -1,    53,    -1,    -1,    56,    57,
      58,    -1,    -1,    -1,    -1,    -1,    32,    -1,    -1,    -1,
      -1,    -1,    -1,   106,   107,   108,   109,   110,   111,   112,
      46,    47,    48,    49,    50,    51,    -1,    53,    -1,    -1,
      56,    57,    58,    -1,    -1,   106,   107,   108,   109,   110,
     111,   112,    32,    -1,    -1,    -1,    -1,    -1,   106,   107,
     108,   109,   110,   111,   112,    -1,    46,    47,    48,    49,
      50,    51,    -1,    53,    -1,    -1,    56,    57,    58,    -1,
      -1,    -1,    -1,    32,    -1,    -1,    -1,    -1,    -1,    -1,
     106,   107,   108,   109,   110,   111,   112,    46,    47,    -1,
      49,    50,    51,    37,    53,    -1,    -1,    56,    57,    58,
      -1,    -1,    46,    47,    48,    49,    50,    51,    -1,    53,
      -1,    -1,    56,    57,    58,    -1,   106,   107,   108,   109,
     110,   111,   112,    46,    47,    48,    49,    50,    51,    -1,
      53,    -1,    -1,    56,    57,    58,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   106,   107,   108,
     109,   110,   111,   112,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   106,   107,   108,   109,   110,   111,   112,    -1,
      46,    47,    48,    49,    50,    51,    99,    53,    -1,    -1,
      56,    57,    58,   106,   107,   108,   109,   110,   111,   112,
      -1,    -1,    -1,    -1,    -1,   118,    46,    47,    48,    49,
      50,    51,    -1,    53,    -1,    -1,    56,    57,    58,    46,
      47,    48,    49,    50,    51,    -1,    53,    -1,    -1,    56,
      57,    58,    -1,    99,    -1,    -1,    -1,    -1,    -1,    -1,
     106,   107,   108,   109,   110,   111,   112,    -1,    -1,    -1,
      -1,    -1,   118,    46,    47,    48,    49,    50,    51,    -1,
      53,    -1,    -1,    56,    57,    58,   106,   107,   108,   109,
     110,   111,   112,    -1,    -1,    -1,    -1,    -1,   118,   106,
     107,   108,   109,   110,   111,   112,    -1,    -1,    -1,    -1,
      -1,   118,    46,    47,    48,    49,    50,    51,    -1,    53,
      -1,    -1,    56,    57,    58,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   106,   107,   108,   109,   110,   111,   112,
      -1,   114,    -1,   116,    46,    47,    48,    49,    50,    51,
      -1,    53,    -1,    -1,    56,    57,    58,    46,    47,    48,
      49,    50,    51,    -1,    53,    -1,    -1,    56,    57,    58,
      -1,    -1,   106,   107,   108,   109,   110,   111,   112,    -1,
     114,    -1,   116,    46,    47,    48,    49,    50,    51,    -1,
      53,    -1,    -1,    56,    57,    58,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   106,   107,   108,   109,   110,   111,
     112,    -1,    -1,    -1,   116,    -1,    -1,   106,   107,   108,
     109,   110,   111,   112,    -1,    -1,    -1,   116,    46,    47,
      48,    49,    50,    51,    -1,    53,    -1,    -1,    56,    57,
      58,    -1,    -1,   106,   107,   108,   109,   110,   111,   112,
      -1,   114,    46,    47,    48,    49,    50,    51,    -1,    53,
      -1,    -1,    56,    57,    58,    46,    47,    48,    49,    50,
      51,    -1,    53,    -1,    -1,    56,    57,    58,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   106,   107,
     108,   109,   110,   111,   112,    -1,   114,    46,    47,    48,
      49,    50,    51,    -1,    53,    -1,    -1,    56,    57,    58,
      -1,    -1,   106,   107,   108,   109,   110,   111,   112,    -1,
     114,    -1,    -1,    -1,    -1,   106,   107,   108,   109,   110,
     111,   112,   113,    46,    47,    48,    49,    50,    51,    -1,
      53,    -1,    -1,    56,    57,    58,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   106,   107,   108,
     109,   110,   111,   112,   113,    46,    47,    48,    49,    50,
      51,    -1,    53,    -1,    -1,    56,    57,    58,    46,    47,
      48,    49,    50,    51,    -1,    53,    -1,    -1,    56,    57,
      58,    -1,    -1,   106,   107,   108,   109,   110,   111,   112,
     113,    46,    47,    48,    49,    50,    51,    -1,    53,    -1,
      -1,    56,    57,    58,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   106,   107,   108,   109,   110,
     111,   112,   113,    -1,    -1,    -1,    -1,    -1,   106,   107,
     108,   109,   110,   111,   112,   113,    46,    47,    48,    49,
      50,    51,    -1,    53,    -1,    -1,    56,    57,    58,    -1,
      -1,   106,   107,   108,   109,   110,   111,   112,   113,    -1,
      -1,    -1,    -1,    46,    47,    48,    49,    50,    51,    -1,
      53,    -1,    -1,    56,    57,    58,    86,    87,    46,    47,
      48,    49,    50,    51,    -1,    53,    -1,    -1,    56,    57,
      58,    -1,    -1,    -1,    -1,    -1,   106,   107,   108,   109,
     110,   111,   112,    86,    87,    46,    47,    48,    49,    50,
      51,    -1,    53,    -1,    -1,    56,    57,    58,    -1,    -1,
      -1,    -1,    -1,   106,   107,   108,   109,   110,   111,   112,
      -1,    -1,    -1,    -1,   102,    -1,    -1,    -1,   106,   107,
     108,   109,   110,   111,   112,    46,    47,    48,    49,    50,
      51,    -1,    53,    -1,    -1,    56,    57,    58,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   106,   107,   108,   109,   110,
     111,   112,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   106,   107,   108,   109,   110,
     111,   112
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_uint8 yystos[] =
{
       0,     6,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    38,
      39,    40,    41,    42,    43,    44,    45,    54,    55,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    76,    77,    78,    79,    80,
      84,    85,    86,    87,    88,    89,    90,    92,    95,   100,
     101,   113,   115,   121,   122,   123,   124,   125,   130,   132,
     136,   137,   138,   139,   143,   145,   146,   147,   149,   152,
     153,   154,   166,   167,     9,    17,    19,    20,    22,    23,
      24,    25,    28,    29,    31,    34,    35,    36,    37,    42,
      43,    44,    45,    88,    89,    90,    91,    95,   131,   132,
     133,     4,     5,     7,     8,    10,    11,    14,    15,    59,
      61,    63,    65,    79,   115,   119,   133,   162,   163,   164,
     168,   171,   185,     1,    35,   113,   133,   134,   135,    12,
      13,    16,    21,    30,    52,    79,    85,   109,   110,   115,
     140,   142,   161,   162,   164,   171,   173,   177,   180,   181,
     188,   189,   190,   193,   164,   171,   190,   133,     1,   113,
     190,    35,   140,   190,    40,    41,    79,   164,   168,   170,
     183,   113,   133,   140,   190,   140,   142,   134,   190,   134,
     133,   113,   138,   133,   190,   190,     0,   123,    48,    98,
     140,   190,    96,    97,    48,   113,   113,   114,   115,   161,
     174,   176,   175,   176,   189,   161,   174,   161,   174,   190,
     190,   190,   190,    73,   133,   190,     4,     5,     7,     8,
     117,   133,   186,   187,   190,   194,   195,    98,   115,    96,
      97,   113,     1,   113,   113,     1,   113,     1,   113,   114,
     174,   174,   174,   190,   190,   189,    67,    68,    69,    70,
      71,    78,   133,   189,   190,   189,   189,   116,   168,   190,
       1,   113,     1,   113,    32,    46,    47,    48,    49,    50,
      51,    53,    56,    57,    58,   106,   107,   108,   109,   110,
     111,   112,   114,   141,   161,   191,   193,   113,     1,   113,
      37,   134,   113,     1,   113,     1,   113,     1,   113,    27,
      54,    55,   133,   190,   133,    38,    48,   144,   144,     1,
     113,     1,   113,    40,     1,   113,     1,   113,     1,   113,
       1,    38,   113,     1,   113,   134,    32,    48,   102,   116,
     190,   116,   165,   195,     1,   113,     6,   190,   190,   133,
     116,   190,    32,    32,    32,    32,    38,    32,    38,    32,
      38,    32,    38,    59,    61,    63,    65,   172,   116,   117,
     117,   117,   117,   118,   117,   114,   118,   118,   114,   165,
     116,   168,   195,     6,   190,   113,   113,   113,   133,    32,
     191,    72,    80,    72,    80,    72,    80,    72,    80,    72,
      80,    32,    32,    86,    87,   191,   114,   113,   113,    30,
     190,   190,   190,   190,   190,   190,   190,   190,   190,   190,
     190,   190,   190,   190,   190,   190,   190,   195,    46,    47,
      48,    49,    50,    51,    53,    56,    57,    58,   106,   107,
     108,   109,   110,   111,   112,   114,   141,   113,     1,   113,
     136,     1,   113,   113,   113,   113,   164,   168,   169,   171,
     164,   169,   164,   169,    26,    48,     1,   113,    32,   190,
     190,   113,     9,    91,   113,   126,   127,   128,   129,   113,
     190,   113,   113,   113,   113,   138,   113,   136,   155,   156,
     157,   113,     1,   113,    74,    76,    83,    84,    85,   184,
     189,   190,   113,   113,   114,   141,   113,    98,    99,   118,
     113,   114,    15,    15,    15,   189,   190,   189,   190,   189,
     190,   189,   190,    26,    32,   182,   190,   190,   190,   190,
     190,   187,   190,   190,   191,   141,    98,    99,   118,    30,
      60,    62,    64,    66,    74,    75,    76,    77,    81,    82,
      83,    84,    85,   178,   179,   189,   178,   189,   189,   114,
     141,   116,   195,   190,   141,   190,   190,   190,   190,   190,
     190,   190,   190,   190,   190,   190,   190,   190,   190,   190,
     190,   190,   195,   113,   113,   137,   158,   159,   160,    19,
     113,   155,   113,     1,   113,   113,     1,   113,   113,     1,
     113,   190,   190,   113,   155,   184,   113,     1,   113,   127,
     131,   133,   129,   113,   155,    94,   157,   113,   155,   189,
     192,   193,   192,   192,   192,    48,   113,   150,   116,   165,
     190,   116,   195,   189,   189,   189,    32,    32,    32,    32,
     189,   114,   141,   116,   165,   190,   190,   182,   182,   182,
     182,   189,   189,   182,    32,   189,   189,   195,   116,   141,
     141,   158,    19,    92,   148,   160,   113,   136,   155,   113,
     113,   113,     1,   113,    18,    38,   155,    93,   113,   113,
     134,    94,   113,   155,     9,    46,    47,    49,    50,    51,
      53,    56,    57,    58,   106,   107,   108,   109,   110,   111,
     112,    32,   190,   103,   104,   113,   151,   118,   141,   189,
     189,   189,   189,   195,   116,   118,   189,   189,   189,   189,
      32,    74,   179,   189,   141,   116,   148,   113,   136,   113,
     158,   113,   155,    38,   190,    93,   113,     1,   113,   113,
       9,   131,   192,   192,   192,   192,   192,   192,   192,   192,
     192,   192,   192,   192,   192,   192,   192,   192,    74,   113,
     195,   117,   155,   105,   116,   141,    74,   116,   158,   148,
     155,    93,   190,     1,   113,   113,   113,   155,   131,   113,
     192,   117,   155,   113,   116,   189,   148,    93,   113,     1,
     113,   113,   155,   155,   113,   155,   113,   113,   155,   155,
      93,   155,    93,    93,   113,    93,   113,   113,   113
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_uint8 yyr1[] =
{
       0,   120,   121,   122,   122,   123,   123,   123,   123,   123,
     123,   124,   124,   125,   125,   126,   126,   127,   127,   128,
     128,   129,   129,   129,   130,   130,   130,   130,   131,   131,
     131,   132,   132,   132,   132,   132,   132,   132,   132,   132,
     132,   132,   132,   132,   132,   132,   132,   132,   132,   132,
     132,   132,   132,   132,   132,   132,   132,   132,   132,   132,
     132,   132,   132,   132,   132,   132,   132,   132,   132,   132,
     132,   132,   132,   132,   132,   132,   132,   132,   132,   132,
     132,   133,   133,   133,   133,   133,   133,   133,   133,   133,
     133,   133,   133,   133,   133,   133,   133,   133,   133,   133,
     133,   134,   134,   134,   135,   135,   136,   136,   137,   137,
     137,   137,   137,   137,   137,   138,   138,   138,   139,   139,
     139,   139,   139,   139,   139,   139,   139,   139,   139,   139,
     139,   139,   139,   139,   139,   139,   139,   139,   139,   139,
     139,   139,   139,   139,   139,   139,   139,   139,   139,   139,
     139,   140,   140,   140,   140,   140,   140,   140,   140,   140,
     140,   141,   141,   142,   142,   142,   142,   142,   143,   143,
     143,   143,   143,   143,   143,   143,   143,   143,   143,   143,
     143,   143,   143,   143,   144,   144,   145,   145,   145,   145,
     145,   145,   146,   146,   146,   147,   147,   147,   147,   148,
     148,   149,   150,   150,   150,   151,   151,   151,   152,   152,
     152,   152,   152,   152,   152,   152,   153,   153,   153,   154,
     155,   155,   156,   156,   157,   157,   158,   158,   159,   159,
     160,   160,   161,   161,   161,   161,   161,   161,   162,   162,
     162,   162,   162,   162,   162,   162,   162,   162,   162,   162,
     162,   163,   163,   164,   164,   164,   164,   165,   165,   166,
     166,   166,   166,   166,   167,   167,   167,   167,   168,   169,
     169,   170,   170,   171,   171,   171,   171,   171,   171,   171,
     171,   171,   171,   171,   171,   171,   171,   171,   171,   172,
     172,   172,   172,   173,   173,   173,   174,   174,   175,   175,
     176,   176,   176,   177,   177,   177,   177,   178,   178,   178,
     178,   178,   179,   180,   180,   180,   180,   180,   180,   180,
     180,   180,   180,   181,   181,   181,   181,   181,   181,   181,
     181,   181,   181,   182,   182,   183,   183,   184,   184,   184,
     184,   184,   184,   185,   185,   185,   186,   186,   186,   187,
     187,   187,   187,   187,   188,   188,   189,   189,   190,   190,
     190,   190,   190,   190,   190,   190,   190,   190,   190,   190,
     190,   190,   190,   190,   190,   190,   190,   191,   191,   191,
     191,   191,   191,   191,   191,   191,   191,   191,   191,   191,
     191,   191,   191,   191,   191,   191,   192,   192,   192,   192,
     192,   192,   192,   192,   192,   192,   192,   192,   192,   192,
     192,   192,   192,   192,   193,   193,   193,   194,   194,   195,
     195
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
       1,     0,     1,     2,     1,     3,     1,     2,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     3,     4,
       3,     4,     3,     4,     3,     4,     3,     4,     3,     4,
       3,     4,     5,     3,     4,     3,     4,     2,     3,     2,
       3,     3,     4,     3,     4,     3,     4,     2,     2,     3,
       3,     0,     2,     4,     3,     5,     2,     4,     6,     5,
       7,     0,     1,     2,     2,     5,     4,     3,     5,     6,
       5,     6,     5,     6,     5,     6,     4,     4,     5,     7,
       5,     5,     5,     5,     1,     1,     3,     4,     3,     4,
       3,     4,     4,     6,     7,     6,     8,     7,     9,     0,
       2,     8,     0,     2,     5,     0,     3,     2,     7,     8,
      11,    12,    12,    13,     9,    10,     4,     6,     7,     2,
       0,     1,     1,     2,     1,     1,     0,     1,     1,     2,
       1,     1,     1,     1,     2,     1,     1,     1,     1,     1,
       1,     1,     3,     5,     6,     8,     3,     3,     2,     1,
       1,     1,     1,     3,     5,     4,     6,     1,     3,     1,
       3,     2,     3,     1,     3,     5,     4,     6,     1,     1,
       1,     1,     1,     5,     2,     5,     2,     5,     2,     2,
       4,     6,     4,     6,     4,     6,     4,     6,     5,     1,
       1,     1,     1,     2,     2,     2,     1,     1,     1,     1,
       2,     4,     6,     4,     4,     1,     1,     1,     1,     5,
       2,     2,     2,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     6,     6,     6,     6,     6,     4,     4,
       4,     4,     6,     1,     1,     2,     4,     1,     2,     5,
       2,     2,     1,     3,     3,     3,     1,     3,     3,     3,
       3,     3,     3,     3,     2,     2,     1,     1,     1,     1,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     1,     1,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     1,     1,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     4,     4,     2,     0,     1,     1,
       3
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
#line 2879 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tSTRING: /* tSTRING  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2885 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tSYMBOL: /* tSYMBOL  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2891 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tENDCLAUSE: /* tENDCLAUSE  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2897 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_script: /* script  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2903 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_scriptpart: /* scriptpart  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2909 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_macro: /* macro  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2915 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_factory: /* factory  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2921 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_method: /* method  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2927 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_methodlistline: /* methodlistline  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2933 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_handler: /* handler  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2939 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_CMDID: /* CMDID  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2945 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_ID: /* ID  */
#line 343 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2951 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmt: /* stmt  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2957 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmt_insideif: /* stmt_insideif  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2963 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtoneliner: /* stmtoneliner  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2969 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_proc: /* proc  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2975 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_asgn: /* asgn  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2981 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_definevars: /* definevars  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2987 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_ifstmt: /* ifstmt  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2993 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_ifelsestmt: /* ifelsestmt  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2999 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_case: /* case  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3005 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_loop: /* loop  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3011 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tell: /* tell  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3017 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_when: /* when  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3023 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtlistline: /* stmtlistline  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3029 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtlistline_insideif: /* stmtlistline_insideif  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3035 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_simpleexpr_nounarymath: /* simpleexpr_nounarymath  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3041 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_primary: /* primary  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3047 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_dotbase: /* dotbase  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3053 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_dotted: /* dotted  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3059 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_cmdbase: /* cmdbase  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3065 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_cmddotted: /* cmddotted  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3071 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_var: /* var  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3077 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_varorchunk: /* varorchunk  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3083 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_varorthe: /* varorthe  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3089 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_chunk: /* chunk  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3095 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_object: /* object  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3101 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_the: /* the  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3107 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_theobj: /* theobj  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3113 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_menu: /* menu  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3119 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_thedatetime: /* thedatetime  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3125 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_thenumberof: /* thenumberof  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3131 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_writablethe: /* writablethe  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3137 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_writabletheobj: /* writabletheobj  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3143 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_list: /* list  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3149 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_proppair: /* proppair  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3155 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_unarymath: /* unarymath  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3161 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_simpleexpr: /* simpleexpr  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3167 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_expr: /* expr  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3173 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_expr_nounarymath: /* expr_nounarymath  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3179 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_expr_noeq: /* expr_noeq  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3185 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_sprite: /* sprite  */
#line 344 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3191 "engines/director/lingo/lingo-gr.cpp"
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
#line 3461 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 3: /* scriptpartlist: scriptpart  */
#line 352 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 3472 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 4: /* scriptpartlist: scriptpartlist scriptpart  */
#line 358 "engines/director/lingo/lingo-gr.y"
                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 3482 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 5: /* scriptpart: '\n'  */
#line 365 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = nullptr; }
#line 3488 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 10: /* scriptpart: tENDCLAUSE endargdef '\n'  */
#line 370 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = nullptr; delete (yyvsp[-2].s); }
#line 3494 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 11: /* macro: tMACRO ID idlist '\n' stmtlist  */
#line 399 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new HandlerNode((yyvsp[-3].s), (yyvsp[-2].idlist), (yyvsp[0].nodelist)); }
#line 3500 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 12: /* macro: tMACRO ID idlist error '\n' stmtlist  */
#line 400 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-4].s), (yyvsp[-3].idlist), (yyvsp[0].nodelist))); }
#line 3506 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 13: /* factory: tFACTORY ID '\n' methodlist  */
#line 405 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FactoryNode((yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 3512 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 14: /* factory: tFACTORY ID error '\n' methodlist  */
#line 406 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new FactoryNode((yyvsp[-3].s), (yyvsp[0].nodelist))); }
#line 3518 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 15: /* method: tMETHOD ID idlist '\n' stmtlist  */
#line 409 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new HandlerNode((yyvsp[-3].s), (yyvsp[-2].idlist), (yyvsp[0].nodelist)); }
#line 3524 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 16: /* method: tMETHOD ID idlist error '\n' stmtlist  */
#line 410 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-4].s), (yyvsp[-3].idlist), (yyvsp[0].nodelist))); }
#line 3530 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 17: /* methodlist: %empty  */
#line 413 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = new NodeList; }
#line 3536 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 19: /* nonemptymethodlist: methodlistline  */
#line 417 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 3547 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 20: /* nonemptymethodlist: nonemptymethodlist methodlistline  */
#line 423 "engines/director/lingo/lingo-gr.y"
                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 3557 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 21: /* methodlistline: '\n'  */
#line 430 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = nullptr; }
#line 3563 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 23: /* methodlistline: tENDCLAUSE endargdef '\n'  */
#line 432 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = nullptr; delete (yyvsp[-2].s); }
#line 3569 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 24: /* handler: tON ID idlist '\n' stmtlist tENDCLAUSE endargdef '\n'  */
#line 437 "engines/director/lingo/lingo-gr.y"
                                                               {	// D3
		(yyval.node) = new HandlerNode((yyvsp[-6].s), (yyvsp[-5].idlist), (yyvsp[-3].nodelist));
		checkEnd((yyvsp[-2].s), (yyvsp[-6].s), false);
		delete (yyvsp[-2].s); }
#line 3578 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 25: /* handler: tON ID idlist error '\n' stmtlist tENDCLAUSE endargdef '\n'  */
#line 441 "engines/director/lingo/lingo-gr.y"
                                                                      {	// D3
		TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-7].s), (yyvsp[-6].idlist), (yyvsp[-3].nodelist)));
		checkEnd((yyvsp[-2].s), (yyvsp[-7].s), false);
		delete (yyvsp[-2].s); }
#line 3587 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 26: /* handler: tON ID idlist '\n' stmtlist  */
#line 445 "engines/director/lingo/lingo-gr.y"
                                      {	// D4. No 'end' clause
		(yyval.node) = new HandlerNode((yyvsp[-3].s), (yyvsp[-2].idlist), (yyvsp[0].nodelist)); }
#line 3594 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 27: /* handler: tON ID idlist error '\n' stmtlist  */
#line 447 "engines/director/lingo/lingo-gr.y"
                                            {	// D4. No 'end' clause
		TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-4].s), (yyvsp[-3].idlist), (yyvsp[0].nodelist))); }
#line 3601 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 29: /* endargdef: ID  */
#line 452 "engines/director/lingo/lingo-gr.y"
                                                        { delete (yyvsp[0].s); }
#line 3607 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 30: /* endargdef: endargdef ',' ID  */
#line 453 "engines/director/lingo/lingo-gr.y"
                                                { delete (yyvsp[0].s); }
#line 3613 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 32: /* CMDID: tABBREVIATED  */
#line 461 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("abbreviated"); }
#line 3619 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 33: /* CMDID: tABBREV  */
#line 462 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("abbrev"); }
#line 3625 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 34: /* CMDID: tABBR  */
#line 463 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("abbr"); }
#line 3631 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 35: /* CMDID: tAFTER  */
#line 464 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("after"); }
#line 3637 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 36: /* CMDID: tBEFORE  */
#line 465 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("before"); }
#line 3643 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 37: /* CMDID: tCAST  */
#line 466 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("cast"); }
#line 3649 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 38: /* CMDID: tCASTLIB  */
#line 467 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("castLib"); }
#line 3655 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 39: /* CMDID: tCHAR  */
#line 468 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("char"); }
#line 3661 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 40: /* CMDID: tCHARS  */
#line 469 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("chars"); }
#line 3667 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 41: /* CMDID: tDATE  */
#line 470 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("date"); }
#line 3673 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 42: /* CMDID: tDELETE  */
#line 471 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("delete"); }
#line 3679 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 43: /* CMDID: tDOWN  */
#line 472 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("down"); }
#line 3685 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 44: /* CMDID: tFIELD  */
#line 473 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("field"); }
#line 3691 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 45: /* CMDID: tFRAME  */
#line 474 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("frame"); }
#line 3697 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 46: /* CMDID: tHILITE  */
#line 475 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("hilite"); }
#line 3703 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 47: /* CMDID: tIN  */
#line 476 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("in"); }
#line 3709 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 48: /* CMDID: tINTERSECTS  */
#line 477 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("intersects"); }
#line 3715 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 49: /* CMDID: tINTO  */
#line 478 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("into"); }
#line 3721 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 50: /* CMDID: tITEM  */
#line 479 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("item"); }
#line 3727 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 51: /* CMDID: tITEMS  */
#line 480 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("items"); }
#line 3733 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 52: /* CMDID: tLAST  */
#line 481 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("last"); }
#line 3739 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 53: /* CMDID: tLINE  */
#line 482 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("line"); }
#line 3745 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 54: /* CMDID: tLINES  */
#line 483 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("lines"); }
#line 3751 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 55: /* CMDID: tLONG  */
#line 484 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("long"); }
#line 3757 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 56: /* CMDID: tMEMBER  */
#line 485 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("member"); }
#line 3763 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 57: /* CMDID: tMENU  */
#line 486 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("menu"); }
#line 3769 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 58: /* CMDID: tMENUITEM  */
#line 487 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("menuItem"); }
#line 3775 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 59: /* CMDID: tMENUITEMS  */
#line 488 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("menuItems"); }
#line 3781 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 60: /* CMDID: tMOVIE  */
#line 489 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("movie"); }
#line 3787 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 61: /* CMDID: tNEXT  */
#line 490 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("next"); }
#line 3793 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 62: /* CMDID: tNUMBER  */
#line 491 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("number"); }
#line 3799 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 63: /* CMDID: tOF  */
#line 492 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("of"); }
#line 3805 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 64: /* CMDID: tPREVIOUS  */
#line 493 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("previous"); }
#line 3811 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 65: /* CMDID: tREPEAT  */
#line 494 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("repeat"); }
#line 3817 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 66: /* CMDID: tSCRIPT  */
#line 495 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("script"); }
#line 3823 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 67: /* CMDID: tASSERTERROR  */
#line 496 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("scummvmAssertError"); }
#line 3829 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 68: /* CMDID: tSHORT  */
#line 497 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("short"); }
#line 3835 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 69: /* CMDID: tSOUND  */
#line 498 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("sound"); }
#line 3841 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 70: /* CMDID: tSPRITE  */
#line 499 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("sprite"); }
#line 3847 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 71: /* CMDID: tTHE  */
#line 500 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("the"); }
#line 3853 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 72: /* CMDID: tTIME  */
#line 501 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("time"); }
#line 3859 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 73: /* CMDID: tTO  */
#line 502 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("to"); }
#line 3865 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 74: /* CMDID: tWHILE  */
#line 503 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("while"); }
#line 3871 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 75: /* CMDID: tWINDOW  */
#line 504 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("window"); }
#line 3877 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 76: /* CMDID: tXTRA  */
#line 505 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("xtra"); }
#line 3883 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 77: /* CMDID: tWITH  */
#line 506 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("with"); }
#line 3889 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 78: /* CMDID: tWITHIN  */
#line 507 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("within"); }
#line 3895 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 79: /* CMDID: tWORD  */
#line 508 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("word"); }
#line 3901 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 80: /* CMDID: tWORDS  */
#line 509 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("words"); }
#line 3907 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 82: /* ID: tELSE  */
#line 513 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("else"); }
#line 3913 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 83: /* ID: tENDCLAUSE  */
#line 514 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("end"); delete (yyvsp[0].s); }
#line 3919 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 84: /* ID: tEXIT  */
#line 515 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("exit"); }
#line 3925 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 85: /* ID: tFACTORY  */
#line 516 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("factory"); }
#line 3931 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 86: /* ID: tGLOBAL  */
#line 517 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("global"); }
#line 3937 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 87: /* ID: tGO  */
#line 518 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("go"); }
#line 3943 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 88: /* ID: tIF  */
#line 519 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("if"); }
#line 3949 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 89: /* ID: tINSTANCE  */
#line 520 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("instance"); }
#line 3955 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 90: /* ID: tMACRO  */
#line 521 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("macro"); }
#line 3961 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 91: /* ID: tMETHOD  */
#line 522 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("method"); }
#line 3967 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 92: /* ID: tON  */
#line 523 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("on"); }
#line 3973 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 93: /* ID: tOPEN  */
#line 524 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("open"); }
#line 3979 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 94: /* ID: tPLAY  */
#line 525 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("play"); }
#line 3985 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 95: /* ID: tPROPERTY  */
#line 526 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("property"); }
#line 3991 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 96: /* ID: tPUT  */
#line 527 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("put"); }
#line 3997 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 97: /* ID: tRETURN  */
#line 528 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("return"); }
#line 4003 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 98: /* ID: tSET  */
#line 529 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("set"); }
#line 4009 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 99: /* ID: tTELL  */
#line 530 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("tell"); }
#line 4015 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 100: /* ID: tTHEN  */
#line 531 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("then"); }
#line 4021 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 101: /* idlist: %empty  */
#line 534 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.idlist) = new IDList; }
#line 4027 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 104: /* nonemptyidlist: ID  */
#line 539 "engines/director/lingo/lingo-gr.y"
                                                                {
		Common::Array<Common::String *> *list = new IDList;
		list->push_back((yyvsp[0].s));
		(yyval.idlist) = list; }
#line 4036 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 105: /* nonemptyidlist: nonemptyidlist ',' ID  */
#line 543 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyvsp[-2].idlist)->push_back((yyvsp[0].s));
		(yyval.idlist) = (yyvsp[-2].idlist); }
#line 4044 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 107: /* stmt: tENDIF '\n'  */
#line 554 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = nullptr; }
#line 4050 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 118: /* proc: CMDID cmdargs '\n'  */
#line 571 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode((yyvsp[-2].s), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4056 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 119: /* proc: CMDID cmdargs error '\n'  */
#line 572 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new CmdNode((yyvsp[-3].s), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4062 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 120: /* proc: tPUT cmdargs '\n'  */
#line 573 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new CmdNode(new Common::String("put"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4068 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 121: /* proc: tPUT cmdargs error '\n'  */
#line 574 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("put"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4074 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 122: /* proc: tGO cmdargs '\n'  */
#line 575 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new CmdNode(new Common::String("go"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4080 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 123: /* proc: tGO cmdargs error '\n'  */
#line 576 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("go"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4086 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 124: /* proc: tGO frameargs '\n'  */
#line 577 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("go"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4092 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 125: /* proc: tGO frameargs error '\n'  */
#line 578 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("go"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4098 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 126: /* proc: tPLAY cmdargs '\n'  */
#line 579 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("play"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4104 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 127: /* proc: tPLAY cmdargs error '\n'  */
#line 580 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("play"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4110 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 128: /* proc: tPLAY frameargs '\n'  */
#line 581 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("play"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4116 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 129: /* proc: tPLAY frameargs error '\n'  */
#line 582 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("play"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4122 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 130: /* proc: tOPEN cmdargs '\n'  */
#line 583 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("open"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4128 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 131: /* proc: tOPEN cmdargs error '\n'  */
#line 584 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("open"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4134 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 132: /* proc: tOPEN expr tWITH expr '\n'  */
#line 585 "engines/director/lingo/lingo-gr.y"
                                                 {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[-1].node));
		(yyval.node) = new CmdNode(new Common::String("open"), args, g_lingo->_compiler->_linenumber - 1); }
#line 4144 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 133: /* proc: tNEXT tREPEAT '\n'  */
#line 590 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new NextRepeatNode(); }
#line 4150 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 134: /* proc: tNEXT tREPEAT error '\n'  */
#line 591 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new NextRepeatNode()); }
#line 4156 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 135: /* proc: tEXIT tREPEAT '\n'  */
#line 592 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new ExitRepeatNode(); }
#line 4162 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 136: /* proc: tEXIT tREPEAT error '\n'  */
#line 593 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new ExitRepeatNode()); }
#line 4168 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 137: /* proc: tEXIT '\n'  */
#line 594 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new ExitNode(); }
#line 4174 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 138: /* proc: tEXIT error '\n'  */
#line 595 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new ExitNode()); }
#line 4180 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 139: /* proc: tRETURN '\n'  */
#line 596 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new ReturnNode(nullptr); }
#line 4186 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 140: /* proc: tRETURN error '\n'  */
#line 597 "engines/director/lingo/lingo-gr.y"
                                                                        {
		if (g_lingo->_compiler->_needOperands) {
			g_lingo->_compiler->_missingOperand = true;
			(yyval.node) = nullptr;
			YYABORT;
		}
		TRIM_GARBAGE((yyval.node), new ReturnNode(nullptr)); }
#line 4198 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 141: /* proc: tRETURN expr '\n'  */
#line 604 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new ReturnNode((yyvsp[-1].node)); }
#line 4204 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 142: /* proc: tRETURN expr error '\n'  */
#line 605 "engines/director/lingo/lingo-gr.y"
                                                                        {
		if (g_lingo->_compiler->_missingOperand) {
			delete (yyvsp[-2].node);
			(yyval.node) = nullptr;
			YYABORT;
		}
		TRIM_GARBAGE((yyval.node), new ReturnNode((yyvsp[-2].node))); }
#line 4216 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 143: /* proc: tDELETE chunk '\n'  */
#line 612 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new DeleteNode((yyvsp[-1].node)); }
#line 4222 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 144: /* proc: tDELETE chunk error '\n'  */
#line 613 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new DeleteNode((yyvsp[-2].node))); }
#line 4228 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 145: /* proc: tHILITE chunk '\n'  */
#line 614 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new HiliteNode((yyvsp[-1].node)); }
#line 4234 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 146: /* proc: tHILITE chunk error '\n'  */
#line 615 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new HiliteNode((yyvsp[-2].node))); }
#line 4240 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 147: /* proc: tASSERTERROR stmtoneliner  */
#line 616 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new AssertErrorNode((yyvsp[0].node)); }
#line 4246 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 148: /* proc: cmddotted '\n'  */
#line 617 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = dotCmd((yyvsp[-1].node)); if (!(yyval.node)) YYABORT; }
#line 4252 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 149: /* proc: tDELETE dotted '\n'  */
#line 618 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new DeleteNode(dotTarget((yyvsp[-1].node))); }
#line 4258 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 150: /* proc: tHILITE dotted '\n'  */
#line 619 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new HiliteNode(dotTarget((yyvsp[-1].node))); }
#line 4264 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 151: /* cmdargs: %empty  */
#line 622 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `cmd`
		(yyval.nodelist) = new NodeList; }
#line 4272 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 152: /* cmdargs: expr trailingcomma  */
#line 625 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `cmd arg` and `cmd(arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-1].node));
		(yyval.nodelist) = args; }
#line 4282 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 153: /* cmdargs: expr ',' nonemptyexprlist trailingcomma  */
#line 630 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `cmd arg, ...)
		(yyvsp[-1].nodelist)->insert_at(0, (yyvsp[-3].node));
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4291 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 154: /* cmdargs: expr expr_nounarymath trailingcomma  */
#line 634 "engines/director/lingo/lingo-gr.y"
                                                                        {
		// This matches `cmd arg arg`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-2].node));
		args->push_back((yyvsp[-1].node));
		(yyval.nodelist) = args; }
#line 4302 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 155: /* cmdargs: expr expr_nounarymath ',' nonemptyexprlist trailingcomma  */
#line 640 "engines/director/lingo/lingo-gr.y"
                                                                                {
		// This matches `cmd arg arg, ...`
		(yyvsp[-1].nodelist)->insert_at(0, (yyvsp[-3].node));
		(yyvsp[-1].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4312 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 156: /* cmdargs: '(' ')'  */
#line 645 "engines/director/lingo/lingo-gr.y"
                                                                        {
		// This matches `cmd()`
		(yyval.nodelist) = new NodeList; }
#line 4320 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 157: /* cmdargs: '(' expr ',' ')'  */
#line 648 "engines/director/lingo/lingo-gr.y"
                           {
		// This matches `cmd(arg,)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-2].node));
		(yyval.nodelist) = args; }
#line 4330 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 158: /* cmdargs: '(' expr ',' nonemptyexprlist trailingcomma ')'  */
#line 653 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `cmd(arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4339 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 159: /* cmdargs: '(' var expr_nounarymath trailingcomma ')'  */
#line 657 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `obj(method arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[-2].node));
		(yyval.nodelist) = args; }
#line 4350 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 160: /* cmdargs: '(' var expr_nounarymath ',' nonemptyexprlist trailingcomma ')'  */
#line 663 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `obj(method arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-5].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4360 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 163: /* frameargs: tFRAME expr  */
#line 676 "engines/director/lingo/lingo-gr.y"
                                                                        {
		// This matches `play frame arg`
		NodeList *args = new NodeList;
		args->push_back(new FrameNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4370 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 164: /* frameargs: tMOVIE expr  */
#line 681 "engines/director/lingo/lingo-gr.y"
                                                                                {
		// This matches `play movie arg`
		NodeList *args = new NodeList;
		args->push_back(new IntNode(1));
		args->push_back(new MovieNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4381 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 165: /* frameargs: tFRAME expr tOF tMOVIE expr  */
#line 687 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `play frame arg of movie arg`
		NodeList *args = new NodeList;
		args->push_back(new FrameNode((yyvsp[-3].node)));
		args->push_back(new MovieNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4392 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 166: /* frameargs: expr tOF tMOVIE expr  */
#line 693 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `play arg of movie arg` (weird but valid)
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back(new MovieNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4403 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 167: /* frameargs: tFRAME expr expr_nounarymath  */
#line 699 "engines/director/lingo/lingo-gr.y"
                                                        {
		// This matches `play frame arg arg` (also weird but valid)
		NodeList *args = new NodeList;
		args->push_back(new FrameNode((yyvsp[-1].node)));
		args->push_back((yyvsp[0].node));
		(yyval.nodelist) = args; }
#line 4414 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 168: /* asgn: tPUT expr tINTO varorchunk '\n'  */
#line 707 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new PutIntoNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4420 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 169: /* asgn: tPUT expr tINTO varorchunk error '\n'  */
#line 708 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new PutIntoNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4426 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 170: /* asgn: tPUT expr tAFTER varorchunk '\n'  */
#line 709 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutAfterNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4432 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 171: /* asgn: tPUT expr tAFTER varorchunk error '\n'  */
#line 710 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new PutAfterNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4438 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 172: /* asgn: tPUT expr tBEFORE varorchunk '\n'  */
#line 711 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutBeforeNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4444 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 173: /* asgn: tPUT expr tBEFORE varorchunk error '\n'  */
#line 712 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new PutBeforeNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4450 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 174: /* asgn: tSET varorthe to expr '\n'  */
#line 713 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new SetNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4456 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 175: /* asgn: tSET varorthe to expr error '\n'  */
#line 714 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new SetNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4462 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 176: /* asgn: CMDID tEQ expr '\n'  */
#line 715 "engines/director/lingo/lingo-gr.y"
                                                        { // D7
		if (g_director->getVersion() >= 700) {
			(yyval.node) = new SetNode(new VarNode((yyvsp[-3].s)), (yyvsp[-1].node));
		} else {
			yyerror("syntax error, unexpected tEQ");
			delete (yyvsp[-1].node);
			TRIM_GARBAGE((yyval.node), new CmdNode((yyvsp[-3].s), new NodeList, g_lingo->_compiler->_linenumber - 1));
		} }
#line 4475 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 177: /* asgn: cmddotted tEQ expr '\n'  */
#line 723 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = dotAssign((yyvsp[-3].node), (yyvsp[-1].node)); if (!(yyval.node)) YYABORT; }
#line 4481 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 178: /* asgn: tCMDTHE ID tEQ expr '\n'  */
#line 724 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SetNode(new TheNode((yyvsp[-3].s)), (yyvsp[-1].node)); }
#line 4487 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 179: /* asgn: tCMDTHE ID tOF writabletheobj tEQ expr '\n'  */
#line 725 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SetNode(new TheOfNode((yyvsp[-5].s), (yyvsp[-3].node)), (yyvsp[-1].node)); }
#line 4493 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 180: /* asgn: tSET dotted to expr '\n'  */
#line 726 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = dotAssign((yyvsp[-3].node), (yyvsp[-1].node)); if (!(yyval.node)) YYABORT; }
#line 4499 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 181: /* asgn: tPUT expr tINTO dotted '\n'  */
#line 727 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutIntoNode((yyvsp[-3].node), dotTarget((yyvsp[-1].node))); }
#line 4505 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 182: /* asgn: tPUT expr tAFTER dotted '\n'  */
#line 728 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutAfterNode((yyvsp[-3].node), dotTarget((yyvsp[-1].node))); }
#line 4511 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 183: /* asgn: tPUT expr tBEFORE dotted '\n'  */
#line 729 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutBeforeNode((yyvsp[-3].node), dotTarget((yyvsp[-1].node))); }
#line 4517 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 186: /* definevars: tGLOBAL idlist '\n'  */
#line 734 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new GlobalNode((yyvsp[-1].idlist)); }
#line 4523 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 187: /* definevars: tGLOBAL idlist error '\n'  */
#line 735 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new GlobalNode((yyvsp[-2].idlist))); }
#line 4529 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 188: /* definevars: tPROPERTY idlist '\n'  */
#line 736 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new PropertyNode((yyvsp[-1].idlist)); }
#line 4535 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 189: /* definevars: tPROPERTY idlist error '\n'  */
#line 737 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new PropertyNode((yyvsp[-2].idlist))); }
#line 4541 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 190: /* definevars: tINSTANCE idlist '\n'  */
#line 738 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new InstanceNode((yyvsp[-1].idlist)); }
#line 4547 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 191: /* definevars: tINSTANCE idlist error '\n'  */
#line 739 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new InstanceNode((yyvsp[-2].idlist))); }
#line 4553 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 192: /* ifstmt: tIF expr tTHEN stmt  */
#line 742 "engines/director/lingo/lingo-gr.y"
                            {
		NodeList *stmtlist = new NodeList;
		stmtlist->push_back((yyvsp[0].node));
		(yyval.node) = new IfStmtNode((yyvsp[-2].node), stmtlist); }
#line 4562 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 193: /* ifstmt: tIF expr tTHEN '\n' stmtlist_insideif endif  */
#line 746 "engines/director/lingo/lingo-gr.y"
                                                      {
		(yyval.node) = new IfStmtNode((yyvsp[-4].node), (yyvsp[-1].nodelist)); }
#line 4569 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 194: /* ifstmt: tIF expr tTHEN error '\n' stmtlist_insideif endif  */
#line 748 "engines/director/lingo/lingo-gr.y"
                                                            {
		TRIM_GARBAGE((yyval.node), new IfStmtNode((yyvsp[-5].node), (yyvsp[-1].nodelist))); }
#line 4576 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 195: /* ifelsestmt: tIF expr tTHEN stmt tELSE stmt  */
#line 752 "engines/director/lingo/lingo-gr.y"
                                                         {
		NodeList *stmtlist1 = new NodeList;
		stmtlist1->push_back((yyvsp[-2].node));
		NodeList *stmtlist2 = new NodeList;
		stmtlist2->push_back((yyvsp[0].node));
		(yyval.node) = new IfElseStmtNode((yyvsp[-4].node), stmtlist1, stmtlist2); }
#line 4587 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 196: /* ifelsestmt: tIF expr tTHEN stmt tELSE '\n' stmtlist_insideif endif  */
#line 758 "engines/director/lingo/lingo-gr.y"
                                                                                   {
		NodeList *stmtlist1 = new NodeList;
		stmtlist1->push_back((yyvsp[-4].node));
		(yyval.node) = new IfElseStmtNode((yyvsp[-6].node), stmtlist1, (yyvsp[-1].nodelist)); }
#line 4596 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 197: /* ifelsestmt: tIF expr tTHEN '\n' stmtlist_insideif tELSE stmt  */
#line 762 "engines/director/lingo/lingo-gr.y"
                                                                             {
		NodeList *stmtlist2 = new NodeList;
		stmtlist2->push_back((yyvsp[0].node));
		(yyval.node) = new IfElseStmtNode((yyvsp[-5].node), (yyvsp[-2].nodelist), stmtlist2); }
#line 4605 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 198: /* ifelsestmt: tIF expr tTHEN '\n' stmtlist_insideif tELSE '\n' stmtlist_insideif endif  */
#line 766 "engines/director/lingo/lingo-gr.y"
                                                                                                         {
		(yyval.node) = new IfElseStmtNode((yyvsp[-7].node), (yyvsp[-4].nodelist), (yyvsp[-1].nodelist)); }
#line 4612 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 199: /* endif: %empty  */
#line 770 "engines/director/lingo/lingo-gr.y"
                        {
		LingoCompiler *compiler = g_lingo->_compiler;
		warning("LingoCompiler::parse: no end if at line %d col %d in %s id: %d",
			compiler->_linenumber, compiler->_colnumber, scriptType2str(compiler->_assemblyContext->_scriptType),
			compiler->_assemblyContext->_id);

		}
#line 4624 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 201: /* case: tCASE expr tCASEOF '\n' caselist otherwise tENDCASE '\n'  */
#line 781 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new CaseNode((yyvsp[-6].node), (yyvsp[-3].branches), (yyvsp[-2].nodelist)); }
#line 4630 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 202: /* caselist: %empty  */
#line 783 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.branches) = new Common::Array<NodeList *>; }
#line 4636 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 203: /* caselist: caselist '\n'  */
#line 784 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.branches) = (yyvsp[-1].branches); }
#line 4642 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 204: /* caselist: caselist tCASELABEL nonemptyexprlist ':' stmtlist  */
#line 785 "engines/director/lingo/lingo-gr.y"
                                                                                {
		(yyvsp[-4].branches)->push_back((yyvsp[-2].nodelist));
		(yyvsp[-4].branches)->push_back((yyvsp[0].nodelist));
		(yyval.branches) = (yyvsp[-4].branches); }
#line 4651 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 205: /* otherwise: %empty  */
#line 791 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = new NodeList; }
#line 4657 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 206: /* otherwise: tOTHERWISE ':' stmtlist  */
#line 792 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = (yyvsp[0].nodelist); }
#line 4663 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 207: /* otherwise: tOTHERWISE stmtlist  */
#line 793 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = (yyvsp[0].nodelist); }
#line 4669 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 208: /* loop: tREPEAT tWHILE expr '\n' stmtlist tENDREPEAT '\n'  */
#line 796 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyval.node) = new RepeatWhileNode((yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4676 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 209: /* loop: tREPEAT tWHILE expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 798 "engines/director/lingo/lingo-gr.y"
                                                                  {
		TRIM_GARBAGE((yyval.node), new RepeatWhileNode((yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4683 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 210: /* loop: tREPEAT tWITH ID tEQ expr tTO expr '\n' stmtlist tENDREPEAT '\n'  */
#line 800 "engines/director/lingo/lingo-gr.y"
                                                                                       {
		(yyval.node) = new RepeatWithToNode((yyvsp[-8].s), (yyvsp[-6].node), false, (yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4690 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 211: /* loop: tREPEAT tWITH ID tEQ expr tTO expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 802 "engines/director/lingo/lingo-gr.y"
                                                                                             {
		TRIM_GARBAGE((yyval.node), new RepeatWithToNode((yyvsp[-9].s), (yyvsp[-7].node), false, (yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4697 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 212: /* loop: tREPEAT tWITH ID tEQ expr tDOWN tTO expr '\n' stmtlist tENDREPEAT '\n'  */
#line 804 "engines/director/lingo/lingo-gr.y"
                                                                                             {
		(yyval.node) = new RepeatWithToNode((yyvsp[-9].s), (yyvsp[-7].node), true, (yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4704 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 213: /* loop: tREPEAT tWITH ID tEQ expr tDOWN tTO expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 806 "engines/director/lingo/lingo-gr.y"
                                                                                                   {
		TRIM_GARBAGE((yyval.node), new RepeatWithToNode((yyvsp[-10].s), (yyvsp[-8].node), true, (yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4711 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 214: /* loop: tREPEAT tWITH ID tIN expr '\n' stmtlist tENDREPEAT '\n'  */
#line 808 "engines/director/lingo/lingo-gr.y"
                                                                  {
		(yyval.node) = new RepeatWithInNode((yyvsp[-6].s), (yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4718 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 215: /* loop: tREPEAT tWITH ID tIN expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 810 "engines/director/lingo/lingo-gr.y"
                                                                        {
		TRIM_GARBAGE((yyval.node), new RepeatWithInNode((yyvsp[-7].s), (yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4725 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 216: /* tell: tTELL expr tTO stmtoneliner  */
#line 814 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *stmtlist = new NodeList;
		stmtlist->push_back((yyvsp[0].node));
		(yyval.node) = new TellNode((yyvsp[-2].node), stmtlist); }
#line 4734 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 217: /* tell: tTELL expr '\n' stmtlist tENDTELL '\n'  */
#line 818 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyval.node) = new TellNode((yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4741 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 218: /* tell: tTELL expr error '\n' stmtlist tENDTELL '\n'  */
#line 820 "engines/director/lingo/lingo-gr.y"
                                                        {
		TRIM_GARBAGE((yyval.node), new TellNode((yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4748 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 219: /* when: tWHEN '\n'  */
#line 824 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new WhenNode((yyvsp[-1].w).eventName, (yyvsp[-1].w).stmt); }
#line 4754 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 220: /* stmtlist: %empty  */
#line 826 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = new NodeList; }
#line 4760 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 222: /* nonemptystmtlist: stmtlistline  */
#line 831 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 4771 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 223: /* nonemptystmtlist: nonemptystmtlist stmtlistline  */
#line 837 "engines/director/lingo/lingo-gr.y"
                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4781 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 224: /* stmtlistline: '\n'  */
#line 844 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = nullptr; }
#line 4787 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 226: /* stmtlist_insideif: %empty  */
#line 848 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.nodelist) = new NodeList; }
#line 4793 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 228: /* nonemptystmtlist_insideif: stmtlistline_insideif  */
#line 853 "engines/director/lingo/lingo-gr.y"
                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 4804 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 229: /* nonemptystmtlist_insideif: nonemptystmtlist_insideif stmtlistline_insideif  */
#line 859 "engines/director/lingo/lingo-gr.y"
                                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4814 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 230: /* stmtlistline_insideif: '\n'  */
#line 866 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = nullptr; }
#line 4820 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 234: /* simpleexpr_nounarymath: tNOT simpleexpr  */
#line 874 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new UnaryOpNode(LC::c_not, (yyvsp[0].node)); }
#line 4826 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 238: /* primary: tINT  */
#line 882 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new IntNode((yyvsp[0].i)); }
#line 4832 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 239: /* primary: tFLOAT  */
#line 883 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new FloatNode((yyvsp[0].f)); }
#line 4838 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 240: /* primary: tSYMBOL  */
#line 884 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new SymbolNode((yyvsp[0].s)); }
#line 4844 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 241: /* primary: tSTRING  */
#line 885 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new StringNode((yyvsp[0].s)); }
#line 4850 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 242: /* primary: ID '(' ')'  */
#line 886 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new FuncNode((yyvsp[-2].s), new NodeList); }
#line 4856 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 243: /* primary: ID '(' nonemptyexprlist trailingcomma ')'  */
#line 887 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new FuncNode((yyvsp[-4].s), (yyvsp[-2].nodelist)); }
#line 4862 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 244: /* primary: ID '(' var expr_nounarymath trailingcomma ')'  */
#line 888 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `obj(method arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[-2].node));
		(yyval.node) = new FuncNode((yyvsp[-5].s), args); }
#line 4873 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 245: /* primary: ID '(' var expr_nounarymath ',' nonemptyexprlist trailingcomma ')'  */
#line 894 "engines/director/lingo/lingo-gr.y"
                                                                                                {
		// This matches `obj(method arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-5].node));
		(yyval.node) = new FuncNode((yyvsp[-7].s), (yyvsp[-2].nodelist)); }
#line 4883 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 246: /* primary: ID tREFPAREN dotargs  */
#line 899 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode((yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 4889 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 247: /* primary: '(' expr ')'  */
#line 900 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = (yyvsp[-1].node); }
#line 4895 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 248: /* primary: tTHE ID  */
#line 901 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheNode((yyvsp[0].s)); }
#line 4901 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 253: /* dotted: dotbase tDOT tVARID  */
#line 913 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotProp((yyvsp[-2].node), (yyvsp[0].s)); }
#line 4907 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 254: /* dotted: dotbase tDOT tVARID tREFPAREN dotargs  */
#line 914 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotMethod((yyvsp[-4].node), (yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 4913 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 255: /* dotted: dotbase tINDEX expr ']'  */
#line 915 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotIndex((yyvsp[-3].node), (yyvsp[-1].node), nullptr); }
#line 4919 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 256: /* dotted: dotbase tINDEX expr tRANGE expr ']'  */
#line 916 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = dotIndex((yyvsp[-5].node), (yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4925 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 257: /* dotargs: ')'  */
#line 919 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.nodelist) = new NodeList; }
#line 4931 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 258: /* dotargs: nonemptyexprlist trailingcomma ')'  */
#line 920 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4937 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 259: /* cmdbase: CMDID  */
#line 924 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new VarNode((yyvsp[0].s)); }
#line 4943 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 260: /* cmdbase: CMDID tREFPAREN dotargs  */
#line 925 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode((yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 4949 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 261: /* cmdbase: tCMDTHE ID  */
#line 926 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNode((yyvsp[0].s)); }
#line 4955 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 262: /* cmdbase: '(' expr ')'  */
#line 927 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = (yyvsp[-1].node); }
#line 4961 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 264: /* cmddotted: cmdbase tDOT tVARID  */
#line 931 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotProp((yyvsp[-2].node), (yyvsp[0].s)); }
#line 4967 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 265: /* cmddotted: cmdbase tDOT tVARID tREFPAREN dotargs  */
#line 932 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotMethod((yyvsp[-4].node), (yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 4973 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 266: /* cmddotted: cmdbase tINDEX expr ']'  */
#line 933 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = dotIndex((yyvsp[-3].node), (yyvsp[-1].node), nullptr); }
#line 4979 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 267: /* cmddotted: cmdbase tINDEX expr tRANGE expr ']'  */
#line 934 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = dotIndex((yyvsp[-5].node), (yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4985 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 268: /* var: ID  */
#line 937 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new VarNode((yyvsp[0].s)); }
#line 4991 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 273: /* chunk: tFIELD simpleexpr tOF tCASTLIB simpleexpr  */
#line 947 "engines/director/lingo/lingo-gr.y"
                                                       {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[0].node));
		(yyval.node) = new FuncNode(new Common::String("field"), args);	}
#line 5001 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 274: /* chunk: tFIELD refargs  */
#line 952 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("field"), (yyvsp[0].nodelist)); }
#line 5007 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 275: /* chunk: tCAST simpleexpr_nounarymath tOF tCASTLIB simpleexpr  */
#line 953 "engines/director/lingo/lingo-gr.y"
                                                                     {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[0].node));
		(yyval.node) = new FuncNode(new Common::String("cast"), args);	}
#line 5017 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 276: /* chunk: tCAST wordargs  */
#line 958 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode(new Common::String("cast"), (yyvsp[0].nodelist)); }
#line 5023 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 277: /* chunk: tMEMBER simpleexpr_nounarymath tOF tCASTLIB simpleexpr  */
#line 959 "engines/director/lingo/lingo-gr.y"
                                                                       {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[0].node));
		(yyval.node) = new FuncNode(new Common::String("member"), args);	}
#line 5033 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 278: /* chunk: tMEMBER wordargs  */
#line 964 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("member"), (yyvsp[0].nodelist)); }
#line 5039 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 279: /* chunk: tCASTLIB wordargs  */
#line 965 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("castLib"), (yyvsp[0].nodelist)); }
#line 5045 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 280: /* chunk: tCHAR expr tOF simpleexpr  */
#line 966 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkChar, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 5052 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 281: /* chunk: tCHAR expr tTO expr tOF simpleexpr  */
#line 968 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkChar, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5059 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 282: /* chunk: tWORD expr tOF simpleexpr  */
#line 970 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkWord, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 5066 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 283: /* chunk: tWORD expr tTO expr tOF simpleexpr  */
#line 972 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkWord, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5073 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 284: /* chunk: tITEM expr tOF simpleexpr  */
#line 974 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkItem, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 5080 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 285: /* chunk: tITEM expr tTO expr tOF simpleexpr  */
#line 976 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkItem, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5087 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 286: /* chunk: tLINE expr tOF simpleexpr  */
#line 978 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkLine, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 5094 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 287: /* chunk: tLINE expr tTO expr tOF simpleexpr  */
#line 980 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkLine, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5101 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 288: /* chunk: tTHE tLAST chunktype inof simpleexpr  */
#line 982 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new TheLastNode((yyvsp[-2].chunktype), (yyvsp[0].node)); }
#line 5107 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 289: /* chunktype: tCHAR  */
#line 985 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.chunktype) = kChunkChar; }
#line 5113 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 290: /* chunktype: tWORD  */
#line 986 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.chunktype) = kChunkWord; }
#line 5119 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 291: /* chunktype: tITEM  */
#line 987 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.chunktype) = kChunkItem; }
#line 5125 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 292: /* chunktype: tLINE  */
#line 988 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.chunktype) = kChunkLine; }
#line 5131 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 293: /* object: tSCRIPT wordargs  */
#line 991 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("script"), (yyvsp[0].nodelist)); }
#line 5137 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 294: /* object: tWINDOW wordargs  */
#line 992 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("window"), (yyvsp[0].nodelist)); }
#line 5143 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 295: /* object: tXTRA wordargs  */
#line 993 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode(new Common::String("xtra"), (yyvsp[0].nodelist)); }
#line 5149 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 296: /* wordargs: simpleexpr_nounarymath  */
#line 998 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[0].node));
		(yyval.nodelist) = args; }
#line 5158 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 298: /* refargs: simpleexpr  */
#line 1005 "engines/director/lingo/lingo-gr.y"
                                                                                {
		// This matches `ref arg` and `ref(arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[0].node));
		(yyval.nodelist) = args; }
#line 5168 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 300: /* parenargs: '(' ')'  */
#line 1013 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `ref()`
		(yyval.nodelist) = new NodeList; }
#line 5176 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 301: /* parenargs: '(' expr ',' ')'  */
#line 1016 "engines/director/lingo/lingo-gr.y"
                           {
		// This matches `ref(arg,)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-2].node));
		(yyval.nodelist) = args; }
#line 5186 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 302: /* parenargs: '(' expr ',' nonemptyexprlist trailingcomma ')'  */
#line 1021 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `ref(arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5195 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 303: /* the: tTHE ID tOF theobj  */
#line 1027 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new TheOfNode((yyvsp[-2].s), (yyvsp[0].node)); }
#line 5201 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 304: /* the: tTHE tNUMBER tOF theobj  */
#line 1028 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheOfNode(new Common::String("number"), (yyvsp[0].node)); }
#line 5207 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 309: /* theobj: tMENUITEM simpleexpr tOF tMENU simpleexpr  */
#line 1035 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new MenuItemNode((yyvsp[-3].node), (yyvsp[0].node)); }
#line 5213 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 310: /* theobj: tSOUND simpleexpr  */
#line 1036 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SoundNode((yyvsp[0].node)); }
#line 5219 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 311: /* theobj: tSPRITE simpleexpr  */
#line 1037 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SpriteNode((yyvsp[0].node)); }
#line 5225 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 312: /* menu: tMENU simpleexpr  */
#line 1040 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new MenuNode((yyvsp[0].node)); }
#line 5231 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 313: /* thedatetime: tTHE tABBREVIATED tDATE  */
#line 1042 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheDate); }
#line 5237 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 314: /* thedatetime: tTHE tABBREVIATED tTIME  */
#line 1043 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheTime); }
#line 5243 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 315: /* thedatetime: tTHE tABBREV tDATE  */
#line 1044 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheDate); }
#line 5249 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 316: /* thedatetime: tTHE tABBREV tTIME  */
#line 1045 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheTime); }
#line 5255 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 317: /* thedatetime: tTHE tABBR tDATE  */
#line 1046 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheDate); }
#line 5261 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 318: /* thedatetime: tTHE tABBR tTIME  */
#line 1047 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheTime); }
#line 5267 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 319: /* thedatetime: tTHE tLONG tDATE  */
#line 1048 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheLong, kTheDate); }
#line 5273 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 320: /* thedatetime: tTHE tLONG tTIME  */
#line 1049 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheLong, kTheTime); }
#line 5279 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 321: /* thedatetime: tTHE tSHORT tDATE  */
#line 1050 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheShort, kTheDate); }
#line 5285 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 322: /* thedatetime: tTHE tSHORT tTIME  */
#line 1051 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheShort, kTheTime); }
#line 5291 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 323: /* thenumberof: tTHE tNUMBER tOF tCHARS inof simpleexpr  */
#line 1055 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfChars, (yyvsp[0].node)); }
#line 5297 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 324: /* thenumberof: tTHE tNUMBER tOF tWORDS inof simpleexpr  */
#line 1056 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfWords, (yyvsp[0].node)); }
#line 5303 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 325: /* thenumberof: tTHE tNUMBER tOF tITEMS inof simpleexpr  */
#line 1057 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfItems, (yyvsp[0].node)); }
#line 5309 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 326: /* thenumberof: tTHE tNUMBER tOF tLINES inof simpleexpr  */
#line 1058 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfLines, (yyvsp[0].node)); }
#line 5315 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 327: /* thenumberof: tTHE tNUMBER tOF tMENUITEMS inof menu  */
#line 1059 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfMenuItems, (yyvsp[0].node)); }
#line 5321 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 328: /* thenumberof: tTHE tNUMBER tOF tMENUS  */
#line 1060 "engines/director/lingo/lingo-gr.y"
                                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfMenus, nullptr); }
#line 5327 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 329: /* thenumberof: tTHE tNUMBER tOF tXTRAS  */
#line 1061 "engines/director/lingo/lingo-gr.y"
                                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfXtras, nullptr); }
#line 5333 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 330: /* thenumberof: tTHE tNUMBER tOF tCASTLIBS  */
#line 1062 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheNumberOfNode(kNumberOfCastlibs, nullptr); }
#line 5339 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 331: /* thenumberof: tTHE tNUMBER tOF tMEMBERS  */
#line 1063 "engines/director/lingo/lingo-gr.y"
                                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfMembers, nullptr); }
#line 5345 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 332: /* thenumberof: tTHE tNUMBER tOF tMEMBERS tOF simpleexpr  */
#line 1064 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfMembers, (yyvsp[0].node)); }
#line 5351 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 335: /* writablethe: tTHE ID  */
#line 1069 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNode((yyvsp[0].s)); }
#line 5357 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 336: /* writablethe: tTHE ID tOF writabletheobj  */
#line 1070 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new TheOfNode((yyvsp[-2].s), (yyvsp[0].node)); }
#line 5363 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 338: /* writabletheobj: tMENU expr_noeq  */
#line 1074 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new MenuNode((yyvsp[0].node)); }
#line 5369 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 339: /* writabletheobj: tMENUITEM expr_noeq tOF tMENU expr_noeq  */
#line 1075 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new MenuItemNode((yyvsp[-3].node), (yyvsp[0].node)); }
#line 5375 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 340: /* writabletheobj: tSOUND expr_noeq  */
#line 1076 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SoundNode((yyvsp[0].node)); }
#line 5381 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 341: /* writabletheobj: tSPRITE expr_noeq  */
#line 1077 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SpriteNode((yyvsp[0].node)); }
#line 5387 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 342: /* writabletheobj: tMEMBERS  */
#line 1078 "engines/director/lingo/lingo-gr.y"
                                                                        { (yyval.node) = new VarNode(new Common::String("castMembers")); }
#line 5393 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 343: /* list: '[' exprlist ']'  */
#line 1081 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new ListNode((yyvsp[-1].nodelist)); }
#line 5399 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 344: /* list: '[' ':' ']'  */
#line 1082 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropListNode(new NodeList); }
#line 5405 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 345: /* list: '[' proplist ']'  */
#line 1083 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropListNode((yyvsp[-1].nodelist)); }
#line 5411 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 346: /* proplist: proppair  */
#line 1089 "engines/director/lingo/lingo-gr.y"
                                                        {
		NodeList *list = new NodeList;
		list->push_back((yyvsp[0].node));
		(yyval.nodelist) = list; }
#line 5420 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 347: /* proplist: proplist ',' proppair  */
#line 1093 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5428 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 348: /* proplist: proplist ',' expr  */
#line 1096 "engines/director/lingo/lingo-gr.y"
                                        {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5436 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 349: /* proppair: tSYMBOL ':' expr  */
#line 1101 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new PropPairNode(new SymbolNode((yyvsp[-2].s)), (yyvsp[0].node)); }
#line 5442 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 350: /* proppair: ID ':' expr  */
#line 1102 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropPairNode(new SymbolNode((yyvsp[-2].s)), (yyvsp[0].node)); }
#line 5448 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 351: /* proppair: tSTRING ':' expr  */
#line 1103 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropPairNode(new StringNode((yyvsp[-2].s)), (yyvsp[0].node)); }
#line 5454 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 352: /* proppair: tINT ':' expr  */
#line 1104 "engines/director/lingo/lingo-gr.y"
                                    { (yyval.node) = new PropPairNode(new IntNode((yyvsp[-2].i)), (yyvsp[0].node)); }
#line 5460 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 353: /* proppair: tFLOAT ':' expr  */
#line 1105 "engines/director/lingo/lingo-gr.y"
                                    { (yyval.node) = new PropPairNode(new FloatNode((yyvsp[-2].f)), (yyvsp[0].node)); }
#line 5466 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 354: /* unarymath: '+' simpleexpr  */
#line 1108 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = (yyvsp[0].node); }
#line 5472 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 355: /* unarymath: '-' simpleexpr  */
#line 1109 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new UnaryOpNode(LC::c_negate, (yyvsp[0].node)); }
#line 5478 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 360: /* expr: expr '+' expr  */
#line 1119 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_add, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5484 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 361: /* expr: expr '-' expr  */
#line 1120 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_sub, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5490 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 362: /* expr: expr '*' expr  */
#line 1121 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_mul, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5496 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 363: /* expr: expr '/' expr  */
#line 1122 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_div, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5502 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 364: /* expr: expr tMOD expr  */
#line 1123 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_mod, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5508 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 365: /* expr: expr '>' expr  */
#line 1124 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_gt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5514 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 366: /* expr: expr '<' expr  */
#line 1125 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_lt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5520 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 367: /* expr: expr tEQ expr  */
#line 1126 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_eq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5526 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 368: /* expr: expr tNEQ expr  */
#line 1127 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_neq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5532 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 369: /* expr: expr tGE expr  */
#line 1128 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_ge, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5538 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 370: /* expr: expr tLE expr  */
#line 1129 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_le, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5544 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 371: /* expr: expr tAND expr  */
#line 1130 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_and, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5550 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 372: /* expr: expr tOR expr  */
#line 1131 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_or, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5556 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 373: /* expr: expr '&' expr  */
#line 1132 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_ampersand, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5562 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 374: /* expr: expr tCONCAT expr  */
#line 1133 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_concat, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5568 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 375: /* expr: expr tCONTAINS expr  */
#line 1134 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_contains, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5574 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 376: /* expr: expr tSTARTS expr  */
#line 1135 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_starts, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5580 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 379: /* expr_nounarymath: expr_nounarymath '+' expr  */
#line 1144 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_add, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5586 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 380: /* expr_nounarymath: expr_nounarymath '-' expr  */
#line 1145 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_sub, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5592 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 381: /* expr_nounarymath: expr_nounarymath '*' expr  */
#line 1146 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mul, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5598 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 382: /* expr_nounarymath: expr_nounarymath '/' expr  */
#line 1147 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_div, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5604 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 383: /* expr_nounarymath: expr_nounarymath tMOD expr  */
#line 1148 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mod, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5610 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 384: /* expr_nounarymath: expr_nounarymath '>' expr  */
#line 1149 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_gt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5616 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 385: /* expr_nounarymath: expr_nounarymath '<' expr  */
#line 1150 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_lt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5622 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 386: /* expr_nounarymath: expr_nounarymath tEQ expr  */
#line 1151 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_eq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5628 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 387: /* expr_nounarymath: expr_nounarymath tNEQ expr  */
#line 1152 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_neq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5634 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 388: /* expr_nounarymath: expr_nounarymath tGE expr  */
#line 1153 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ge, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5640 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 389: /* expr_nounarymath: expr_nounarymath tLE expr  */
#line 1154 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_le, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5646 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 390: /* expr_nounarymath: expr_nounarymath tAND expr  */
#line 1155 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_and, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5652 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 391: /* expr_nounarymath: expr_nounarymath tOR expr  */
#line 1156 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_or, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5658 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 392: /* expr_nounarymath: expr_nounarymath '&' expr  */
#line 1157 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ampersand, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5664 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 393: /* expr_nounarymath: expr_nounarymath tCONCAT expr  */
#line 1158 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_concat, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5670 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 394: /* expr_nounarymath: expr_nounarymath tCONTAINS expr  */
#line 1159 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_contains, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5676 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 395: /* expr_nounarymath: expr_nounarymath tSTARTS expr  */
#line 1160 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_starts, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5682 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 398: /* expr_noeq: expr_noeq '+' expr_noeq  */
#line 1165 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_add, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5688 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 399: /* expr_noeq: expr_noeq '-' expr_noeq  */
#line 1166 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_sub, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5694 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 400: /* expr_noeq: expr_noeq '*' expr_noeq  */
#line 1167 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mul, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5700 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 401: /* expr_noeq: expr_noeq '/' expr_noeq  */
#line 1168 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_div, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5706 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 402: /* expr_noeq: expr_noeq tMOD expr_noeq  */
#line 1169 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mod, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5712 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 403: /* expr_noeq: expr_noeq '>' expr_noeq  */
#line 1170 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_gt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5718 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 404: /* expr_noeq: expr_noeq '<' expr_noeq  */
#line 1171 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_lt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5724 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 405: /* expr_noeq: expr_noeq tNEQ expr_noeq  */
#line 1172 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_neq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5730 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 406: /* expr_noeq: expr_noeq tGE expr_noeq  */
#line 1173 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ge, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5736 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 407: /* expr_noeq: expr_noeq tLE expr_noeq  */
#line 1174 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_le, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5742 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 408: /* expr_noeq: expr_noeq tAND expr_noeq  */
#line 1175 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_and, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5748 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 409: /* expr_noeq: expr_noeq tOR expr_noeq  */
#line 1176 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_or, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5754 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 410: /* expr_noeq: expr_noeq '&' expr_noeq  */
#line 1177 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ampersand, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5760 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 411: /* expr_noeq: expr_noeq tCONCAT expr_noeq  */
#line 1178 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_concat, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5766 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 412: /* expr_noeq: expr_noeq tCONTAINS expr_noeq  */
#line 1179 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_contains, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5772 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 413: /* expr_noeq: expr_noeq tSTARTS expr_noeq  */
#line 1180 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_starts, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5778 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 414: /* sprite: tSPRITE expr tINTERSECTS simpleexpr  */
#line 1183 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new IntersectsNode((yyvsp[-2].node), (yyvsp[0].node)); }
#line 5784 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 415: /* sprite: tSPRITE expr tWITHIN simpleexpr  */
#line 1184 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new WithinNode((yyvsp[-2].node), (yyvsp[0].node)); }
#line 5790 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 416: /* sprite: tSPRITE simpleexpr  */
#line 1186 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new SpriteNode((yyvsp[0].node)); }
#line 5796 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 417: /* exprlist: %empty  */
#line 1189 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.nodelist) = new NodeList; }
#line 5802 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 419: /* nonemptyexprlist: expr  */
#line 1193 "engines/director/lingo/lingo-gr.y"
                                                        {
		NodeList *list = new NodeList;
		list->push_back((yyvsp[0].node));
		(yyval.nodelist) = list; }
#line 5811 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 420: /* nonemptyexprlist: nonemptyexprlist ',' expr  */
#line 1197 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5819 "engines/director/lingo/lingo-gr.cpp"
    break;


#line 5823 "engines/director/lingo/lingo-gr.cpp"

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

#line 1202 "engines/director/lingo/lingo-gr.y"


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
