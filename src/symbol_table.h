/*
 * symbol_table.h - Symbol Table definitions
 * Mini C Compiler - ATCD Project
 *
 * Manages variable/function/struct symbols with scope support.
 * Uses a linked-list per scope with scope stacking.
 */

#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include "ast.h"

/* ============================================================
 *  Symbol Kinds
 * ============================================================ */
typedef enum {
    SYM_VARIABLE,
    SYM_FUNCTION,
    SYM_PARAMETER,
    SYM_ARRAY,
    SYM_STRUCT_TYPE,
    SYM_STRUCT_MEMBER
} SymbolKind;

/* ============================================================
 *  Symbol Entry
 * ============================================================ */
typedef struct Symbol {
    char        *name;
    DataType     data_type;
    SymbolKind   kind;
    int          scope_level;
    int          line_declared;

    /* Function-specific */
    int          param_count;
    DataType     param_types[16];   /* max 16 params */
    DataType     return_type;

    /* Array-specific */
    int          array_size;

    /* Struct-specific */
    char        *struct_type_name;

    /* Pointer flag */
    int          is_pointer;

    struct Symbol *next;            /* linked list */
} Symbol;

/* ============================================================
 *  Scope
 * ============================================================ */
typedef struct Scope {
    Symbol       *symbols;          /* head of symbol list */
    int           level;
    struct Scope *parent;           /* enclosing scope */
} Scope;

/* ============================================================
 *  Symbol Table
 * ============================================================ */
typedef struct {
    Scope *current_scope;
    int    scope_depth;
    int    error_count;
} SymbolTable;

/* ============================================================
 *  API Functions
 * ============================================================ */

/* Lifecycle */
SymbolTable *symtab_create(void);
void         symtab_destroy(SymbolTable *st);

/* Scope management */
void    symtab_enter_scope(SymbolTable *st);
void    symtab_exit_scope(SymbolTable *st);
int     symtab_current_level(SymbolTable *st);

/* Symbol operations */
Symbol *symtab_insert(SymbolTable *st, const char *name, DataType type,
                      SymbolKind kind, int line);
Symbol *symtab_lookup(SymbolTable *st, const char *name);
Symbol *symtab_lookup_current(SymbolTable *st, const char *name);

/* Display */
void    symtab_print(SymbolTable *st);
void    symtab_print_all_scopes(Scope *scope);

#endif /* SYMBOL_TABLE_H */
