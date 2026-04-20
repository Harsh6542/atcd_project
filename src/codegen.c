/*
 * codegen.c - Three-Address Code Generator
 * Mini C Compiler - ATCD Project
 *
 * Generates TAC by recursively walking the AST.
 * Output format examples:
 *   t0 = a + b
 *   if t0 goto L1
 *   goto L2
 *   L1:
 *   param t1
 *   t2 = call foo, 2
 *   return t3
 */

#include "codegen.h"
#include <stdarg.h>

/* ============================================================
 *  Internal helpers
 * ============================================================ */
static void emit(CodeGenerator *cg, TACOp op,
                 const char *result, const char *arg1, const char *arg2,
                 int line) {
    TACInstr *instr = (TACInstr *)calloc(1, sizeof(TACInstr));
    if (!instr) { fprintf(stderr, "Error: out of memory\n"); exit(1); }
    instr->op     = op;
    instr->result = result ? strdup(result) : NULL;
    instr->arg1   = arg1   ? strdup(arg1)   : NULL;
    instr->arg2   = arg2   ? strdup(arg2)   : NULL;
    instr->line_no = line;
    instr->next   = NULL;

    if (!cg->head) {
        cg->head = cg->tail = instr;
    } else {
        cg->tail->next = instr;
        cg->tail = instr;
    }
    cg->instr_count++;
}

char *codegen_new_temp(CodeGenerator *cg) {
    char *buf = (char *)malloc(16);
    sprintf(buf, "t%d", cg->temp_count++);
    return buf;
}

char *codegen_new_label(CodeGenerator *cg) {
    char *buf = (char *)malloc(16);
    sprintf(buf, "L%d", cg->label_count++);
    return buf;
}

/* Helper: convert int to string */
static char *int_to_str(int v) {
    char *buf = (char *)malloc(16);
    sprintf(buf, "%d", v);
    return buf;
}

/* Helper: convert float to string */
static char *float_to_str(float v) {
    char *buf = (char *)malloc(32);
    sprintf(buf, "%.2f", v);
    return buf;
}

/* Helper: convert char to string */
static char *char_to_str(char c) {
    char *buf = (char *)malloc(8);
    sprintf(buf, "'%c'", c);
    return buf;
}

/* Forward declaration */
static char *gen_expr(CodeGenerator *cg, ASTNode *node);
static void  gen_stmt(CodeGenerator *cg, ASTNode *node);

/* ============================================================
 *  Generate code for expressions (returns temp name)
 * ============================================================ */
static TACOp op_to_tac(OpType op) {
    switch (op) {
        case OP_ADD: return TAC_ADD;
        case OP_SUB: return TAC_SUB;
        case OP_MUL: return TAC_MUL;
        case OP_DIV: return TAC_DIV;
        case OP_MOD: return TAC_MOD;
        case OP_EQ:  return TAC_EQ;
        case OP_NEQ: return TAC_NEQ;
        case OP_LT:  return TAC_LT;
        case OP_GT:  return TAC_GT;
        case OP_LTE: return TAC_LTE;
        case OP_GTE: return TAC_GTE;
        case OP_AND: return TAC_AND;
        case OP_OR:  return TAC_OR;
        case OP_NOT: return TAC_NOT;
        case OP_NEG: return TAC_NEG;
        default:     return TAC_ASSIGN;
    }
}

static char *gen_expr(CodeGenerator *cg, ASTNode *node) {
    char *t, *left, *right;

    if (!node) return strdup("0");

    switch (node->node_type) {
        case NODE_INT_LITERAL:
            return int_to_str(node->val.ival);

        case NODE_FLOAT_LITERAL:
            return float_to_str(node->val.fval);

        case NODE_CHAR_LITERAL:
            return char_to_str(node->val.cval);

        case NODE_STRING_LITERAL:
            return strdup(node->val.sval);

        case NODE_IDENTIFIER:
            return strdup(node->name);

        case NODE_BINARY_EXPR:
            left  = gen_expr(cg, node->children[0]);
            right = gen_expr(cg, node->children[1]);
            t = codegen_new_temp(cg);
            emit(cg, op_to_tac(node->op), t, left, right, node->line_no);
            free(left); free(right);
            return t;

        case NODE_UNARY_EXPR:
            left = gen_expr(cg, node->children[0]);
            t = codegen_new_temp(cg);
            if (node->op == OP_NEG)
                emit(cg, TAC_NEG, t, left, NULL, node->line_no);
            else if (node->op == OP_NOT)
                emit(cg, TAC_NOT, t, left, NULL, node->line_no);
            else if (node->op == OP_INC) {
                emit(cg, TAC_ADD, left, left, "1", node->line_no);
                free(left);
                return strdup(left ? left : t);
            } else if (node->op == OP_DEC) {
                emit(cg, TAC_SUB, left, left, "1", node->line_no);
                free(left);
                return strdup(left ? left : t);
            } else {
                emit(cg, TAC_ASSIGN, t, left, NULL, node->line_no);
            }
            free(left);
            return t;

        case NODE_ASSIGN_EXPR:
            right = gen_expr(cg, node->children[1]);
            /* LHS is identifier or array access */
            if (node->children[0]->node_type == NODE_IDENTIFIER) {
                emit(cg, TAC_ASSIGN, node->children[0]->name,
                     right, NULL, node->line_no);
                free(right);
                return strdup(node->children[0]->name);
            } else if (node->children[0]->node_type == NODE_ARRAY_ACCESS) {
                left = gen_expr(cg, node->children[0]->children[0]);
                emit(cg, TAC_ARRAY_STORE, node->children[0]->name,
                     left, right, node->line_no);
                free(left); free(right);
                return strdup(node->children[0]->name);
            } else if (node->children[0]->node_type == NODE_POINTER_DEREF) {
                left = gen_expr(cg, node->children[0]->children[0]);
                emit(cg, TAC_DEREF_ASSIGN, left, right, NULL, node->line_no);
                free(right);
                return left;
            }
            free(right);
            return strdup("?");

        case NODE_COMPOUND_ASSIGN_EXPR: {
            left = gen_expr(cg, node->children[0]);
            right = gen_expr(cg, node->children[1]);
            t = codegen_new_temp(cg);
            TACOp binop = TAC_ADD;
            switch (node->op) {
                case OP_ADD_ASSIGN: binop = TAC_ADD; break;
                case OP_SUB_ASSIGN: binop = TAC_SUB; break;
                case OP_MUL_ASSIGN: binop = TAC_MUL; break;
                case OP_DIV_ASSIGN: binop = TAC_DIV; break;
                default: break;
            }
            emit(cg, binop, t, left, right, node->line_no);
            emit(cg, TAC_ASSIGN, left, t, NULL, node->line_no);
            free(right); free(t);
            return left;
        }

        case NODE_FUNC_CALL: {
            /* Emit params */
            ASTNode *arg = node->children[0];
            int count = 0;
            while (arg) {
                char *a = gen_expr(cg, arg);
                emit(cg, TAC_PARAM, a, NULL, NULL, node->line_no);
                free(a);
                count++;
                arg = arg->next;
            }
            t = codegen_new_temp(cg);
            emit(cg, TAC_CALL, t, node->name,
                 int_to_str(count), node->line_no);
            return t;
        }

        case NODE_ARRAY_ACCESS:
            left = gen_expr(cg, node->children[0]);
            t = codegen_new_temp(cg);
            emit(cg, TAC_ARRAY_LOAD, t, node->name, left, node->line_no);
            free(left);
            return t;

        case NODE_POINTER_DEREF:
            left = gen_expr(cg, node->children[0]);
            t = codegen_new_temp(cg);
            emit(cg, TAC_DEREF, t, left, NULL, node->line_no);
            free(left);
            return t;

        case NODE_ADDRESS_OF:
            left = gen_expr(cg, node->children[0]);
            t = codegen_new_temp(cg);
            emit(cg, TAC_ADDR, t, left, NULL, node->line_no);
            free(left);
            return t;

        default:
            return strdup("?");
    }
}

/* ============================================================
 *  Generate code for statements
 * ============================================================ */
static void gen_stmt(CodeGenerator *cg, ASTNode *node) {
    if (!node) return;

    switch (node->node_type) {
        case NODE_PROGRAM: {
            ASTNode *d = node->children[0];
            while (d) {
                gen_stmt(cg, d);
                d = d->next;
            }
            break;
        }

        case NODE_FUNC_DECL:
            emit(cg, TAC_FUNC_BEGIN, node->name, NULL, NULL, node->line_no);
            /* Generate param declarations */
            {
                ASTNode *p = node->children[0];
                while (p) {
                    emit(cg, TAC_PARAM, p->name, NULL, NULL, p->line_no);
                    p = p->next;
                }
            }
            gen_stmt(cg, node->children[1]);
            emit(cg, TAC_FUNC_END, node->name, NULL, NULL, node->line_no);
            break;

        case NODE_VAR_DECL:
            if (node->children[0]) {
                char *val = gen_expr(cg, node->children[0]);
                emit(cg, TAC_ASSIGN, node->name, val, NULL, node->line_no);
                free(val);
            }
            break;

        case NODE_ARRAY_DECL:
            /* Array declaration — no code needed */
            break;

        case NODE_STRUCT_DECL:
            /* Struct type declaration — no code needed */
            break;

        case NODE_COMPOUND_STMT: {
            ASTNode *s = node->children[0];
            while (s) {
                gen_stmt(cg, s);
                s = s->next;
            }
            break;
        }

        case NODE_EXPR_STMT:
            if (node->children[0]) {
                char *t = gen_expr(cg, node->children[0]);
                free(t);
            }
            break;

        case NODE_IF_STMT: {
            char *cond = gen_expr(cg, node->children[0]);
            char *l_false = codegen_new_label(cg);
            char *l_end   = codegen_new_label(cg);
            emit(cg, TAC_IF_FALSE, l_false, cond, NULL, node->line_no);
            free(cond);
            gen_stmt(cg, node->children[1]);
            if (node->children[2]) {
                emit(cg, TAC_GOTO, l_end, NULL, NULL, node->line_no);
                emit(cg, TAC_LABEL, l_false, NULL, NULL, node->line_no);
                gen_stmt(cg, node->children[2]);
                emit(cg, TAC_LABEL, l_end, NULL, NULL, node->line_no);
            } else {
                emit(cg, TAC_LABEL, l_false, NULL, NULL, node->line_no);
            }
            free(l_false); free(l_end);
            break;
        }

        case NODE_WHILE_STMT: {
            char *l_start = codegen_new_label(cg);
            char *l_end   = codegen_new_label(cg);
            char *saved_break = cg->break_label;
            char *saved_cont  = cg->continue_label;
            cg->break_label    = l_end;
            cg->continue_label = l_start;

            emit(cg, TAC_LABEL, l_start, NULL, NULL, node->line_no);
            {
                char *cond = gen_expr(cg, node->children[0]);
                emit(cg, TAC_IF_FALSE, l_end, cond, NULL, node->line_no);
                free(cond);
            }
            gen_stmt(cg, node->children[1]);
            emit(cg, TAC_GOTO, l_start, NULL, NULL, node->line_no);
            emit(cg, TAC_LABEL, l_end, NULL, NULL, node->line_no);

            cg->break_label    = saved_break;
            cg->continue_label = saved_cont;
            free(l_start); free(l_end);
            break;
        }

        case NODE_FOR_STMT: {
            char *l_start  = codegen_new_label(cg);
            char *l_update = codegen_new_label(cg);
            char *l_end    = codegen_new_label(cg);
            char *saved_break = cg->break_label;
            char *saved_cont  = cg->continue_label;
            cg->break_label    = l_end;
            cg->continue_label = l_update;

            /* Init */
            gen_stmt(cg, node->children[0]);
            emit(cg, TAC_LABEL, l_start, NULL, NULL, node->line_no);
            /* Condition */
            if (node->children[1]) {
                char *cond = gen_expr(cg, node->children[1]);
                emit(cg, TAC_IF_FALSE, l_end, cond, NULL, node->line_no);
                free(cond);
            }
            /* Body */
            gen_stmt(cg, node->children[3]);
            /* Update */
            emit(cg, TAC_LABEL, l_update, NULL, NULL, node->line_no);
            if (node->children[2]) {
                char *upd = gen_expr(cg, node->children[2]);
                free(upd);
            }
            emit(cg, TAC_GOTO, l_start, NULL, NULL, node->line_no);
            emit(cg, TAC_LABEL, l_end, NULL, NULL, node->line_no);

            cg->break_label    = saved_break;
            cg->continue_label = saved_cont;
            free(l_start); free(l_update); free(l_end);
            break;
        }

        case NODE_DO_WHILE_STMT: {
            char *l_start = codegen_new_label(cg);
            char *l_end   = codegen_new_label(cg);
            char *saved_break = cg->break_label;
            char *saved_cont  = cg->continue_label;
            cg->break_label    = l_end;
            cg->continue_label = l_start;

            emit(cg, TAC_LABEL, l_start, NULL, NULL, node->line_no);
            gen_stmt(cg, node->children[0]);
            {
                char *cond = gen_expr(cg, node->children[1]);
                emit(cg, TAC_IF_TRUE, l_start, cond, NULL, node->line_no);
                free(cond);
            }
            emit(cg, TAC_LABEL, l_end, NULL, NULL, node->line_no);

            cg->break_label    = saved_break;
            cg->continue_label = saved_cont;
            free(l_start); free(l_end);
            break;
        }

        case NODE_SWITCH_STMT: {
            char *l_end = codegen_new_label(cg);
            char *saved_break = cg->break_label;
            cg->break_label = l_end;
            char *expr_val = gen_expr(cg, node->children[0]);

            /* Generate case checks */
            ASTNode *c = node->children[1];
            while (c) {
                if (c->node_type == NODE_CASE_STMT) {
                    char *case_label = codegen_new_label(cg);
                    char *next_label = codegen_new_label(cg);
                    char *case_val = gen_expr(cg, c->children[0]);
                    char *t = codegen_new_temp(cg);
                    emit(cg, TAC_EQ, t, expr_val, case_val, c->line_no);
                    emit(cg, TAC_IF_FALSE, next_label, t, NULL, c->line_no);
                    free(case_val); free(t);
                    /* Case body */
                    {
                        ASTNode *s = c->children[1];
                        while (s) {
                            gen_stmt(cg, s);
                            s = s->next;
                        }
                    }
                    emit(cg, TAC_LABEL, next_label, NULL, NULL, c->line_no);
                    free(case_label); free(next_label);
                } else if (c->node_type == NODE_DEFAULT_STMT) {
                    ASTNode *s = c->children[0];
                    while (s) {
                        gen_stmt(cg, s);
                        s = s->next;
                    }
                }
                c = c->next;
            }
            emit(cg, TAC_LABEL, l_end, NULL, NULL, node->line_no);
            cg->break_label = saved_break;
            free(expr_val); free(l_end);
            break;
        }

        case NODE_RETURN_STMT: {
            if (node->children[0]) {
                char *val = gen_expr(cg, node->children[0]);
                emit(cg, TAC_RETURN, val, NULL, NULL, node->line_no);
                free(val);
            } else {
                emit(cg, TAC_RETURN, NULL, NULL, NULL, node->line_no);
            }
            break;
        }

        case NODE_BREAK_STMT:
            if (cg->break_label)
                emit(cg, TAC_GOTO, cg->break_label, NULL, NULL, node->line_no);
            break;

        case NODE_CONTINUE_STMT:
            if (cg->continue_label)
                emit(cg, TAC_GOTO, cg->continue_label, NULL, NULL, node->line_no);
            break;

        case NODE_PRINTF_STMT: {
            /* Emit each arg, then print */
            ASTNode *arg = node->children[0];
            while (arg) {
                char *a = gen_expr(cg, arg);
                emit(cg, TAC_PARAM, a, NULL, NULL, node->line_no);
                free(a);
                arg = arg->next;
            }
            emit(cg, TAC_PRINT, node->val.sval, NULL, NULL, node->line_no);
            break;
        }

        case NODE_SCANF_STMT: {
            ASTNode *arg = node->children[0];
            while (arg) {
                char *a = gen_expr(cg, arg);
                emit(cg, TAC_PARAM, a, NULL, NULL, node->line_no);
                free(a);
                arg = arg->next;
            }
            emit(cg, TAC_SCAN, node->val.sval, NULL, NULL, node->line_no);
            break;
        }

        default:
            /* Try as expression statement */
            {
                char *t = gen_expr(cg, node);
                free(t);
            }
            break;
    }
}

/* ============================================================
 *  Print TAC
 * ============================================================ */
static const char *tac_op_str(TACOp op) {
    switch (op) {
        case TAC_ASSIGN:       return "=";
        case TAC_ADD:          return "+";
        case TAC_SUB:          return "-";
        case TAC_MUL:          return "*";
        case TAC_DIV:          return "/";
        case TAC_MOD:          return "%%";
        case TAC_NEG:          return "neg";
        case TAC_EQ:           return "==";
        case TAC_NEQ:          return "!=";
        case TAC_LT:           return "<";
        case TAC_GT:           return ">";
        case TAC_LTE:          return "<=";
        case TAC_GTE:          return ">=";
        case TAC_AND:          return "&&";
        case TAC_OR:           return "||";
        case TAC_NOT:          return "!";
        case TAC_LABEL:        return "label";
        case TAC_GOTO:         return "goto";
        case TAC_IF_TRUE:      return "if_true";
        case TAC_IF_FALSE:     return "if_false";
        case TAC_PARAM:        return "param";
        case TAC_CALL:         return "call";
        case TAC_RETURN:       return "return";
        case TAC_PRINT:        return "print";
        case TAC_SCAN:         return "scan";
        case TAC_FUNC_BEGIN:   return "func_begin";
        case TAC_FUNC_END:     return "func_end";
        case TAC_DEREF:        return "deref";
        case TAC_ADDR:         return "addr";
        case TAC_DEREF_ASSIGN: return "deref_assign";
        case TAC_ARRAY_LOAD:   return "array_load";
        case TAC_ARRAY_STORE:  return "array_store";
        default:               return "?";
    }
}

void codegen_print(CodeGenerator *cg) {
    printf("\n========== THREE-ADDRESS CODE ==========\n\n");
    int num = 0;
    TACInstr *instr = cg->head;
    while (instr) {
        printf("  %3d: ", num++);
        switch (instr->op) {
            case TAC_LABEL:
                printf("%s:", instr->result);
                break;
            case TAC_GOTO:
                printf("goto %s", instr->result);
                break;
            case TAC_IF_TRUE:
                printf("if %s goto %s", instr->arg1, instr->result);
                break;
            case TAC_IF_FALSE:
                printf("ifFalse %s goto %s", instr->arg1, instr->result);
                break;
            case TAC_PARAM:
                printf("param %s", instr->result);
                break;
            case TAC_CALL:
                printf("%s = call %s, %s", instr->result, instr->arg1, instr->arg2);
                break;
            case TAC_RETURN:
                if (instr->result)
                    printf("return %s", instr->result);
                else
                    printf("return");
                break;
            case TAC_FUNC_BEGIN:
                printf("\nfunction %s:", instr->result);
                break;
            case TAC_FUNC_END:
                printf("end function %s", instr->result);
                break;
            case TAC_ASSIGN:
                printf("%s = %s", instr->result, instr->arg1);
                break;
            case TAC_NEG:
                printf("%s = -%s", instr->result, instr->arg1);
                break;
            case TAC_NOT:
                printf("%s = !%s", instr->result, instr->arg1);
                break;
            case TAC_PRINT:
                printf("print \"%s\"", instr->result);
                break;
            case TAC_SCAN:
                printf("scan \"%s\"", instr->result);
                break;
            case TAC_DEREF:
                printf("%s = *%s", instr->result, instr->arg1);
                break;
            case TAC_ADDR:
                printf("%s = &%s", instr->result, instr->arg1);
                break;
            case TAC_DEREF_ASSIGN:
                printf("*%s = %s", instr->result, instr->arg1);
                break;
            case TAC_ARRAY_LOAD:
                printf("%s = %s[%s]", instr->result, instr->arg1, instr->arg2);
                break;
            case TAC_ARRAY_STORE:
                printf("%s[%s] = %s", instr->result, instr->arg1, instr->arg2);
                break;
            default:
                /* Binary operations: result = arg1 op arg2 */
                printf("%s = %s %s %s", instr->result,
                       instr->arg1, tac_op_str(instr->op), instr->arg2);
                break;
        }
        printf("\n");
        instr = instr->next;
    }
    printf("\n  Total instructions: %d\n", cg->instr_count);
}

/* ============================================================
 *  Public API
 * ============================================================ */
CodeGenerator *codegen_create(void) {
    CodeGenerator *cg = (CodeGenerator *)calloc(1, sizeof(CodeGenerator));
    if (!cg) { fprintf(stderr, "Error: out of memory\n"); exit(1); }
    return cg;
}

void codegen_destroy(CodeGenerator *cg) {
    if (!cg) return;
    TACInstr *instr = cg->head;
    while (instr) {
        TACInstr *tmp = instr;
        instr = instr->next;
        if (tmp->result) free(tmp->result);
        if (tmp->arg1) free(tmp->arg1);
        if (tmp->arg2) free(tmp->arg2);
        free(tmp);
    }
    free(cg);
}

int codegen_generate(CodeGenerator *cg, ASTNode *root) {
    gen_stmt(cg, root);
    return cg->instr_count;
}
