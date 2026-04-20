/*
 * codegen.h - Three-Address Code Generator
 * Mini C Compiler - ATCD Project
 *
 * Generates Three-Address Code (TAC) from the AST.
 * TAC format: result = arg1 op arg2
 */

#ifndef CODEGEN_H
#define CODEGEN_H

#include "ast.h"

/* ============================================================
 *  TAC Instruction Types
 * ============================================================ */
typedef enum {
    TAC_ASSIGN,         /* x = y            */
    TAC_ADD,            /* x = y + z        */
    TAC_SUB,            /* x = y - z        */
    TAC_MUL,            /* x = y * z        */
    TAC_DIV,            /* x = y / z        */
    TAC_MOD,            /* x = y % z        */
    TAC_NEG,            /* x = -y           */
    TAC_EQ,             /* if y == z goto L */
    TAC_NEQ,            /* if y != z goto L */
    TAC_LT,             /* if y < z  goto L */
    TAC_GT,             /* if y > z  goto L */
    TAC_LTE,            /* if y <= z goto L */
    TAC_GTE,            /* if y >= z goto L */
    TAC_AND,            /* x = y && z       */
    TAC_OR,             /* x = y || z       */
    TAC_NOT,            /* x = !y           */
    TAC_LABEL,          /* L:               */
    TAC_GOTO,           /* goto L           */
    TAC_IF_TRUE,        /* if x goto L      */
    TAC_IF_FALSE,       /* ifFalse x goto L */
    TAC_PARAM,          /* param x          */
    TAC_CALL,           /* x = call f, n    */
    TAC_RETURN,         /* return x         */
    TAC_PRINT,          /* print ...        */
    TAC_SCAN,           /* scan ...         */
    TAC_FUNC_BEGIN,     /* function f begin */
    TAC_FUNC_END,       /* function f end   */
    TAC_DEREF,          /* x = *y           */
    TAC_ADDR,           /* x = &y           */
    TAC_DEREF_ASSIGN,   /* *x = y           */
    TAC_ARRAY_LOAD,     /* x = y[i]         */
    TAC_ARRAY_STORE,    /* x[i] = y         */
} TACOp;

/* ============================================================
 *  TAC Instruction
 * ============================================================ */
typedef struct TACInstr {
    TACOp   op;
    char   *result;
    char   *arg1;
    char   *arg2;
    int     line_no;
    struct TACInstr *next;
} TACInstr;

/* ============================================================
 *  Code Generator State
 * ============================================================ */
typedef struct {
    TACInstr *head;             /* first instruction */
    TACInstr *tail;             /* last instruction */
    int       temp_count;       /* for generating t0, t1, ... */
    int       label_count;      /* for generating L0, L1, ... */
    int       instr_count;      /* total instructions emitted */
    char     *break_label;      /* current break target label */
    char     *continue_label;   /* current continue target label */
} CodeGenerator;

/* ============================================================
 *  API Functions
 * ============================================================ */

CodeGenerator *codegen_create(void);
void           codegen_destroy(CodeGenerator *cg);

/* Generate TAC for the entire AST; returns instruction count */
int   codegen_generate(CodeGenerator *cg, ASTNode *root);

/* Print all TAC instructions */
void  codegen_print(CodeGenerator *cg);

/* Helpers */
char *codegen_new_temp(CodeGenerator *cg);
char *codegen_new_label(CodeGenerator *cg);

#endif /* CODEGEN_H */
