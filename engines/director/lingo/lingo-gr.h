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

#ifndef YY_YY_ENGINES_DIRECTOR_LINGO_LINGO_GR_H_INCLUDED
# define YY_YY_ENGINES_DIRECTOR_LINGO_LINGO_GR_H_INCLUDED
/* Debug traces.  */
#ifndef YYDEBUG
# define YYDEBUG 1
#endif
#if YYDEBUG
extern int yydebug;
#endif

/* Token kinds.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
  enum yytokentype
  {
    YYEMPTY = -2,
    YYEOF = 0,                     /* "end of file"  */
    YYerror = 256,                 /* error  */
    YYUNDEF = 257,                 /* "invalid token"  */
    tUNARY = 258,                  /* tUNARY  */
    tINT = 259,                    /* tINT  */
    tFLOAT = 260,                  /* tFLOAT  */
    tVARID = 261,                  /* tVARID  */
    tSTRING = 262,                 /* tSTRING  */
    tSYMBOL = 263,                 /* tSYMBOL  */
    tENDCLAUSE = 264,              /* tENDCLAUSE  */
    tCAST = 265,                   /* tCAST  */
    tFIELD = 266,                  /* tFIELD  */
    tSCRIPT = 267,                 /* tSCRIPT  */
    tWINDOW = 268,                 /* tWINDOW  */
    tMEMBER = 269,                 /* tMEMBER  */
    tCASTLIB = 270,                /* tCASTLIB  */
    tXTRA = 271,                   /* tXTRA  */
    tDELETE = 272,                 /* tDELETE  */
    tDOWN = 273,                   /* tDOWN  */
    tELSE = 274,                   /* tELSE  */
    tEXIT = 275,                   /* tEXIT  */
    tFRAME = 276,                  /* tFRAME  */
    tGLOBAL = 277,                 /* tGLOBAL  */
    tGO = 278,                     /* tGO  */
    tHILITE = 279,                 /* tHILITE  */
    tIF = 280,                     /* tIF  */
    tIN = 281,                     /* tIN  */
    tINTO = 282,                   /* tINTO  */
    tMACRO = 283,                  /* tMACRO  */
    tRETURN = 284,                 /* tRETURN  */
    tMOVIE = 285,                  /* tMOVIE  */
    tNEXT = 286,                   /* tNEXT  */
    tOF = 287,                     /* tOF  */
    tPREVIOUS = 288,               /* tPREVIOUS  */
    tPUT = 289,                    /* tPUT  */
    tREPEAT = 290,                 /* tREPEAT  */
    tSET = 291,                    /* tSET  */
    tTHEN = 292,                   /* tTHEN  */
    tTO = 293,                     /* tTO  */
    tWHEN = 294,                   /* tWHEN  */
    tWITH = 295,                   /* tWITH  */
    tWHILE = 296,                  /* tWHILE  */
    tFACTORY = 297,                /* tFACTORY  */
    tOPEN = 298,                   /* tOPEN  */
    tPLAY = 299,                   /* tPLAY  */
    tINSTANCE = 300,               /* tINSTANCE  */
    tGE = 301,                     /* tGE  */
    tLE = 302,                     /* tLE  */
    tEQ = 303,                     /* tEQ  */
    tNEQ = 304,                    /* tNEQ  */
    tAND = 305,                    /* tAND  */
    tOR = 306,                     /* tOR  */
    tNOT = 307,                    /* tNOT  */
    tMOD = 308,                    /* tMOD  */
    tAFTER = 309,                  /* tAFTER  */
    tBEFORE = 310,                 /* tBEFORE  */
    tCONCAT = 311,                 /* tCONCAT  */
    tCONTAINS = 312,               /* tCONTAINS  */
    tSTARTS = 313,                 /* tSTARTS  */
    tCHAR = 314,                   /* tCHAR  */
    tCHARS = 315,                  /* tCHARS  */
    tITEM = 316,                   /* tITEM  */
    tITEMS = 317,                  /* tITEMS  */
    tLINE = 318,                   /* tLINE  */
    tLINES = 319,                  /* tLINES  */
    tWORD = 320,                   /* tWORD  */
    tWORDS = 321,                  /* tWORDS  */
    tABBREVIATED = 322,            /* tABBREVIATED  */
    tABBREV = 323,                 /* tABBREV  */
    tABBR = 324,                   /* tABBR  */
    tLONG = 325,                   /* tLONG  */
    tSHORT = 326,                  /* tSHORT  */
    tDATE = 327,                   /* tDATE  */
    tLAST = 328,                   /* tLAST  */
    tMENU = 329,                   /* tMENU  */
    tMENUS = 330,                  /* tMENUS  */
    tMENUITEM = 331,               /* tMENUITEM  */
    tMENUITEMS = 332,              /* tMENUITEMS  */
    tNUMBER = 333,                 /* tNUMBER  */
    tTHE = 334,                    /* tTHE  */
    tTIME = 335,                   /* tTIME  */
    tXTRAS = 336,                  /* tXTRAS  */
    tCASTLIBS = 337,               /* tCASTLIBS  */
    tMEMBERS = 338,                /* tMEMBERS  */
    tSOUND = 339,                  /* tSOUND  */
    tSPRITE = 340,                 /* tSPRITE  */
    tINTERSECTS = 341,             /* tINTERSECTS  */
    tWITHIN = 342,                 /* tWITHIN  */
    tTELL = 343,                   /* tTELL  */
    tPROPERTY = 344,               /* tPROPERTY  */
    tON = 345,                     /* tON  */
    tMETHOD = 346,                 /* tMETHOD  */
    tENDIF = 347,                  /* tENDIF  */
    tENDREPEAT = 348,              /* tENDREPEAT  */
    tENDTELL = 349,                /* tENDTELL  */
    tASSERTERROR = 350,            /* tASSERTERROR  */
    tDOT = 351,                    /* tDOT  */
    tINDEX = 352,                  /* tINDEX  */
    tREFPAREN = 353,               /* tREFPAREN  */
    tRANGE = 354,                  /* tRANGE  */
    tCMDTHE = 355,                 /* tCMDTHE  */
    tCASE = 356,                   /* tCASE  */
    tCASEOF = 357,                 /* tCASEOF  */
    tCASELABEL = 358,              /* tCASELABEL  */
    tOTHERWISE = 359,              /* tOTHERWISE  */
    tENDCASE = 360                 /* tENDCASE  */
  };
  typedef enum yytokentype yytoken_kind_t;
#endif

/* Value type.  */
#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
union YYSTYPE
{
#line 252 "engines/director/lingo/lingo-gr.y"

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

#line 185 "engines/director/lingo/lingo-gr.h"

};
typedef union YYSTYPE YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define YYSTYPE_IS_DECLARED 1
#endif


extern YYSTYPE yylval;


int yyparse (void);


#endif /* !YY_YY_ENGINES_DIRECTOR_LINGO_LINGO_GR_H_INCLUDED  */
