/*
 * semantic.c - Semantic Analyzer implementation
 * Mini C Compiler - ATCD Project
 *
 * Walks the AST and performs:
 *   1. Variable/function declaration tracking
 *   2. Undeclared variable detection
 *   3. Duplicate declaration detection
 *   4. Type checking (assignments, expressions)
 *   5. Function parameter count validation
 *   6. Break/continue context validation
 *   7. Return type checking
 */

#include "semantic.h"
#include <stdarg.h>

/* ============================================================
 *  Internal helpers
 * ============================================================ */
static void sem_error(SemanticAnalyzer *sa, int line, const char *fmt, ...) {
    va_list args;
    fprintf(stderr, "Semantic Error (line %d): ", line);
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fprintf(stderr, "\n");
    sa->error_count++;
}

static void sem_warning(SemanticAnalyzer *sa, int line, const char *fmt, ...) {
    va_list args;
    fprintf(stderr, "Semantic Warning (line %d): ", line);
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fprintf(stderr, "\n");
    sa->warning_count++;
}



/* Forward declarations */
static void analyze_node(SemanticAnalyzer *sa, ASTNode *node);
static DataType analyze_expr(SemanticAnalyzer *sa, ASTNode *node);

/* ============================================================
 *  Check type compatibility
 * ============================================================ */
static int types_compatible(DataType a, DataType b) {
    if (a == b) return 1;
    /* int <-> float implicit conversion */
    if ((a == TYPE_INT && b == TYPE_FLOAT) ||
        (a == TYPE_FLOAT && b == TYPE_INT)) return 1;
    /* int <-> char implicit conversion */
    if ((a == TYPE_INT && b == TYPE_CHAR) ||
        (a == TYPE_CHAR && b == TYPE_INT)) return 1;
    return 0;
}

static DataType promote_type(DataType a, DataType b) {
    if (a == TYPE_FLOAT || b == TYPE_FLOAT) return TYPE_FLOAT;
    if (a == TYPE_INT || b == TYPE_INT) return TYPE_INT;
    return a;
}

/* ============================================================
 *  Analyze Expressions (returns the resulting DataType)
 * ============================================================ */
static DataType analyze_expr(SemanticAnalyzer *sa, ASTNode *node) {
    Symbol *sym;
    DataType left_t, right_t;

    if (!node) return TYPE_VOID;

    switch (node->node_type) {
        case NODE_INT_LITERAL:
            return TYPE_INT;

        case NODE_FLOAT_LITERAL:
            return TYPE_FLOAT;

        case NODE_CHAR_LITERAL:
            return TYPE_CHAR;

        case NODE_STRING_LITERAL:
            return TYPE_STRING;

        case NODE_IDENTIFIER:
            sym = symtab_lookup(sa->symtab, node->name);
            if (!sym) {
                sem_error(sa, node->line_no,
                          "undeclared variable '%s'", node->name);
                return TYPE_UNKNOWN;
            }
            node->data_type = sym->data_type;
            return sym->data_type;

        case NODE_ARRAY_ACCESS:
            sym = symtab_lookup(sa->symtab, node->name);
            if (!sym) {
                sem_error(sa, node->line_no,
                          "undeclared array '%s'", node->name);
                return TYPE_UNKNOWN;
            }
            if (sym->kind != SYM_ARRAY) {
                sem_error(sa, node->line_no,
                          "'%s' is not an array", node->name);
            }
            /* Index must be integer */
            {
                DataType idx = analyze_expr(sa, node->children[0]);
                if (idx != TYPE_INT && idx != TYPE_CHAR) {
                    sem_error(sa, node->line_no,
                              "array index must be integer");
                }
            }
            node->data_type = sym->data_type;
            return sym->data_type;

        case NODE_BINARY_EXPR:
            left_t  = analyze_expr(sa, node->children[0]);
            right_t = analyze_expr(sa, node->children[1]);
            /* Relational/logical operators return int */
            if (node->op >= OP_EQ && node->op <= OP_GTE) {
                if (!types_compatible(left_t, right_t) &&
                    left_t != TYPE_UNKNOWN && right_t != TYPE_UNKNOWN) {
                    sem_warning(sa, node->line_no,
                                "comparing incompatible types %s and %s",
                                data_type_str(left_t), data_type_str(right_t));
                }
                node->data_type = TYPE_INT;
                return TYPE_INT;
            }
            if (node->op == OP_AND || node->op == OP_OR) {
                node->data_type = TYPE_INT;
                return TYPE_INT;
            }
            /* Arithmetic operators */
            if (!types_compatible(left_t, right_t) &&
                left_t != TYPE_UNKNOWN && right_t != TYPE_UNKNOWN) {
                sem_error(sa, node->line_no,
                          "type mismatch in expression: %s %s %s",
                          data_type_str(left_t), op_type_str(node->op),
                          data_type_str(right_t));
            }
            node->data_type = promote_type(left_t, right_t);
            return node->data_type;

        case NODE_UNARY_EXPR:
            left_t = analyze_expr(sa, node->children[0]);
            if (node->op == OP_NOT) {
                node->data_type = TYPE_INT;
                return TYPE_INT;
            }
            node->data_type = left_t;
            return left_t;

        case NODE_ASSIGN_EXPR:
        case NODE_COMPOUND_ASSIGN_EXPR:
            left_t  = analyze_expr(sa, node->children[0]);
            right_t = analyze_expr(sa, node->children[1]);
            if (!types_compatible(left_t, right_t) &&
                left_t != TYPE_UNKNOWN && right_t != TYPE_UNKNOWN) {
                sem_error(sa, node->line_no,
                          "type mismatch in assignment: cannot assign %s to %s",
                          data_type_str(right_t), data_type_str(left_t));
            }
            node->data_type = left_t;
            return left_t;

        case NODE_FUNC_CALL:
            sym = symtab_lookup(sa->symtab, node->name);
            if (!sym) {
                sem_error(sa, node->line_no,
                          "undeclared function '%s'", node->name);
                return TYPE_UNKNOWN;
            }
            if (sym->kind != SYM_FUNCTION) {
                sem_error(sa, node->line_no,
                          "'%s' is not a function", node->name);
                return TYPE_UNKNOWN;
            }
            /* Count and check args */
            {
                int count = 0;
                ASTNode *arg = node->children[0];
                while (arg) {
                    analyze_expr(sa, arg);
                    count++;
                    arg = arg->next;
                }
                if (count != sym->param_count) {
                    sem_error(sa, node->line_no,
                              "function '%s' expects %d arguments, got %d",
                              node->name, sym->param_count, count);
                }
            }
            node->data_type = sym->return_type;
            return sym->return_type;

        case NODE_POINTER_DEREF:
            left_t = analyze_expr(sa, node->children[0]);
            if (left_t == TYPE_INT_PTR) return TYPE_INT;
            if (left_t == TYPE_FLOAT_PTR) return TYPE_FLOAT;
            if (left_t == TYPE_CHAR_PTR) return TYPE_CHAR;
            if (left_t != TYPE_UNKNOWN)
                sem_error(sa, node->line_no,
                          "dereferencing non-pointer type '%s'",
                          data_type_str(left_t));
            return TYPE_UNKNOWN;

        case NODE_ADDRESS_OF:
            left_t = analyze_expr(sa, node->children[0]);
            if (left_t == TYPE_INT) return TYPE_INT_PTR;
            if (left_t == TYPE_FLOAT) return TYPE_FLOAT_PTR;
            if (left_t == TYPE_CHAR) return TYPE_CHAR_PTR;
            return TYPE_VOID_PTR;

        case NODE_STRUCT_ACCESS:
            analyze_expr(sa, node->children[0]);
            /* Simplified: just return unknown for struct members */
            return TYPE_UNKNOWN;

        default:
            return TYPE_UNKNOWN;
    }
}

/* ============================================================
 *  Analyze Statements and Declarations
 * ============================================================ */
static void analyze_node(SemanticAnalyzer *sa, ASTNode *node) {
    Symbol *sym;

    if (!node) return;

    switch (node->node_type) {
        case NODE_PROGRAM:
            /* Analyze all top-level declarations */
            {
                ASTNode *child = node->children[0];
                while (child) {
                    analyze_node(sa, child);
                    child = child->next;
                }
            }
            /* Check for main function */
            sym = symtab_lookup(sa->symtab, "main");
            if (!sym || sym->kind != SYM_FUNCTION) {
                sem_warning(sa, 0, "no 'main' function defined");
            }
            break;

        case NODE_VAR_DECL:
            sym = symtab_insert(sa->symtab, node->name, node->data_type,
                                SYM_VARIABLE, node->line_no);
            /* Check initializer type */
            if (node->children[0] && sym) {
                DataType init_t = analyze_expr(sa, node->children[0]);
                if (!types_compatible(node->data_type, init_t) &&
                    init_t != TYPE_UNKNOWN) {
                    sem_error(sa, node->line_no,
                              "type mismatch in initialization of '%s': "
                              "expected %s, got %s",
                              node->name,
                              data_type_str(node->data_type),
                              data_type_str(init_t));
                }
            }
            break;

        case NODE_ARRAY_DECL:
            sym = symtab_insert(sa->symtab, node->name, node->data_type,
                                SYM_ARRAY, node->line_no);
            if (sym) {
                sym->array_size = node->array_size;
            }
            break;

        case NODE_FUNC_DECL: {
            /* Insert function symbol */
            sym = symtab_insert(sa->symtab, node->name, node->data_type,
                                SYM_FUNCTION, node->line_no);
            if (sym) {
                sym->return_type = node->data_type;
                /* Count params */
                int pc = 0;
                ASTNode *p = node->children[0];
                while (p) { pc++; p = p->next; }
                sym->param_count = pc;
                /* Store param types */
                p = node->children[0];
                pc = 0;
                while (p && pc < 16) {
                    sym->param_types[pc++] = p->data_type;
                    p = p->next;
                }
            }

            /* Enter function scope */
            DataType saved_ret = sa->current_func_return;
            sa->current_func_return = node->data_type;
            symtab_enter_scope(sa->symtab);

            /* Insert params as local variables */
            {
                ASTNode *p = node->children[0];
                while (p) {
                    Symbol *ps = symtab_insert(sa->symtab, p->name,
                                               p->data_type, SYM_PARAMETER,
                                               p->line_no);
                    if (ps && p->val.ival) ps->is_pointer = 1;
                    p = p->next;
                }
            }

            /* Analyze function body */
            analyze_node(sa, node->children[1]);

            symtab_exit_scope(sa->symtab);
            sa->current_func_return = saved_ret;
            break;
        }

        case NODE_STRUCT_DECL:
            sym = symtab_insert(sa->symtab, node->name, TYPE_STRUCT,
                                SYM_STRUCT_TYPE, node->line_no);
            /* Analyze members */
            {
                ASTNode *m = node->children[0];
                while (m) {
                    analyze_node(sa, m);
                    m = m->next;
                }
            }
            break;

        case NODE_COMPOUND_STMT:
            symtab_enter_scope(sa->symtab);
            {
                ASTNode *s = node->children[0];
                while (s) {
                    analyze_node(sa, s);
                    s = s->next;
                }
            }
            symtab_exit_scope(sa->symtab);
            break;

        case NODE_IF_STMT:
            analyze_expr(sa, node->children[0]);
            analyze_node(sa, node->children[1]);
            if (node->children[2])
                analyze_node(sa, node->children[2]);
            break;

        case NODE_WHILE_STMT:
            analyze_expr(sa, node->children[0]);
            sa->in_loop++;
            analyze_node(sa, node->children[1]);
            sa->in_loop--;
            break;

        case NODE_FOR_STMT:
            analyze_node(sa, node->children[0]);  /* init */
            analyze_expr(sa, node->children[1]);   /* cond */
            analyze_expr(sa, node->children[2]);   /* update */
            sa->in_loop++;
            analyze_node(sa, node->children[3]);   /* body */
            sa->in_loop--;
            break;

        case NODE_DO_WHILE_STMT:
            sa->in_loop++;
            analyze_node(sa, node->children[0]);
            sa->in_loop--;
            analyze_expr(sa, node->children[1]);
            break;

        case NODE_SWITCH_STMT:
            analyze_expr(sa, node->children[0]);
            sa->in_switch++;
            {
                ASTNode *c = node->children[1];
                while (c) {
                    analyze_node(sa, c);
                    c = c->next;
                }
            }
            sa->in_switch--;
            break;

        case NODE_CASE_STMT:
            analyze_expr(sa, node->children[0]);
            {
                ASTNode *s = node->children[1];
                while (s) {
                    analyze_node(sa, s);
                    s = s->next;
                }
            }
            break;

        case NODE_DEFAULT_STMT: {
            ASTNode *s = node->children[0];
            while (s) {
                analyze_node(sa, s);
                s = s->next;
            }
            break;
        }

        case NODE_RETURN_STMT: {
            DataType ret_t = TYPE_VOID;
            if (node->children[0])
                ret_t = analyze_expr(sa, node->children[0]);
            if (!types_compatible(sa->current_func_return, ret_t) &&
                ret_t != TYPE_UNKNOWN &&
                sa->current_func_return != TYPE_UNKNOWN) {
                sem_error(sa, node->line_no,
                          "return type mismatch: expected %s, got %s",
                          data_type_str(sa->current_func_return),
                          data_type_str(ret_t));
            }
            break;
        }

        case NODE_BREAK_STMT:
            if (!sa->in_loop && !sa->in_switch)
                sem_error(sa, node->line_no,
                          "'break' used outside of loop or switch");
            break;

        case NODE_CONTINUE_STMT:
            if (!sa->in_loop)
                sem_error(sa, node->line_no,
                          "'continue' used outside of loop");
            break;

        case NODE_PRINTF_STMT:
        case NODE_SCANF_STMT: {
            ASTNode *arg = node->children[0];
            while (arg) {
                analyze_expr(sa, arg);
                arg = arg->next;
            }
            break;
        }

        case NODE_EXPR_STMT:
            analyze_expr(sa, node->children[0]);
            break;

        default:
            /* Try analyzing as expression */
            analyze_expr(sa, node);
            break;
    }
}

/* ============================================================
 *  Public API
 * ============================================================ */
SemanticAnalyzer *semantic_create(void) {
    SemanticAnalyzer *sa = (SemanticAnalyzer *)calloc(1, sizeof(SemanticAnalyzer));
    if (!sa) { fprintf(stderr, "Error: out of memory\n"); exit(1); }
    sa->symtab = symtab_create();
    sa->current_func_return = TYPE_VOID;
    return sa;
}

void semantic_destroy(SemanticAnalyzer *sa) {
    if (!sa) return;
    /* Note: caller may want to keep symtab for printing */
    free(sa);
}

int semantic_analyze(SemanticAnalyzer *sa, ASTNode *root) {
    printf("\n========== SEMANTIC ANALYSIS ==========\n\n");
    analyze_node(sa, root);
    if (sa->error_count == 0) {
        printf("  Semantic analysis completed successfully.\n");
        printf("  Warnings: %d\n", sa->warning_count);
    } else {
        printf("  Semantic analysis found %d error(s) and %d warning(s).\n",
               sa->error_count, sa->warning_count);
    }
    return sa->error_count;
}

SymbolTable *semantic_get_symtab(SemanticAnalyzer *sa) {
    return sa->symtab;
}
