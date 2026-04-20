/*
 * parser.y - Bison Parser with AST Construction
 * Mini C Compiler - ATCD Project
 *
 * Defines the context-free grammar for Mini-C and builds
 * an Abstract Syntax Tree during parsing.
 */

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

/* From lexer */
extern int line_num;
extern int col_num;
extern FILE *yyin;
extern char *yytext;
int yylex(void);

/* Error reporting */
void yyerror(const char *s);

/* Result AST root */
ASTNode *ast_root = NULL;

#define YYERROR_VERBOSE 1
%}

/* ============================================================
 *  Value Union
 * ============================================================ */
%union {
    int         ival;
    float       fval;
    char        cval;
    char       *sval;
    ASTNode    *node;
    DataType    dtype;
    OpType      otype;
}

/* ============================================================
 *  Tokens
 * ============================================================ */
/* Keywords */
%token INT FLOAT CHAR VOID
%token IF ELSE WHILE FOR DO RETURN
%token PRINTF SCANF
%token SWITCH CASE DEFAULT BREAK CONTINUE
%token STRUCT

/* Literals */
%token <ival> NUM_LIT
%token <fval> FLOAT_LIT_TOK
%token <cval> CHAR_LIT_TOK
%token <sval> STRING_LIT_TOK
%token <sval> IDENTIFIER

/* Multi-char operators */
%token LE GE EQ NE AND OR
%token PLUS_ASSIGN MINUS_ASSIGN TIMES_ASSIGN DIVIDE_ASSIGN
%token INC DEC ARROW

/* ============================================================
 *  Non-terminal types
 * ============================================================ */
%type <node>  program declaration_list declaration
%type <node>  var_declaration fun_declaration struct_declaration
%type <node>  struct_member_list struct_member
%type <node>  params param_list param
%type <node>  compound_stmt block_item_list block_item
%type <node>  statement_list statement
%type <node>  expression_stmt selection_stmt iteration_stmt
%type <node>  return_stmt break_stmt continue_stmt
%type <node>  switch_stmt case_list case_clause
%type <node>  printf_stmt scanf_stmt
%type <node>  expression assignment_expr
%type <node>  logical_or_expr logical_and_expr
%type <node>  equality_expr relational_expr
%type <node>  additive_expr multiplicative_expr
%type <node>  unary_expr postfix_expr primary_expr
%type <node>  arg_list arg_list_opt
%type <node>  printf_args scanf_args
%type <dtype> type_specifier

/* ============================================================
 *  Operator Precedence (low → high)
 * ============================================================ */
%right '=' PLUS_ASSIGN MINUS_ASSIGN TIMES_ASSIGN DIVIDE_ASSIGN
%left  OR
%left  AND
%left  EQ NE
%left  '<' '>' LE GE
%left  '+' '-'
%left  '*' '/' '%'
%right UNARY
%left  '.' ARROW '[' '('

/* Dangling else: expect 1 shift/reduce conflict */
%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE

%%

/* ============================================================
 *  Grammar Rules
 * ============================================================ */

program
    : declaration_list
        { ast_root = create_node(NODE_PROGRAM, 1);
          ast_root->children[0] = $1; }
    ;

declaration_list
    : declaration
        { $$ = $1; }
    | declaration_list declaration
        { $$ = append_node($1, $2); }
    ;

declaration
    : var_declaration   { $$ = $1; }
    | fun_declaration   { $$ = $1; }
    | struct_declaration { $$ = $1; }
    ;

/* ---------- Variable Declarations ---------- */

var_declaration
    : type_specifier IDENTIFIER ';'
        { $$ = create_var_decl_node($1, $2, NULL, line_num); free($2); }
    | type_specifier IDENTIFIER '=' expression ';'
        { $$ = create_var_decl_node($1, $2, $4, line_num); free($2); }
    | type_specifier '*' IDENTIFIER ';'
        {
            DataType pt;
            switch ($1) {
                case TYPE_INT:   pt = TYPE_INT_PTR;   break;
                case TYPE_FLOAT: pt = TYPE_FLOAT_PTR; break;
                case TYPE_CHAR:  pt = TYPE_CHAR_PTR;  break;
                default:         pt = TYPE_VOID_PTR;  break;
            }
            $$ = create_var_decl_node(pt, $3, NULL, line_num);
            free($3);
        }
    | type_specifier '*' IDENTIFIER '=' expression ';'
        {
            DataType pt;
            switch ($1) {
                case TYPE_INT:   pt = TYPE_INT_PTR;   break;
                case TYPE_FLOAT: pt = TYPE_FLOAT_PTR; break;
                case TYPE_CHAR:  pt = TYPE_CHAR_PTR;  break;
                default:         pt = TYPE_VOID_PTR;  break;
            }
            $$ = create_var_decl_node(pt, $3, $5, line_num);
            free($3);
        }
    | type_specifier IDENTIFIER '[' NUM_LIT ']' ';'
        { $$ = create_array_decl_node($1, $2, $4, line_num); free($2); }
    | STRUCT IDENTIFIER IDENTIFIER ';'
        { $$ = create_var_decl_node(TYPE_STRUCT, $3, NULL, line_num);
          $$->name = strdup($3);
          free($2); free($3); }
    ;

/* ---------- Type Specifiers ---------- */

type_specifier
    : INT       { $$ = TYPE_INT; }
    | FLOAT     { $$ = TYPE_FLOAT; }
    | CHAR      { $$ = TYPE_CHAR; }
    | VOID      { $$ = TYPE_VOID; }
    ;

/* ---------- Struct Declarations ---------- */

struct_declaration
    : STRUCT IDENTIFIER '{' struct_member_list '}' ';'
        { $$ = create_struct_decl_node($2, $4, line_num); free($2); }
    ;

struct_member_list
    : struct_member
        { $$ = $1; }
    | struct_member_list struct_member
        { $$ = append_node($1, $2); }
    ;

struct_member
    : type_specifier IDENTIFIER ';'
        { $$ = create_var_decl_node($1, $2, NULL, line_num); free($2); }
    ;

/* ---------- Function Declarations ---------- */

fun_declaration
    : type_specifier IDENTIFIER '(' params ')' compound_stmt
        { $$ = create_func_decl_node($1, $2, $4, $6, line_num); free($2); }
    ;

params
    : param_list    { $$ = $1; }
    | VOID          { $$ = NULL; }
    | /* empty */   { $$ = NULL; }
    ;

param_list
    : param
        { $$ = $1; }
    | param_list ',' param
        { $$ = append_node($1, $3); }
    ;

param
    : type_specifier IDENTIFIER
        { $$ = create_param_node($1, $2, 0, line_num); free($2); }
    | type_specifier '*' IDENTIFIER
        { $$ = create_param_node($1, $3, 1, line_num); free($3); }
    ;

/* ---------- Compound Statement ---------- */

compound_stmt
    : '{' block_item_list '}'
        { $$ = create_compound_stmt_node($2, line_num); }
    ;

block_item_list
    : /* empty */
        { $$ = NULL; }
    | block_item_list block_item
        { $$ = append_node($1, $2); }
    ;

block_item
    : var_declaration   { $$ = $1; }
    | statement         { $$ = $1; }
    ;

/* ---------- Statement List ---------- */

statement_list
    : /* empty */
        { $$ = NULL; }
    | statement_list statement
        { $$ = append_node($1, $2); }
    ;

statement
    : expression_stmt   { $$ = $1; }
    | compound_stmt     { $$ = $1; }
    | selection_stmt    { $$ = $1; }
    | iteration_stmt    { $$ = $1; }
    | return_stmt       { $$ = $1; }
    | break_stmt        { $$ = $1; }
    | continue_stmt     { $$ = $1; }
    | switch_stmt       { $$ = $1; }
    | printf_stmt       { $$ = $1; }
    | scanf_stmt        { $$ = $1; }
    ;

expression_stmt
    : expression ';'
        { $$ = create_node(NODE_EXPR_STMT, line_num);
          $$->children[0] = $1; }
    | ';'
        { $$ = create_node(NODE_EXPR_STMT, line_num); }
    ;

/* ---------- Selection (if-else) ---------- */

selection_stmt
    : IF '(' expression ')' statement %prec LOWER_THAN_ELSE
        { $$ = create_if_node($3, $5, NULL, line_num); }
    | IF '(' expression ')' statement ELSE statement
        { $$ = create_if_node($3, $5, $7, line_num); }
    ;

/* ---------- Iteration (while, for, do-while) ---------- */

iteration_stmt
    : WHILE '(' expression ')' statement
        { $$ = create_while_node($3, $5, line_num); }
    | FOR '(' expression_stmt expression_stmt expression ')' statement
        { $$ = create_for_node($3, $4, $5, $7, line_num); }
    | FOR '(' expression_stmt expression_stmt ')' statement
        { $$ = create_for_node($3, $4, NULL, $6, line_num); }
    | DO statement WHILE '(' expression ')' ';'
        { $$ = create_do_while_node($2, $5, line_num); }
    ;

/* ---------- Return, Break, Continue ---------- */

return_stmt
    : RETURN ';'
        { $$ = create_return_node(NULL, line_num); }
    | RETURN expression ';'
        { $$ = create_return_node($2, line_num); }
    ;

break_stmt
    : BREAK ';'
        { $$ = create_node(NODE_BREAK_STMT, line_num); }
    ;

continue_stmt
    : CONTINUE ';'
        { $$ = create_node(NODE_CONTINUE_STMT, line_num); }
    ;

/* ---------- Switch-Case ---------- */

switch_stmt
    : SWITCH '(' expression ')' '{' case_list '}'
        { $$ = create_switch_node($3, $6, line_num); }
    ;

case_list
    : case_clause
        { $$ = $1; }
    | case_list case_clause
        { $$ = append_node($1, $2); }
    ;

case_clause
    : CASE expression ':' statement_list
        { $$ = create_case_node($2, $4, line_num); }
    | DEFAULT ':' statement_list
        { $$ = create_default_node($3, line_num); }
    ;

/* ---------- Printf / Scanf ---------- */

printf_stmt
    : PRINTF '(' STRING_LIT_TOK printf_args ')' ';'
        { $$ = create_printf_node($3, $4, line_num); free($3); }
    ;

printf_args
    : /* empty */
        { $$ = NULL; }
    | ',' expression printf_args
        { $2->next = $3; $$ = $2; }
    ;

scanf_stmt
    : SCANF '(' STRING_LIT_TOK ',' scanf_args ')' ';'
        { $$ = create_scanf_node($3, $5, line_num); free($3); }
    ;

scanf_args
    : '&' IDENTIFIER
        { $$ = create_address_of_node(
              create_ident_node($2, line_num), line_num);
          free($2); }
    | scanf_args ',' '&' IDENTIFIER
        { ASTNode *addr = create_address_of_node(
              create_ident_node($4, line_num), line_num);
          $$ = append_node($1, addr);
          free($4); }
    ;

/* ============================================================
 *  Expressions (using explicit precedence rules)
 * ============================================================ */

expression
    : assignment_expr   { $$ = $1; }
    ;

assignment_expr
    : logical_or_expr
        { $$ = $1; }
    | unary_expr '=' assignment_expr
        { $$ = create_assign_node($1, $3, line_num); }
    | unary_expr PLUS_ASSIGN assignment_expr
        { $$ = create_compound_assign_node(OP_ADD_ASSIGN, $1, $3, line_num); }
    | unary_expr MINUS_ASSIGN assignment_expr
        { $$ = create_compound_assign_node(OP_SUB_ASSIGN, $1, $3, line_num); }
    | unary_expr TIMES_ASSIGN assignment_expr
        { $$ = create_compound_assign_node(OP_MUL_ASSIGN, $1, $3, line_num); }
    | unary_expr DIVIDE_ASSIGN assignment_expr
        { $$ = create_compound_assign_node(OP_DIV_ASSIGN, $1, $3, line_num); }
    ;

logical_or_expr
    : logical_and_expr
        { $$ = $1; }
    | logical_or_expr OR logical_and_expr
        { $$ = create_binary_node(OP_OR, $1, $3, line_num); }
    ;

logical_and_expr
    : equality_expr
        { $$ = $1; }
    | logical_and_expr AND equality_expr
        { $$ = create_binary_node(OP_AND, $1, $3, line_num); }
    ;

equality_expr
    : relational_expr
        { $$ = $1; }
    | equality_expr EQ relational_expr
        { $$ = create_binary_node(OP_EQ, $1, $3, line_num); }
    | equality_expr NE relational_expr
        { $$ = create_binary_node(OP_NEQ, $1, $3, line_num); }
    ;

relational_expr
    : additive_expr
        { $$ = $1; }
    | relational_expr '<' additive_expr
        { $$ = create_binary_node(OP_LT, $1, $3, line_num); }
    | relational_expr '>' additive_expr
        { $$ = create_binary_node(OP_GT, $1, $3, line_num); }
    | relational_expr LE additive_expr
        { $$ = create_binary_node(OP_LTE, $1, $3, line_num); }
    | relational_expr GE additive_expr
        { $$ = create_binary_node(OP_GTE, $1, $3, line_num); }
    ;

additive_expr
    : multiplicative_expr
        { $$ = $1; }
    | additive_expr '+' multiplicative_expr
        { $$ = create_binary_node(OP_ADD, $1, $3, line_num); }
    | additive_expr '-' multiplicative_expr
        { $$ = create_binary_node(OP_SUB, $1, $3, line_num); }
    ;

multiplicative_expr
    : unary_expr
        { $$ = $1; }
    | multiplicative_expr '*' unary_expr
        { $$ = create_binary_node(OP_MUL, $1, $3, line_num); }
    | multiplicative_expr '/' unary_expr
        { $$ = create_binary_node(OP_DIV, $1, $3, line_num); }
    | multiplicative_expr '%' unary_expr
        { $$ = create_binary_node(OP_MOD, $1, $3, line_num); }
    ;

unary_expr
    : postfix_expr
        { $$ = $1; }
    | '-' unary_expr %prec UNARY
        { $$ = create_unary_node(OP_NEG, $2, line_num); }
    | '!' unary_expr %prec UNARY
        { $$ = create_unary_node(OP_NOT, $2, line_num); }
    | '*' unary_expr %prec UNARY
        { $$ = create_pointer_deref_node($2, line_num); }
    | '&' unary_expr %prec UNARY
        { $$ = create_address_of_node($2, line_num); }
    | INC unary_expr %prec UNARY
        { $$ = create_unary_node(OP_INC, $2, line_num); }
    | DEC unary_expr %prec UNARY
        { $$ = create_unary_node(OP_DEC, $2, line_num); }
    ;

postfix_expr
    : primary_expr
        { $$ = $1; }
    | postfix_expr '.' IDENTIFIER
        { $$ = create_struct_access_node($1, $3, OP_DOT, line_num); free($3); }
    | postfix_expr ARROW IDENTIFIER
        { $$ = create_struct_access_node($1, $3, OP_ARROW, line_num); free($3); }
    ;

primary_expr
    : NUM_LIT
        { $$ = create_int_node($1, line_num); }
    | FLOAT_LIT_TOK
        { $$ = create_float_node($1, line_num); }
    | CHAR_LIT_TOK
        { $$ = create_char_node($1, line_num); }
    | STRING_LIT_TOK
        { $$ = create_string_node($1, line_num); free($1); }
    | IDENTIFIER
        { $$ = create_ident_node($1, line_num); free($1); }
    | IDENTIFIER '(' arg_list_opt ')'
        { $$ = create_func_call_node($1, $3, line_num); free($1); }
    | IDENTIFIER '[' expression ']'
        { $$ = create_array_access_node($1, $3, line_num); free($1); }
    | '(' expression ')'
        { $$ = $2; }
    ;

arg_list_opt
    : /* empty */   { $$ = NULL; }
    | arg_list      { $$ = $1; }
    ;

arg_list
    : expression
        { $$ = $1; }
    | arg_list ',' expression
        { $$ = append_node($1, $3); }
    ;

%%

/* ============================================================
 *  Error handler
 * ============================================================ */
void yyerror(const char *s) {
    fprintf(stderr, "Syntax Error (line %d, col %d): %s\n",
            line_num, col_num, s);
}
