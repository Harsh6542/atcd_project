
/* A Bison parser, made by GNU Bison 2.4.1.  */

/* Skeleton interface for Bison's Yacc-like parsers in C
   
      Copyright (C) 1984, 1989, 1990, 2000, 2001, 2002, 2003, 2004, 2005, 2006
   Free Software Foundation, Inc.
   
   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
   
   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.
   
   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.  */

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


/* Tokens.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
   /* Put the tokens into the symbol table, so that GDB and other debuggers
      know about them.  */
   enum yytokentype {
     INT = 258,
     FLOAT = 259,
     CHAR = 260,
     VOID = 261,
     IF = 262,
     ELSE = 263,
     WHILE = 264,
     FOR = 265,
     DO = 266,
     RETURN = 267,
     PRINTF = 268,
     SCANF = 269,
     SWITCH = 270,
     CASE = 271,
     DEFAULT = 272,
     BREAK = 273,
     CONTINUE = 274,
     STRUCT = 275,
     NUM_LIT = 276,
     FLOAT_LIT_TOK = 277,
     CHAR_LIT_TOK = 278,
     STRING_LIT_TOK = 279,
     IDENTIFIER = 280,
     LE = 281,
     GE = 282,
     EQ = 283,
     NE = 284,
     AND = 285,
     OR = 286,
     PLUS_ASSIGN = 287,
     MINUS_ASSIGN = 288,
     TIMES_ASSIGN = 289,
     DIVIDE_ASSIGN = 290,
     INC = 291,
     DEC = 292,
     ARROW = 293,
     UNARY = 294,
     LOWER_THAN_ELSE = 295
   };
#endif



#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
typedef union YYSTYPE
{

/* Line 1676 of yacc.c  */
#line 34 "parser.y"

    int         ival;
    float       fval;
    char        cval;
    char       *sval;
    ASTNode    *node;
    DataType    dtype;
    OpType      otype;



/* Line 1676 of yacc.c  */
#line 104 "parser.tab.h"
} YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define yystype YYSTYPE /* obsolescent; will be withdrawn */
# define YYSTYPE_IS_DECLARED 1
#endif

extern YYSTYPE yylval;


