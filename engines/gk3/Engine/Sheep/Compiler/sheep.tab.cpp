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
#define YYPURE 2

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1

/* "%code top" blocks.  */
#line 56 "engines/gk3/Engine/Sheep/Compiler/sheep.y"

#define FORBIDDEN_SYMBOL_EXCEPTION_FILE
#define FORBIDDEN_SYMBOL_EXCEPTION_fprintf
#define FORBIDDEN_SYMBOL_EXCEPTION_fwrite
#define FORBIDDEN_SYMBOL_EXCEPTION_fread
#define FORBIDDEN_SYMBOL_EXCEPTION_stdin
#define FORBIDDEN_SYMBOL_EXCEPTION_stdout
#define FORBIDDEN_SYMBOL_EXCEPTION_stderr
#define FORBIDDEN_SYMBOL_EXCEPTION_exit
#define FORBIDDEN_SYMBOL_EXCEPTION_getc

#line 80 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
/* Substitute the type names.  */
#define YYSTYPE         SHEEPSTYPE
#define YYLTYPE         SHEEPLTYPE
/* Substitute the variable and function names.  */
#define yyparse         sheepparse
#define yylex           sheeplex
#define yyerror         sheeperror
#define yydebug         sheepdebug
#define yynerrs         sheepnerrs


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

#include "sheep.tab.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_CODE = 3,                       /* CODE  */
  YYSYMBOL_SYMBOLS = 4,                    /* SYMBOLS  */
  YYSYMBOL_IF = 5,                         /* IF  */
  YYSYMBOL_ELSE = 6,                       /* ELSE  */
  YYSYMBOL_GOTO = 7,                       /* GOTO  */
  YYSYMBOL_RETURN = 8,                     /* RETURN  */
  YYSYMBOL_COMMA = 9,                      /* ","  */
  YYSYMBOL_COLON = 10,                     /* ":"  */
  YYSYMBOL_SEMICOLON = 11,                 /* ";"  */
  YYSYMBOL_OPENPAREN = 12,                 /* "("  */
  YYSYMBOL_CLOSEPAREN = 13,                /* ")"  */
  YYSYMBOL_OPENBRACKET = 14,               /* "{"  */
  YYSYMBOL_CLOSEBRACKET = 15,              /* "}"  */
  YYSYMBOL_DOLLAR = 16,                    /* DOLLAR  */
  YYSYMBOL_QUOTE = 17,                     /* QUOTE  */
  YYSYMBOL_WAIT = 18,                      /* "wait"  */
  YYSYMBOL_YIELD = 19,                     /* YIELD  */
  YYSYMBOL_EXPORT = 20,                    /* EXPORT  */
  YYSYMBOL_BREAKPOINT = 21,                /* BREAKPOINT  */
  YYSYMBOL_SITNSPIN = 22,                  /* SITNSPIN  */
  YYSYMBOL_INTVAR = 23,                    /* INTVAR  */
  YYSYMBOL_FLOATVAR = 24,                  /* FLOATVAR  */
  YYSYMBOL_STRINGVAR = 25,                 /* STRINGVAR  */
  YYSYMBOL_INT = 26,                       /* INT  */
  YYSYMBOL_FLOAT = 27,                     /* FLOAT  */
  YYSYMBOL_STRING = 28,                    /* STRING  */
  YYSYMBOL_USERID = 29,                    /* USERID  */
  YYSYMBOL_SYSID = 30,                     /* SYSID  */
  YYSYMBOL_ASSIGN = 31,                    /* ASSIGN  */
  YYSYMBOL_OR = 32,                        /* OR  */
  YYSYMBOL_AND = 33,                       /* AND  */
  YYSYMBOL_EQUAL = 34,                     /* EQUAL  */
  YYSYMBOL_NOTEQUAL = 35,                  /* NOTEQUAL  */
  YYSYMBOL_LT = 36,                        /* LT  */
  YYSYMBOL_LTE = 37,                       /* LTE  */
  YYSYMBOL_GT = 38,                        /* GT  */
  YYSYMBOL_GTE = 39,                       /* GTE  */
  YYSYMBOL_PLUS = 40,                      /* PLUS  */
  YYSYMBOL_MINUS = 41,                     /* MINUS  */
  YYSYMBOL_MULTIPLY = 42,                  /* MULTIPLY  */
  YYSYMBOL_DIVIDE = 43,                    /* DIVIDE  */
  YYSYMBOL_MOD = 44,                       /* MOD  */
  YYSYMBOL_NOT = 45,                       /* NOT  */
  YYSYMBOL_NEGATE = 46,                    /* NEGATE  */
  YYSYMBOL_YYACCEPT = 47,                  /* $accept  */
  YYSYMBOL_script = 48,                    /* script  */
  YYSYMBOL_symbols_section = 49,           /* symbols_section  */
  YYSYMBOL_50_1 = 50,                      /* $@1  */
  YYSYMBOL_symbol_decls = 51,              /* symbol_decls  */
  YYSYMBOL_symbol_decl = 52,               /* symbol_decl  */
  YYSYMBOL_symbol_decl_int = 53,           /* symbol_decl_int  */
  YYSYMBOL_symbol_decl_float = 54,         /* symbol_decl_float  */
  YYSYMBOL_symbol_decl_string = 55,        /* symbol_decl_string  */
  YYSYMBOL_code_section = 56,              /* code_section  */
  YYSYMBOL_57_2 = 57,                      /* $@2  */
  YYSYMBOL_functions = 58,                 /* functions  */
  YYSYMBOL_function = 59,                  /* function  */
  YYSYMBOL_60_3 = 60,                      /* $@3  */
  YYSYMBOL_statements = 61,                /* statements  */
  YYSYMBOL_statement = 62,                 /* statement  */
  YYSYMBOL_63_4 = 63,                      /* $@4  */
  YYSYMBOL_64_5 = 64,                      /* $@5  */
  YYSYMBOL_65_6 = 65,                      /* $@6  */
  YYSYMBOL_statements_block = 66,          /* statements_block  */
  YYSYMBOL_expr = 67,                      /* expr  */
  YYSYMBOL_sysfunc_call = 68,              /* sysfunc_call  */
  YYSYMBOL_sysfunc_call_args = 69,         /* sysfunc_call_args  */
  YYSYMBOL_if_else_block = 70,             /* if_else_block  */
  YYSYMBOL_if_statement = 71,              /* if_statement  */
  YYSYMBOL_72_7 = 72,                      /* $@7  */
  YYSYMBOL_else_statement = 73,            /* else_statement  */
  YYSYMBOL_74_8 = 74                       /* $@8  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;



/* Unqualified %code blocks.  */
#line 134 "engines/gk3/Engine/Sheep/Compiler/sheep.y"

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

#line 222 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"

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
typedef yytype_uint8 yy_state_t;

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
         || (defined SHEEPLTYPE_IS_TRIVIAL && SHEEPLTYPE_IS_TRIVIAL \
             && defined SHEEPSTYPE_IS_TRIVIAL && SHEEPSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
  YYLTYPE yyls_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE) \
             + YYSIZEOF (YYLTYPE)) \
      + 2 * YYSTACK_GAP_MAXIMUM)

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
#define YYFINAL  10
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   252

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  47
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  28
/* YYNRULES -- Number of rules.  */
#define YYNRULES  82
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  146

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   301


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
      45,    46
};

#if SHEEPDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   246,   246,   247,   248,   249,   250,   255,   255,   258,
     259,   265,   266,   267,   270,   271,   272,   273,   276,   277,
     278,   279,   282,   283,   284,   285,   291,   291,   295,   296,
     301,   301,   305,   306,   310,   311,   312,   313,   314,   315,
     316,   317,   318,   318,   319,   319,   320,   321,   322,   322,
     326,   330,   331,   332,   333,   334,   336,   337,   338,   339,
     340,   341,   343,   344,   345,   346,   347,   348,   349,   350,
     351,   353,   358,   362,   363,   364,   367,   368,   371,   371,
     374,   374,   375
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if 1
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "\"end of file\"", "error", "\"invalid token\"", "CODE", "SYMBOLS",
  "IF", "ELSE", "GOTO", "RETURN", "\",\"", "\":\"", "\";\"", "\"(\"",
  "\")\"", "\"{\"", "\"}\"", "DOLLAR", "QUOTE", "\"wait\"", "YIELD",
  "EXPORT", "BREAKPOINT", "SITNSPIN", "INTVAR", "FLOATVAR", "STRINGVAR",
  "INT", "FLOAT", "STRING", "USERID", "SYSID", "ASSIGN", "OR", "AND",
  "EQUAL", "NOTEQUAL", "LT", "LTE", "GT", "GTE", "PLUS", "MINUS",
  "MULTIPLY", "DIVIDE", "MOD", "NOT", "NEGATE", "$accept", "script",
  "symbols_section", "$@1", "symbol_decls", "symbol_decl",
  "symbol_decl_int", "symbol_decl_float", "symbol_decl_string",
  "code_section", "$@2", "functions", "function", "$@3", "statements",
  "statement", "$@4", "$@5", "$@6", "statements_block", "expr",
  "sysfunc_call", "sysfunc_call_args", "if_else_block", "if_statement",
  "$@7", "else_statement", "$@8", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-112)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-45)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
       4,    -8,     7,  -112,    10,    24,  -112,  -112,  -112,     8,
    -112,  -112,  -112,  -112,    -1,    20,  -112,    57,  -112,  -112,
       0,    41,    44,  -112,  -112,  -112,    -6,    46,    57,    57,
    -112,    54,  -112,   176,  -112,   -12,    65,    55,  -112,  -112,
     150,    49,  -112,    35,    67,  -112,  -112,  -112,    57,    57,
    -112,  -112,    70,  -112,    85,    57,    57,    57,    57,    57,
      57,    57,    57,    57,    57,    57,    57,    57,  -112,    80,
    -112,  -112,    77,    84,    95,  -112,  -112,  -112,  -112,  -112,
    -112,   118,   176,    -4,    57,    54,  -112,   188,   199,   130,
     130,   137,   137,   137,   137,    30,    30,  -112,  -112,  -112,
      96,    86,    87,    94,    88,    97,   101,    93,  -112,    57,
    -112,   163,  -112,   102,  -112,   106,   107,  -112,   108,   113,
    -112,   115,   146,  -112,  -112,   176,  -112,  -112,   230,  -112,
     214,  -112,   215,  -112,   216,   102,  -112,   222,   117,   221,
    -112,   119,  -112,  -112,  -112,  -112
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int8 yydefact[] =
{
       2,     0,     0,    32,     0,     3,     4,    26,     7,    48,
       1,     5,    28,     9,     0,     0,    47,     0,    32,     6,
      42,     0,     0,    53,    54,    55,    52,     0,     0,     0,
      33,     0,    46,    35,    51,     0,     0,     0,    36,    52,
       0,    48,    41,     0,     0,    37,    38,    40,     0,    73,
      70,    61,     0,    49,    76,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    27,     0,
      29,     8,     0,     0,     0,    10,    39,    71,    50,    43,
      32,     0,    74,     0,     0,    80,    77,    68,    69,    66,
      67,    62,    64,    63,    65,    56,    57,    58,    59,    60,
       0,    14,     0,    18,     0,    22,     0,    48,    34,     0,
      72,     0,    82,     0,    30,     0,     0,    11,     0,     0,
      12,     0,     0,    13,    45,    75,    78,    81,     0,    15,
      16,    19,    20,    23,    24,     0,    32,     0,     0,     0,
      79,    48,    17,    21,    25,    31
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -112,  -112,  -112,  -112,  -112,  -112,  -112,  -112,  -112,   245,
    -112,  -112,  -112,  -112,   -18,  -112,  -112,  -112,  -112,  -111,
     -16,   208,  -112,   167,  -112,  -112,  -112,  -112
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_uint8 yydefgoto[] =
{
       0,     4,     5,    13,    36,    75,   102,   104,   106,     6,
      12,    35,    70,   128,     9,    30,    43,    44,    31,    32,
      33,    34,    83,    53,    54,   135,    86,   113
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      41,    40,   127,    68,    47,   109,     7,     1,     2,   110,
      10,    42,    50,    51,   -44,    14,    15,    69,     3,    16,
      17,     8,    18,    19,   140,    48,    20,     1,    37,    21,
      22,    38,    81,    82,    23,    24,    25,    26,    27,    87,
      88,    89,    90,    91,    92,    93,    94,    95,    96,    97,
      98,    99,    45,    28,    29,    46,    14,    15,    49,    52,
      16,    17,   107,    18,    78,    27,    76,    20,   111,    17,
      21,    22,    65,    66,    67,    23,    24,    25,    26,    27,
      71,    80,    84,    23,    24,    25,    39,    27,    72,    73,
      74,    85,   100,   125,    28,    29,   116,   119,   117,   120,
      14,    15,    28,    29,    16,    17,   101,    18,   124,   114,
     122,    20,   123,   103,    21,    22,    18,   115,   141,    23,
      24,    25,    26,    27,   105,   118,    14,    15,   121,   108,
      16,    17,   129,    18,   145,   131,   130,    20,    28,    29,
      21,    22,   132,   133,   143,    23,    24,    25,    26,    27,
      55,    56,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    77,    28,    29,    59,    60,    61,    62,
      63,    64,    65,    66,    67,   134,   126,    63,    64,    65,
      66,    67,    55,    56,    57,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    55,    56,    57,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    55,    56,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    56,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,   136,   137,   138,   139,   142,   144,
      11,    79,   112
};

static const yytype_uint8 yycheck[] =
{
      18,    17,   113,    15,    10,     9,    14,     3,     4,    13,
       0,    11,    28,    29,    14,     7,     8,    29,    14,    11,
      12,    14,    14,    15,   135,    31,    18,     3,    29,    21,
      22,    11,    48,    49,    26,    27,    28,    29,    30,    55,
      56,    57,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    11,    45,    46,    11,     7,     8,    12,     5,
      11,    12,    80,    14,    15,    30,    11,    18,    84,    12,
      21,    22,    42,    43,    44,    26,    27,    28,    29,    30,
      15,    14,    12,    26,    27,    28,    29,    30,    23,    24,
      25,     6,    12,   109,    45,    46,     9,     9,    11,    11,
       7,     8,    45,    46,    11,    12,    29,    14,    15,    13,
       9,    18,    11,    29,    21,    22,    14,    31,   136,    26,
      27,    28,    29,    30,    29,    31,     7,     8,    31,    11,
      11,    12,    26,    14,    15,    27,    29,    18,    45,    46,
      21,    22,    29,    28,    27,    26,    27,    28,    29,    30,
      32,    33,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    13,    45,    46,    36,    37,    38,    39,
      40,    41,    42,    43,    44,    29,    13,    40,    41,    42,
      43,    44,    32,    33,    34,    35,    36,    37,    38,    39,
      40,    41,    42,    43,    44,    32,    33,    34,    35,    36,
      37,    38,    39,    40,    41,    42,    43,    44,    32,    33,
      34,    35,    36,    37,    38,    39,    40,    41,    42,    43,
      44,    33,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    34,    35,    36,    37,    38,    39,    40,
      41,    42,    43,    44,    14,    31,    31,    31,    26,    28,
       5,    43,    85
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int8 yystos[] =
{
       0,     3,     4,    14,    48,    49,    56,    14,    14,    61,
       0,    56,    57,    50,     7,     8,    11,    12,    14,    15,
      18,    21,    22,    26,    27,    28,    29,    30,    45,    46,
      62,    65,    66,    67,    68,    58,    51,    29,    11,    29,
      67,    61,    11,    63,    64,    11,    11,    10,    31,    12,
      67,    67,     5,    70,    71,    32,    33,    34,    35,    36,
      37,    38,    39,    40,    41,    42,    43,    44,    15,    29,
      59,    15,    23,    24,    25,    52,    11,    13,    15,    68,
      14,    67,    67,    69,    12,     6,    73,    67,    67,    67,
      67,    67,    67,    67,    67,    67,    67,    67,    67,    67,
      12,    29,    53,    29,    54,    29,    55,    61,    11,     9,
      13,    67,    70,    74,    13,    31,     9,    11,    31,     9,
      11,    31,     9,    11,    15,    67,    13,    66,    60,    26,
      29,    27,    29,    28,    29,    72,    14,    31,    31,    31,
      66,    61,    26,    27,    28,    15
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr1[] =
{
       0,    47,    48,    48,    48,    48,    48,    50,    49,    51,
      51,    52,    52,    52,    53,    53,    53,    53,    54,    54,
      54,    54,    55,    55,    55,    55,    57,    56,    58,    58,
      60,    59,    61,    61,    62,    62,    62,    62,    62,    62,
      62,    62,    63,    62,    64,    62,    62,    62,    65,    62,
      66,    67,    67,    67,    67,    67,    67,    67,    67,    67,
      67,    67,    67,    67,    67,    67,    67,    67,    67,    67,
      67,    67,    68,    69,    69,    69,    70,    70,    72,    71,
      74,    73,    73
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     0,     1,     1,     2,     3,     0,     5,     0,
       2,     3,     3,     3,     1,     3,     3,     5,     1,     3,
       3,     5,     1,     3,     3,     5,     0,     5,     0,     2,
       0,     7,     0,     2,     4,     1,     2,     2,     2,     3,
       2,     2,     0,     3,     0,     5,     1,     1,     0,     2,
       3,     1,     1,     1,     1,     1,     3,     3,     3,     3,
       3,     2,     3,     3,     3,     3,     3,     3,     3,     3,
       2,     3,     4,     0,     1,     3,     1,     2,     0,     6,
       0,     3,     2
};


enum { YYENOMEM = -2 };

#define yyerrok         (yyerrstatus = 0)
#define yyclearin       (yychar = T_SHEEPEMPTY)

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab
#define YYNOMEM         goto yyexhaustedlab


#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)                                    \
  do                                                              \
    if (yychar == T_SHEEPEMPTY)                                        \
      {                                                           \
        yychar = (Token);                                         \
        yylval = (Value);                                         \
        YYPOPSTACK (yylen);                                       \
        yystate = *yyssp;                                         \
        goto yybackup;                                            \
      }                                                           \
    else                                                          \
      {                                                           \
        yyerror (&yylloc, ctx, YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Backward compatibility with an undocumented macro.
   Use T_SHEEPerror or T_SHEEPUNDEF. */
#define YYERRCODE T_SHEEPUNDEF

/* YYLLOC_DEFAULT -- Set CURRENT to span from RHS[1] to RHS[N].
   If N is 0, then set CURRENT to the empty location which ends
   the previous symbol: RHS[0] (always defined).  */

#ifndef YYLLOC_DEFAULT
# define YYLLOC_DEFAULT(Current, Rhs, N)                                \
    do                                                                  \
      if (N)                                                            \
        {                                                               \
          (Current).first_line   = YYRHSLOC (Rhs, 1).first_line;        \
          (Current).first_column = YYRHSLOC (Rhs, 1).first_column;      \
          (Current).last_line    = YYRHSLOC (Rhs, N).last_line;         \
          (Current).last_column  = YYRHSLOC (Rhs, N).last_column;       \
        }                                                               \
      else                                                              \
        {                                                               \
          (Current).first_line   = (Current).last_line   =              \
            YYRHSLOC (Rhs, 0).last_line;                                \
          (Current).first_column = (Current).last_column =              \
            YYRHSLOC (Rhs, 0).last_column;                              \
        }                                                               \
    while (0)
#endif

#define YYRHSLOC(Rhs, K) ((Rhs)[K])


/* Enable debugging if requested.  */
#if SHEEPDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)                        \
do {                                            \
  if (yydebug)                                  \
    YYFPRINTF Args;                             \
} while (0)


/* YYLOCATION_PRINT -- Print the location on the stream.
   This macro was not mandated originally: define only if we know
   we won't break user code: when these are the locations we know.  */

# ifndef YYLOCATION_PRINT

#  if defined YY_LOCATION_PRINT

   /* Temporary convenience wrapper in case some people defined the
      undocumented and private YY_LOCATION_PRINT macros.  */
#   define YYLOCATION_PRINT(File, Loc)  YY_LOCATION_PRINT(File, *(Loc))

#  elif defined SHEEPLTYPE_IS_TRIVIAL && SHEEPLTYPE_IS_TRIVIAL

/* Print *YYLOCP on YYO.  Private, do not rely on its existence. */

YY_ATTRIBUTE_UNUSED
static int
yy_location_print_ (FILE *yyo, YYLTYPE const * const yylocp)
{
  int res = 0;
  int end_col = 0 != yylocp->last_column ? yylocp->last_column - 1 : 0;
  if (0 <= yylocp->first_line)
    {
      res += YYFPRINTF (yyo, "%d", yylocp->first_line);
      if (0 <= yylocp->first_column)
        res += YYFPRINTF (yyo, ".%d", yylocp->first_column);
    }
  if (0 <= yylocp->last_line)
    {
      if (yylocp->first_line < yylocp->last_line)
        {
          res += YYFPRINTF (yyo, "-%d", yylocp->last_line);
          if (0 <= end_col)
            res += YYFPRINTF (yyo, ".%d", end_col);
        }
      else if (0 <= end_col && yylocp->first_column < end_col)
        res += YYFPRINTF (yyo, "-%d", end_col);
    }
  return res;
}

#   define YYLOCATION_PRINT  yy_location_print_

    /* Temporary convenience wrapper in case some people defined the
       undocumented and private YY_LOCATION_PRINT macros.  */
#   define YY_LOCATION_PRINT(File, Loc)  YYLOCATION_PRINT(File, &(Loc))

#  else

#   define YYLOCATION_PRINT(File, Loc) ((void) 0)
    /* Temporary convenience wrapper in case some people defined the
       undocumented and private YY_LOCATION_PRINT macros.  */
#   define YY_LOCATION_PRINT  YYLOCATION_PRINT

#  endif
# endif /* !defined YYLOCATION_PRINT */


# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value, Location, ctx); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, YYLTYPE const * const yylocationp, GK3::SheepParseContext *ctx)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  YY_USE (yylocationp);
  YY_USE (ctx);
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
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, YYLTYPE const * const yylocationp, GK3::SheepParseContext *ctx)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  YYLOCATION_PRINT (yyo, yylocationp);
  YYFPRINTF (yyo, ": ");
  yy_symbol_value_print (yyo, yykind, yyvaluep, yylocationp, ctx);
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
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp, YYLTYPE *yylsp,
                 int yyrule, GK3::SheepParseContext *ctx)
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
                       &yyvsp[(yyi + 1) - (yynrhs)],
                       &(yylsp[(yyi + 1) - (yynrhs)]), ctx);
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, yylsp, Rule, ctx); \
} while (0)

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !SHEEPDEBUG */
# define YYDPRINTF(Args) ((void) 0)
# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !SHEEPDEBUG */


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
  YYLTYPE *yylloc;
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




#ifndef yystrlen
# if defined __GLIBC__ && defined _STRING_H
#  define yystrlen(S) (YY_CAST (YYPTRDIFF_T, strlen (S)))
# else
/* Return the length of YYSTR.  */
static YYPTRDIFF_T
yystrlen (const char *yystr)
{
  YYPTRDIFF_T yylen;
  for (yylen = 0; yystr[yylen]; yylen++)
    continue;
  return yylen;
}
# endif
#endif

#ifndef yystpcpy
# if defined __GLIBC__ && defined _STRING_H && defined _GNU_SOURCE
#  define yystpcpy stpcpy
# else
/* Copy YYSRC to YYDEST, returning the address of the terminating '\0' in
   YYDEST.  */
static char *
yystpcpy (char *yydest, const char *yysrc)
{
  char *yyd = yydest;
  const char *yys = yysrc;

  while ((*yyd++ = *yys++) != '\0')
    continue;

  return yyd - 1;
}
# endif
#endif

#ifndef yytnamerr
/* Copy to YYRES the contents of YYSTR after stripping away unnecessary
   quotes and backslashes, so that it's suitable for yyerror.  The
   heuristic is that double-quoting is unnecessary unless the string
   contains an apostrophe, a comma, or backslash (other than
   backslash-backslash).  YYSTR is taken from yytname.  If YYRES is
   null, do not copy; instead, return the length of what the result
   would have been.  */
static YYPTRDIFF_T
yytnamerr (char *yyres, const char *yystr)
{
  if (*yystr == '"')
    {
      YYPTRDIFF_T yyn = 0;
      char const *yyp = yystr;
      for (;;)
        switch (*++yyp)
          {
          case '\'':
          case ',':
            goto do_not_strip_quotes;

          case '\\':
            if (*++yyp != '\\')
              goto do_not_strip_quotes;
            else
              goto append;

          append:
          default:
            if (yyres)
              yyres[yyn] = *yyp;
            yyn++;
            break;

          case '"':
            if (yyres)
              yyres[yyn] = '\0';
            return yyn;
          }
    do_not_strip_quotes: ;
    }

  if (yyres)
    return yystpcpy (yyres, yystr) - yyres;
  else
    return yystrlen (yystr);
}
#endif


static int
yy_syntax_error_arguments (const yypcontext_t *yyctx,
                           yysymbol_kind_t yyarg[], int yyargn)
{
  /* Actual size of YYARG. */
  int yycount = 0;
  /* There are many possibilities here to consider:
     - If this state is a consistent state with a default action, then
       the only way this function was invoked is if the default action
       is an error action.  In that case, don't check for expected
       tokens because there are none.
     - The only way there can be no lookahead present (in yychar) is if
       this state is a consistent state with a default action.  Thus,
       detecting the absence of a lookahead is sufficient to determine
       that there is no unexpected or expected token to report.  In that
       case, just report a simple "syntax error".
     - Don't assume there isn't a lookahead just because this state is a
       consistent state with a default action.  There might have been a
       previous inconsistent state, consistent state with a non-default
       action, or user semantic action that manipulated yychar.
     - Of course, the expected token list depends on states to have
       correct lookahead information, and it depends on the parser not
       to perform extra reductions after fetching a lookahead from the
       scanner and before detecting a syntax error.  Thus, state merging
       (from LALR or IELR) and default reductions corrupt the expected
       token list.  However, the list is correct for canonical LR with
       one exception: it will still contain any token that will not be
       accepted due to an error action in a later state.
  */
  if (yyctx->yytoken != YYSYMBOL_YYEMPTY)
    {
      int yyn;
      if (yyarg)
        yyarg[yycount] = yyctx->yytoken;
      ++yycount;
      yyn = yypcontext_expected_tokens (yyctx,
                                        yyarg ? yyarg + 1 : yyarg, yyargn - 1);
      if (yyn == YYENOMEM)
        return YYENOMEM;
      else
        yycount += yyn;
    }
  return yycount;
}

/* Copy into *YYMSG, which is of size *YYMSG_ALLOC, an error message
   about the unexpected token YYTOKEN for the state stack whose top is
   YYSSP.

   Return 0 if *YYMSG was successfully written.  Return -1 if *YYMSG is
   not large enough to hold the message.  In that case, also set
   *YYMSG_ALLOC to the required number of bytes.  Return YYENOMEM if the
   required number of bytes is too large to store.  */
static int
yysyntax_error (YYPTRDIFF_T *yymsg_alloc, char **yymsg,
                const yypcontext_t *yyctx)
{
  enum { YYARGS_MAX = 5 };
  /* Internationalized format string. */
  const char *yyformat = YY_NULLPTR;
  /* Arguments of yyformat: reported tokens (one for the "unexpected",
     one per "expected"). */
  yysymbol_kind_t yyarg[YYARGS_MAX];
  /* Cumulated lengths of YYARG.  */
  YYPTRDIFF_T yysize = 0;

  /* Actual size of YYARG. */
  int yycount = yy_syntax_error_arguments (yyctx, yyarg, YYARGS_MAX);
  if (yycount == YYENOMEM)
    return YYENOMEM;

  switch (yycount)
    {
#define YYCASE_(N, S)                       \
      case N:                               \
        yyformat = S;                       \
        break
    default: /* Avoid compiler warnings. */
      YYCASE_(0, YY_("syntax error"));
      YYCASE_(1, YY_("syntax error, unexpected %s"));
      YYCASE_(2, YY_("syntax error, unexpected %s, expecting %s"));
      YYCASE_(3, YY_("syntax error, unexpected %s, expecting %s or %s"));
      YYCASE_(4, YY_("syntax error, unexpected %s, expecting %s or %s or %s"));
      YYCASE_(5, YY_("syntax error, unexpected %s, expecting %s or %s or %s or %s"));
#undef YYCASE_
    }

  /* Compute error message size.  Don't count the "%s"s, but reserve
     room for the terminator.  */
  yysize = yystrlen (yyformat) - 2 * yycount + 1;
  {
    int yyi;
    for (yyi = 0; yyi < yycount; ++yyi)
      {
        YYPTRDIFF_T yysize1
          = yysize + yytnamerr (YY_NULLPTR, yytname[yyarg[yyi]]);
        if (yysize <= yysize1 && yysize1 <= YYSTACK_ALLOC_MAXIMUM)
          yysize = yysize1;
        else
          return YYENOMEM;
      }
  }

  if (*yymsg_alloc < yysize)
    {
      *yymsg_alloc = 2 * yysize;
      if (! (yysize <= *yymsg_alloc
             && *yymsg_alloc <= YYSTACK_ALLOC_MAXIMUM))
        *yymsg_alloc = YYSTACK_ALLOC_MAXIMUM;
      return -1;
    }

  /* Avoid sprintf, as that infringes on the user's name space.
     Don't have undefined behavior even if the translation
     produced a string with the wrong number of "%s"s.  */
  {
    char *yyp = *yymsg;
    int yyi = 0;
    while ((*yyp = *yyformat) != '\0')
      if (*yyp == '%' && yyformat[1] == 's' && yyi < yycount)
        {
          yyp += yytnamerr (yyp, yytname[yyarg[yyi++]]);
          yyformat += 2;
        }
      else
        {
          ++yyp;
          ++yyformat;
        }
  }
  return 0;
}


/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

static void
yydestruct (const char *yymsg,
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep, YYLTYPE *yylocationp, GK3::SheepParseContext *ctx)
{
  YY_USE (yyvaluep);
  YY_USE (yylocationp);
  YY_USE (ctx);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  switch (yykind)
    {
    case YYSYMBOL_STRING: /* STRING  */
#line 130 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
            { delete ((*yyvaluep).str); }
#line 1399 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
        break;

    case YYSYMBOL_USERID: /* USERID  */
#line 130 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
            { delete ((*yyvaluep).str); }
#line 1405 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
        break;

    case YYSYMBOL_SYSID: /* SYSID  */
#line 130 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
            { delete ((*yyvaluep).str); }
#line 1411 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
        break;

      default:
        break;
    }
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}






/*----------.
| yyparse.  |
`----------*/

int
yyparse (GK3::SheepParseContext *ctx)
{
/* Lookahead token kind.  */
int yychar;


/* The semantic value of the lookahead symbol.  */
/* Default value used for initialization, for pacifying older GCCs
   or non-GCC compilers.  */
YY_INITIAL_VALUE (static YYSTYPE yyval_default;)
YYSTYPE yylval YY_INITIAL_VALUE (= yyval_default);

/* Location data for the lookahead symbol.  */
static YYLTYPE yyloc_default
# if defined SHEEPLTYPE_IS_TRIVIAL && SHEEPLTYPE_IS_TRIVIAL
  = { 1, 1, 1, 1 }
# endif
;
YYLTYPE yylloc = yyloc_default;

    /* Number of syntax errors so far.  */
    int yynerrs = 0;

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

    /* The location stack: array, bottom, top.  */
    YYLTYPE yylsa[YYINITDEPTH];
    YYLTYPE *yyls = yylsa;
    YYLTYPE *yylsp = yyls;

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;
  YYLTYPE yyloc;

  /* The locations where the error started and ended.  */
  YYLTYPE yyerror_range[3];

  /* Buffer for error messages, and its allocated size.  */
  char yymsgbuf[128];
  char *yymsg = yymsgbuf;
  YYPTRDIFF_T yymsg_alloc = sizeof yymsgbuf;

#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N), yylsp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = T_SHEEPEMPTY; /* Cause a token to be read.  */


/* User initialization code.  */
#line 158 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
{
	(void)yynerrs; // only used by error recovery, which this grammar doesn't use
	yylloc.first_line = yylloc.last_line = 1;
	yylloc.first_column = yylloc.last_column = 1;
}

#line 1515 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"

  yylsp[0] = yylloc;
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
        YYLTYPE *yyls1 = yyls;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yyls1, yysize * YYSIZEOF (*yylsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
        yyls = yyls1;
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
        YYSTACK_RELOCATE (yyls_alloc, yyls);
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;
      yylsp = yyls + yysize - 1;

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
  if (yychar == T_SHEEPEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token\n"));
      yychar = yylex (&yylval, &yylloc, ctx);
    }

  if (yychar <= T_END)
    {
      yychar = T_END;
      yytoken = YYSYMBOL_YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else if (yychar == T_SHEEPerror)
    {
      /* The scanner already issued an error message, process directly
         to error recovery.  But do not keep the error token as
         lookahead, it is too special and may lead us to an endless
         loop in error recovery. */
      yychar = T_SHEEPUNDEF;
      yytoken = YYSYMBOL_YYerror;
      yyerror_range[1] = yylloc;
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
  *++yylsp = yylloc;

  /* Discard the shifted token.  */
  yychar = T_SHEEPEMPTY;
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

  /* Default location. */
  YYLLOC_DEFAULT (yyloc, (yylsp - yylen), yylen);
  yyerror_range[1] = yyloc;
  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 2: /* script: %empty  */
#line 246 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                        { }
#line 1728 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 3: /* script: symbols_section  */
#line 247 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                        { }
#line 1734 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 4: /* script: code_section  */
#line 248 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                        { }
#line 1740 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 5: /* script: symbols_section code_section  */
#line 249 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                        { }
#line 1746 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 6: /* script: "{" statements "}"  */
#line 250 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                { }
#line 1752 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 7: /* $@1: %empty  */
#line 255 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                     { BUILDER.BeginSymbols(); }
#line 1758 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 8: /* symbols_section: SYMBOLS "{" $@1 symbol_decls "}"  */
#line 255 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                                           { }
#line 1764 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 9: /* symbol_decls: %empty  */
#line 258 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                {  }
#line 1770 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 10: /* symbol_decls: symbol_decls symbol_decl  */
#line 259 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                        {  }
#line 1776 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 11: /* symbol_decl: INTVAR symbol_decl_int ";"  */
#line 265 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                        { }
#line 1782 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 12: /* symbol_decl: FLOATVAR symbol_decl_float ";"  */
#line 266 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                { }
#line 1788 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 13: /* symbol_decl: STRINGVAR symbol_decl_string ";"  */
#line 267 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                { }
#line 1794 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 14: /* symbol_decl_int: USERID  */
#line 270 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                                { BUILDER.AddIntVariable(*(yyvsp[0].str), 0); delete (yyvsp[0].str); }
#line 1800 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 15: /* symbol_decl_int: USERID ASSIGN INT  */
#line 271 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                                { BUILDER.AddIntVariable(*(yyvsp[-2].str), (yyvsp[0].ival)); delete (yyvsp[-2].str); }
#line 1806 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 16: /* symbol_decl_int: symbol_decl_int "," USERID  */
#line 272 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                        { BUILDER.AddIntVariable(*(yyvsp[0].str), 0); delete (yyvsp[0].str); }
#line 1812 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 17: /* symbol_decl_int: symbol_decl_int "," USERID ASSIGN INT  */
#line 273 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                { BUILDER.AddIntVariable(*(yyvsp[-2].str), (yyvsp[0].ival)); delete (yyvsp[-2].str); }
#line 1818 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 18: /* symbol_decl_float: USERID  */
#line 276 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                                { BUILDER.AddFloatVariable(*(yyvsp[0].str), 0.0f); delete (yyvsp[0].str); }
#line 1824 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 19: /* symbol_decl_float: USERID ASSIGN FLOAT  */
#line 277 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                                { BUILDER.AddFloatVariable(*(yyvsp[-2].str), (yyvsp[0].fval)); delete (yyvsp[-2].str); }
#line 1830 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 20: /* symbol_decl_float: symbol_decl_float "," USERID  */
#line 278 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                { BUILDER.AddFloatVariable(*(yyvsp[0].str), 0.0f); delete (yyvsp[0].str); }
#line 1836 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 21: /* symbol_decl_float: symbol_decl_float "," USERID ASSIGN FLOAT  */
#line 279 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                        { BUILDER.AddFloatVariable(*(yyvsp[-2].str), (yyvsp[0].fval)); delete (yyvsp[-2].str); }
#line 1842 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 22: /* symbol_decl_string: USERID  */
#line 282 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                                { BUILDER.AddStringVariable(*(yyvsp[0].str), ""); delete (yyvsp[0].str); }
#line 1848 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 23: /* symbol_decl_string: USERID ASSIGN STRING  */
#line 283 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                                { BUILDER.AddStringVariable(*(yyvsp[-2].str), *(yyvsp[0].str)); delete (yyvsp[-2].str); delete (yyvsp[0].str); }
#line 1854 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 24: /* symbol_decl_string: symbol_decl_string "," USERID  */
#line 284 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                        { BUILDER.AddStringVariable(*(yyvsp[0].str), ""); delete (yyvsp[0].str); }
#line 1860 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 25: /* symbol_decl_string: symbol_decl_string "," USERID ASSIGN STRING  */
#line 285 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                        { BUILDER.AddStringVariable(*(yyvsp[-2].str), *(yyvsp[0].str)); delete (yyvsp[-2].str); delete (yyvsp[0].str); }
#line 1866 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 26: /* $@2: %empty  */
#line 291 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                               { BUILDER.BeginCode(); }
#line 1872 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 27: /* code_section: CODE "{" $@2 functions "}"  */
#line 291 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                               { }
#line 1878 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 28: /* functions: %empty  */
#line 295 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                        { }
#line 1884 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 29: /* functions: functions function  */
#line 296 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                { }
#line 1890 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 30: /* $@3: %empty  */
#line 301 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                      { BUILDER.StartFunction(*(yyvsp[-2].str)); }
#line 1896 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 31: /* function: USERID "(" ")" $@3 "{" statements "}"  */
#line 301 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                                                          { BUILDER.EndFunction(*(yyvsp[-6].str)); delete (yyvsp[-6].str); }
#line 1902 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 34: /* statement: USERID ASSIGN expr ";"  */
#line 310 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                        { BUILDER.Store(*(yyvsp[-3].str), (yyloc)); delete (yyvsp[-3].str); }
#line 1908 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 35: /* statement: expr  */
#line 311 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                                                        { }
#line 1914 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 36: /* statement: RETURN ";"  */
#line 312 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                                                { BUILDER.ReturnV(); }
#line 1920 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 37: /* statement: BREAKPOINT ";"  */
#line 313 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                                        { BUILDER.Breakpoint(); }
#line 1926 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 38: /* statement: SITNSPIN ";"  */
#line 314 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                                        { BUILDER.SitnSpin(); }
#line 1932 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 39: /* statement: GOTO USERID ";"  */
#line 315 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                                        { BUILDER.BranchGoto(*(yyvsp[-1].str)); delete (yyvsp[-1].str); }
#line 1938 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 40: /* statement: USERID ":"  */
#line 316 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                                                { BUILDER.AddGoto(*(yyvsp[-1].str), (yyloc)); delete (yyvsp[-1].str); }
#line 1944 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 41: /* statement: "wait" ";"  */
#line 317 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                                                { BUILDER.BeginWait(); BUILDER.EndWait(); }
#line 1950 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 42: /* $@4: %empty  */
#line 318 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
               { BUILDER.BeginWait(); }
#line 1956 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 43: /* statement: "wait" $@4 sysfunc_call  */
#line 318 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                { BUILDER.EndWait(); }
#line 1962 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 44: /* $@5: %empty  */
#line 319 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
               { BUILDER.BeginWait(); }
#line 1968 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 45: /* statement: "wait" $@5 "{" statements "}"  */
#line 319 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                            { BUILDER.EndWait(); }
#line 1974 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 47: /* statement: ";"  */
#line 321 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                                                { }
#line 1980 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 48: /* $@6: %empty  */
#line 322 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
          { BUILDER.BeginIfElseBlock(); }
#line 1986 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 49: /* statement: $@6 if_else_block  */
#line 322 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                { BUILDER.EndIfElseBlock(); }
#line 1992 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 51: /* expr: sysfunc_call  */
#line 330 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                { (yyval.exprType) = (yyvsp[0].exprType); }
#line 1998 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 52: /* expr: USERID  */
#line 331 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                        { SheepValueType type = BUILDER.Load(*(yyvsp[0].str), (yyloc)); delete (yyvsp[0].str); (yyval.exprType) = static_cast<int>(type); }
#line 2004 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 53: /* expr: INT  */
#line 332 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                        { BUILDER.PushI((yyvsp[0].ival)); (yyval.exprType) = static_cast<int>(SheepValueType::Int); }
#line 2010 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 54: /* expr: FLOAT  */
#line 333 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                        { BUILDER.PushF((yyvsp[0].fval)); (yyval.exprType) = static_cast<int>(SheepValueType::Float); }
#line 2016 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 55: /* expr: STRING  */
#line 334 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                        { BUILDER.AddStringConst(*(yyvsp[0].str)); BUILDER.PushS(*(yyvsp[0].str)); delete (yyvsp[0].str); (yyval.exprType) = static_cast<int>(SheepValueType::String); }
#line 2022 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 56: /* expr: expr PLUS expr  */
#line 336 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                { (yyval.exprType) = static_cast<int>(BUILDER.Add(EXPR((yyvsp[-2].exprType)), EXPR((yyvsp[0].exprType)), (yyloc))); }
#line 2028 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 57: /* expr: expr MINUS expr  */
#line 337 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                { (yyval.exprType) = static_cast<int>(BUILDER.Subtract(EXPR((yyvsp[-2].exprType)), EXPR((yyvsp[0].exprType)), (yyloc))); }
#line 2034 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 58: /* expr: expr MULTIPLY expr  */
#line 338 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                        { (yyval.exprType) = static_cast<int>(BUILDER.Multiply(EXPR((yyvsp[-2].exprType)), EXPR((yyvsp[0].exprType)), (yyloc))); }
#line 2040 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 59: /* expr: expr DIVIDE expr  */
#line 339 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                { (yyval.exprType) = static_cast<int>(BUILDER.Divide(EXPR((yyvsp[-2].exprType)), EXPR((yyvsp[0].exprType)), (yyloc))); }
#line 2046 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 60: /* expr: expr MOD expr  */
#line 340 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                { BUILDER.Modulo(EXPR((yyvsp[-2].exprType)), EXPR((yyvsp[0].exprType)), (yyloc)); (yyval.exprType) = static_cast<int>(SheepValueType::Int); }
#line 2052 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 61: /* expr: NEGATE expr  */
#line 341 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                { BUILDER.Negate(EXPR((yyvsp[0].exprType)), (yyloc)); (yyval.exprType) = static_cast<int>(SheepValueType::Int); }
#line 2058 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 62: /* expr: expr LT expr  */
#line 343 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                { (yyval.exprType) = static_cast<int>(BUILDER.IsLess(EXPR((yyvsp[-2].exprType)), EXPR((yyvsp[0].exprType)), (yyloc))); }
#line 2064 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 63: /* expr: expr GT expr  */
#line 344 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                { (yyval.exprType) = static_cast<int>(BUILDER.IsGreater(EXPR((yyvsp[-2].exprType)), EXPR((yyvsp[0].exprType)), (yyloc))); }
#line 2070 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 64: /* expr: expr LTE expr  */
#line 345 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                { (yyval.exprType) = static_cast<int>(BUILDER.IsLessEqual(EXPR((yyvsp[-2].exprType)), EXPR((yyvsp[0].exprType)), (yyloc))); }
#line 2076 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 65: /* expr: expr GTE expr  */
#line 346 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                { (yyval.exprType) = static_cast<int>(BUILDER.IsGreaterEqual(EXPR((yyvsp[-2].exprType)), EXPR((yyvsp[0].exprType)), (yyloc))); }
#line 2082 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 66: /* expr: expr EQUAL expr  */
#line 347 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                { (yyval.exprType) = static_cast<int>(BUILDER.IsEqual(EXPR((yyvsp[-2].exprType)), EXPR((yyvsp[0].exprType)), (yyloc))); }
#line 2088 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 67: /* expr: expr NOTEQUAL expr  */
#line 348 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                        { (yyval.exprType) = static_cast<int>(BUILDER.IsNotEqual(EXPR((yyvsp[-2].exprType)), EXPR((yyvsp[0].exprType)), (yyloc))); }
#line 2094 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 68: /* expr: expr OR expr  */
#line 349 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                { BUILDER.Or(EXPR((yyvsp[-2].exprType)), EXPR((yyvsp[0].exprType)), (yyloc)); (yyval.exprType) = static_cast<int>(SheepValueType::Int); }
#line 2100 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 69: /* expr: expr AND expr  */
#line 350 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                { BUILDER.And(EXPR((yyvsp[-2].exprType)), EXPR((yyvsp[0].exprType)), (yyloc)); (yyval.exprType) = static_cast<int>(SheepValueType::Int); }
#line 2106 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 70: /* expr: NOT expr  */
#line 351 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                        { BUILDER.Not(); (yyval.exprType) = (yyvsp[0].exprType); }
#line 2112 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 71: /* expr: "(" expr ")"  */
#line 353 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                { (yyval.exprType) = (yyvsp[-1].exprType); }
#line 2118 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 72: /* sysfunc_call: SYSID "(" sysfunc_call_args ")"  */
#line 358 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                           { SheepValueType type = BUILDER.CallSysFunc(*(yyvsp[-3].str), (yyloc)); delete (yyvsp[-3].str); (yyval.exprType) = static_cast<int>(type); }
#line 2124 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 73: /* sysfunc_call_args: %empty  */
#line 362 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                        { }
#line 2130 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 74: /* sysfunc_call_args: expr  */
#line 363 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                        { BUILDER.AddSysFuncArg(EXPR((yyvsp[0].exprType)), (yyloc)); }
#line 2136 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 75: /* sysfunc_call_args: sysfunc_call_args "," expr  */
#line 364 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                { BUILDER.AddSysFuncArg(EXPR((yyvsp[0].exprType)), (yyloc)); }
#line 2142 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 78: /* $@7: %empty  */
#line 371 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                           { BUILDER.BeginIfBlock(); }
#line 2148 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 79: /* if_statement: IF "(" expr ")" $@7 statements_block  */
#line 371 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                                        { BUILDER.EndIfBlock(); }
#line 2154 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 80: /* $@8: %empty  */
#line 374 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                     { BUILDER.BeginElseBlock(); }
#line 2160 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 81: /* else_statement: ELSE $@8 statements_block  */
#line 374 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                                    { BUILDER.EndElseBlock(); }
#line 2166 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;

  case 82: /* else_statement: ELSE if_else_block  */
#line 375 "engines/gk3/Engine/Sheep/Compiler/sheep.y"
                                                        {  }
#line 2172 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"
    break;


#line 2176 "engines/gk3/Engine/Sheep/Compiler/sheep.tab.cpp"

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
  *++yylsp = yyloc;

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
  yytoken = yychar == T_SHEEPEMPTY ? YYSYMBOL_YYEMPTY : YYTRANSLATE (yychar);
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
      {
        yypcontext_t yyctx
          = {yyssp, yytoken, &yylloc};
        char const *yymsgp = YY_("syntax error");
        int yysyntax_error_status;
        yysyntax_error_status = yysyntax_error (&yymsg_alloc, &yymsg, &yyctx);
        if (yysyntax_error_status == 0)
          yymsgp = yymsg;
        else if (yysyntax_error_status == -1)
          {
            if (yymsg != yymsgbuf)
              YYSTACK_FREE (yymsg);
            yymsg = YY_CAST (char *,
                             YYSTACK_ALLOC (YY_CAST (YYSIZE_T, yymsg_alloc)));
            if (yymsg)
              {
                yysyntax_error_status
                  = yysyntax_error (&yymsg_alloc, &yymsg, &yyctx);
                yymsgp = yymsg;
              }
            else
              {
                yymsg = yymsgbuf;
                yymsg_alloc = sizeof yymsgbuf;
                yysyntax_error_status = YYENOMEM;
              }
          }
        yyerror (&yylloc, ctx, yymsgp);
        if (yysyntax_error_status == YYENOMEM)
          YYNOMEM;
      }
    }

  yyerror_range[1] = yylloc;
  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
         error, discard it.  */

      if (yychar <= T_END)
        {
          /* Return failure if at end of input.  */
          if (yychar == T_END)
            YYABORT;
        }
      else
        {
          yydestruct ("Error: discarding",
                      yytoken, &yylval, &yylloc, ctx);
          yychar = T_SHEEPEMPTY;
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

      yyerror_range[1] = *yylsp;
      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp, yylsp, ctx);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  yyerror_range[2] = yylloc;
  ++yylsp;
  YYLLOC_DEFAULT (*yylsp, yyerror_range, 2);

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
  yyerror (&yylloc, ctx, YY_("memory exhausted"));
  yyresult = 2;
  goto yyreturnlab;


/*----------------------------------------------------------.
| yyreturnlab -- parsing is finished, clean up and return.  |
`----------------------------------------------------------*/
yyreturnlab:
  if (yychar != T_SHEEPEMPTY)
    {
      /* Make sure we have latest lookahead translation.  See comments at
         user semantic actions for why this is necessary.  */
      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval, &yylloc, ctx);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp, yylsp, ctx);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif
  if (yymsg != yymsgbuf)
    YYSTACK_FREE (yymsg);
  return yyresult;
}

#line 378 "engines/gk3/Engine/Sheep/Compiler/sheep.y"


// In case of error, pass that back to our SheepCompiler class to handle.
static void yyerror(YYLTYPE *yylloc, SheepParseContext *ctx, const char *msg) {
	ctx->compiler->Error(ctx->builder, *yylloc, Common::String(msg));
}
