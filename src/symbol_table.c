/*
 * symbol_table.c - Symbol Table implementation
 * Mini C Compiler - ATCD Project
 */

#include "symbol_table.h"

/* ============================================================
 *  Create / Destroy
 * ============================================================ */
SymbolTable *symtab_create(void) {
    SymbolTable *st = (SymbolTable *)calloc(1, sizeof(SymbolTable));
    if (!st) { fprintf(stderr, "Error: out of memory\n"); exit(1); }
    /* Create global scope (level 0) */
    st->current_scope = (Scope *)calloc(1, sizeof(Scope));
    st->current_scope->level = 0;
    st->scope_depth = 0;
    st->error_count = 0;
    return st;
}

static void free_symbols(Symbol *sym) {
    while (sym) {
        Symbol *tmp = sym;
        sym = sym->next;
        if (tmp->name) free(tmp->name);
        if (tmp->struct_type_name) free(tmp->struct_type_name);
        free(tmp);
    }
}

static void free_scope(Scope *scope) {
    if (!scope) return;
    free_symbols(scope->symbols);
    free(scope);
}

void symtab_destroy(SymbolTable *st) {
    if (!st) return;
    /* Free all scopes from current up to root */
    Scope *s = st->current_scope;
    while (s) {
        Scope *parent = s->parent;
        free_scope(s);
        s = parent;
    }
    free(st);
}

/* ============================================================
 *  Scope Management
 * ============================================================ */
void symtab_enter_scope(SymbolTable *st) {
    Scope *new_scope = (Scope *)calloc(1, sizeof(Scope));
    if (!new_scope) { fprintf(stderr, "Error: out of memory\n"); exit(1); }
    st->scope_depth++;
    new_scope->level  = st->scope_depth;
    new_scope->parent = st->current_scope;
    st->current_scope = new_scope;
}

void symtab_exit_scope(SymbolTable *st) {
    if (!st->current_scope || !st->current_scope->parent) {
        fprintf(stderr, "Warning: cannot exit global scope\n");
        return;
    }
    Scope *old = st->current_scope;
    st->current_scope = old->parent;
    st->scope_depth--;
    /* NOTE: we don't free the old scope so we can print it later */
    /* In production code you would free it here. */
}

int symtab_current_level(SymbolTable *st) {
    return st->scope_depth;
}

/* ============================================================
 *  Insert
 * ============================================================ */
Symbol *symtab_insert(SymbolTable *st, const char *name, DataType type,
                      SymbolKind kind, int line) {
    /* Check for duplicate in current scope */
    Symbol *existing = symtab_lookup_current(st, name);
    if (existing) {
        fprintf(stderr, "Semantic Error (line %d): '%s' already declared in this scope "
                "(previously at line %d)\n", line, name, existing->line_declared);
        st->error_count++;
        return NULL;
    }

    Symbol *sym = (Symbol *)calloc(1, sizeof(Symbol));
    if (!sym) { fprintf(stderr, "Error: out of memory\n"); exit(1); }
    sym->name          = strdup(name);
    sym->data_type     = type;
    sym->kind          = kind;
    sym->scope_level   = st->scope_depth;
    sym->line_declared = line;

    /* Insert at head of current scope's list */
    sym->next = st->current_scope->symbols;
    st->current_scope->symbols = sym;
    return sym;
}

/* ============================================================
 *  Lookup
 * ============================================================ */
Symbol *symtab_lookup(SymbolTable *st, const char *name) {
    Scope *scope = st->current_scope;
    while (scope) {
        Symbol *sym = scope->symbols;
        while (sym) {
            if (strcmp(sym->name, name) == 0) return sym;
            sym = sym->next;
        }
        scope = scope->parent;
    }
    return NULL;
}

Symbol *symtab_lookup_current(SymbolTable *st, const char *name) {
    Symbol *sym = st->current_scope->symbols;
    while (sym) {
        if (strcmp(sym->name, name) == 0) return sym;
        sym = sym->next;
    }
    return NULL;
}

/* ============================================================
 *  Pretty-Print
 * ============================================================ */
static const char *kind_str(SymbolKind k) {
    switch (k) {
        case SYM_VARIABLE:      return "Variable";
        case SYM_FUNCTION:      return "Function";
        case SYM_PARAMETER:     return "Parameter";
        case SYM_ARRAY:         return "Array";
        case SYM_STRUCT_TYPE:   return "Struct";
        case SYM_STRUCT_MEMBER: return "Member";
        default:                return "Unknown";
    }
}

void symtab_print_all_scopes(Scope *scope) {
    if (!scope) return;

    /* Print parent scopes first (global → inner) */
    symtab_print_all_scopes(scope->parent);

    printf("+----------+----------------+----------+-----------+-------+--------+\n");
    printf("| Scope %-2d | Name           | Type     | Kind      | Line  | Extra  |\n",
           scope->level);
    printf("+----------+----------------+----------+-----------+-------+--------+\n");

    Symbol *sym = scope->symbols;
    if (!sym) {
        printf("|          |  (empty)       |          |           |       |        |\n");
    }
    while (sym) {
        printf("| %-8d | %-14s | %-8s | %-9s | %-5d |",
               sym->scope_level, sym->name,
               data_type_str(sym->data_type),
               kind_str(sym->kind),
               sym->line_declared);
        if (sym->kind == SYM_ARRAY)
            printf(" [%d]   ", sym->array_size);
        else if (sym->kind == SYM_FUNCTION)
            printf(" p=%d   ", sym->param_count);
        else if (sym->is_pointer)
            printf(" ptr    ");
        else
            printf("        ");
        printf("|\n");
        sym = sym->next;
    }
    printf("+----------+----------------+----------+-----------+-------+--------+\n\n");
}

void symtab_print(SymbolTable *st) {
    printf("\n========== SYMBOL TABLE ==========\n\n");
    symtab_print_all_scopes(st->current_scope);
}
