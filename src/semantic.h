/*
 * semantic.h - Semantic Analyzer
 * Mini C Compiler - ATCD Project
 *
 * Performs type checking, scope resolution, undeclared/duplicate
 * variable detection, and other context-sensitive checks.
 */

#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"
#include "symbol_table.h"

/* ============================================================
 *  Semantic Analyzer State
 * ============================================================ */
typedef struct {
    SymbolTable *symtab;
    int          error_count;
    int          warning_count;
    DataType     current_func_return;   /* return type of enclosing fn */
    int          in_loop;               /* nonzero if inside while/for/do */
    int          in_switch;             /* nonzero if inside switch */
} SemanticAnalyzer;

/* ============================================================
 *  API Functions
 * ============================================================ */

SemanticAnalyzer *semantic_create(void);
void              semantic_destroy(SemanticAnalyzer *sa);

/* Run analysis on the entire AST; returns error count */
int  semantic_analyze(SemanticAnalyzer *sa, ASTNode *root);

/* Get the populated symbol table after analysis */
SymbolTable *semantic_get_symtab(SemanticAnalyzer *sa);

#endif /* SEMANTIC_H */
