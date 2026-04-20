/*
 * lexer.l - Flex Lexical Analyzer
 * Mini C Compiler - ATCD Project
 *
 * Tokenizes Mini-C source code into tokens for the parser.
 * Handles: keywords, identifiers, literals, operators, delimiters,
 *          comments (single & multi-line), whitespace, and line tracking.
 */

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "parser.tab.h"

int line_num = 1;
int col_num  = 1;

/* Token logging for --tokens mode */
extern int print_tokens;

static void count_cols(const char *text) {
    int i;
    for (i = 0; text[i]; i++) {
        if (text[i] == '\n') { line_num++; col_num = 1; }
        else col_num++;
    }
}

static void log_token(const char *type, const char *value) {
    if (print_tokens)
        printf("  %-4d:%-3d  %-16s  %s\n", line_num, col_num, type, value);
}

%}

/* Definitions */
DIGIT       [0-9]
LETTER      [a-zA-Z_]
ID          {LETTER}({LETTER}|{DIGIT})*
INT_LIT     {DIGIT}+
FLOAT_LIT   {DIGIT}+"."{DIGIT}+
CHAR_LIT    \'[^'\\]\'|\'\\[nrtb0'\\]\'
STRING_LIT  \"[^\"]*\"
WS          [ \t\r]+

%%

 /* ============ Keywords ============ */
"int"       { log_token("KEYWORD", yytext); col_num += yyleng; return INT; }
"float"     { log_token("KEYWORD", yytext); col_num += yyleng; return FLOAT; }
"char"      { log_token("KEYWORD", yytext); col_num += yyleng; return CHAR; }
"void"      { log_token("KEYWORD", yytext); col_num += yyleng; return VOID; }
"if"        { log_token("KEYWORD", yytext); col_num += yyleng; return IF; }
"else"      { log_token("KEYWORD", yytext); col_num += yyleng; return ELSE; }
"while"     { log_token("KEYWORD", yytext); col_num += yyleng; return WHILE; }
"for"       { log_token("KEYWORD", yytext); col_num += yyleng; return FOR; }
"do"        { log_token("KEYWORD", yytext); col_num += yyleng; return DO; }
"return"    { log_token("KEYWORD", yytext); col_num += yyleng; return RETURN; }
"printf"    { log_token("KEYWORD", yytext); col_num += yyleng; return PRINTF; }
"scanf"     { log_token("KEYWORD", yytext); col_num += yyleng; return SCANF; }
"switch"    { log_token("KEYWORD", yytext); col_num += yyleng; return SWITCH; }
"case"      { log_token("KEYWORD", yytext); col_num += yyleng; return CASE; }
"default"   { log_token("KEYWORD", yytext); col_num += yyleng; return DEFAULT; }
"break"     { log_token("KEYWORD", yytext); col_num += yyleng; return BREAK; }
"continue"  { log_token("KEYWORD", yytext); col_num += yyleng; return CONTINUE; }
"struct"    { log_token("KEYWORD", yytext); col_num += yyleng; return STRUCT; }

 /* ============ Literals ============ */
{INT_LIT}   {
    log_token("INT_LITERAL", yytext);
    yylval.ival = atoi(yytext);
    col_num += yyleng;
    return NUM_LIT;
}

{FLOAT_LIT} {
    log_token("FLOAT_LITERAL", yytext);
    yylval.fval = atof(yytext);
    col_num += yyleng;
    return FLOAT_LIT_TOK;
}

{CHAR_LIT}  {
    log_token("CHAR_LITERAL", yytext);
    if (yytext[1] == '\\') {
        switch (yytext[2]) {
            case 'n':  yylval.cval = '\n'; break;
            case 'r':  yylval.cval = '\r'; break;
            case 't':  yylval.cval = '\t'; break;
            case 'b':  yylval.cval = '\b'; break;
            case '0':  yylval.cval = '\0'; break;
            case '\\': yylval.cval = '\\'; break;
            case '\'': yylval.cval = '\''; break;
            default:   yylval.cval = yytext[2]; break;
        }
    } else {
        yylval.cval = yytext[1];
    }
    col_num += yyleng;
    return CHAR_LIT_TOK;
}

{STRING_LIT} {
    log_token("STRING_LITERAL", yytext);
    /* Remove quotes */
    yytext[yyleng - 1] = '\0';
    yylval.sval = strdup(yytext + 1);
    col_num += yyleng;
    return STRING_LIT_TOK;
}

{ID}        {
    log_token("IDENTIFIER", yytext);
    yylval.sval = strdup(yytext);
    col_num += yyleng;
    return IDENTIFIER;
}

 /* ============ Multi-char Operators ============ */
"<="        { log_token("OPERATOR", yytext); col_num += 2; return LE; }
">="        { log_token("OPERATOR", yytext); col_num += 2; return GE; }
"=="        { log_token("OPERATOR", yytext); col_num += 2; return EQ; }
"!="        { log_token("OPERATOR", yytext); col_num += 2; return NE; }
"&&"        { log_token("OPERATOR", yytext); col_num += 2; return AND; }
"||"        { log_token("OPERATOR", yytext); col_num += 2; return OR; }
"+="        { log_token("OPERATOR", yytext); col_num += 2; return PLUS_ASSIGN; }
"-="        { log_token("OPERATOR", yytext); col_num += 2; return MINUS_ASSIGN; }
"*="        { log_token("OPERATOR", yytext); col_num += 2; return TIMES_ASSIGN; }
"/="        { log_token("OPERATOR", yytext); col_num += 2; return DIVIDE_ASSIGN; }
"++"        { log_token("OPERATOR", yytext); col_num += 2; return INC; }
"--"        { log_token("OPERATOR", yytext); col_num += 2; return DEC; }
"->"        { log_token("OPERATOR", yytext); col_num += 2; return ARROW; }

 /* ============ Single-char Operators & Delimiters ============ */
"+"         { log_token("OPERATOR", yytext); col_num++; return '+'; }
"-"         { log_token("OPERATOR", yytext); col_num++; return '-'; }
"*"         { log_token("OPERATOR", yytext); col_num++; return '*'; }
"/"         { log_token("OPERATOR", yytext); col_num++; return '/'; }
"%"         { log_token("OPERATOR", yytext); col_num++; return '%'; }
"<"         { log_token("OPERATOR", yytext); col_num++; return '<'; }
">"         { log_token("OPERATOR", yytext); col_num++; return '>'; }
"="         { log_token("OPERATOR", yytext); col_num++; return '='; }
"!"         { log_token("OPERATOR", yytext); col_num++; return '!'; }
"&"         { log_token("OPERATOR", yytext); col_num++; return '&'; }
"."         { log_token("OPERATOR", yytext); col_num++; return '.'; }
"("         { log_token("DELIMITER", yytext); col_num++; return '('; }
")"         { log_token("DELIMITER", yytext); col_num++; return ')'; }
"{"         { log_token("DELIMITER", yytext); col_num++; return '{'; }
"}"         { log_token("DELIMITER", yytext); col_num++; return '}'; }
"["         { log_token("DELIMITER", yytext); col_num++; return '['; }
"]"         { log_token("DELIMITER", yytext); col_num++; return ']'; }
";"         { log_token("DELIMITER", yytext); col_num++; return ';'; }
","         { log_token("DELIMITER", yytext); col_num++; return ','; }
":"         { log_token("DELIMITER", yytext); col_num++; return ':'; }

 /* ============ Comments ============ */
"//".*      { /* single-line comment: skip */ }

"/*"        {
    /* Multi-line comment */
    int c;
    for (;;) {
        while ((c = input()) != '*' && c != 0) {
            if (c == '\n') { line_num++; col_num = 1; }
            else col_num++;
        }
        if (c == '*') {
            while ((c = input()) == '*') col_num++;
            col_num++;
            if (c == '/') break;
            if (c == '\n') { line_num++; col_num = 1; }
        }
        if (c == 0) {
            fprintf(stderr, "Error (line %d): unterminated comment\n", line_num);
            break;
        }
    }
}

 /* ============ Whitespace ============ */
\n          { line_num++; col_num = 1; }
{WS}        { col_num += yyleng; }

 /* ============ Error ============ */
.           {
    fprintf(stderr, "Lexical Error (line %d, col %d): unexpected character '%s'\n",
            line_num, col_num, yytext);
    col_num++;
}

%%

int yywrap(void) {
    return 1;
}
