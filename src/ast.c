/*
 * ast.c - Abstract Syntax Tree implementation
 * Mini C Compiler - ATCD Project
 */

#include "ast.h"

/* ============================================================
 *  String tables for pretty-printing
 * ============================================================ */
static const char *node_type_names[] = {
    "PROGRAM", "VAR_DECL", "ARRAY_DECL", "FUNC_DECL", "PARAM", "STRUCT_DECL",
    "COMPOUND_STMT", "EXPR_STMT", "IF_STMT", "WHILE_STMT", "FOR_STMT",
    "DO_WHILE_STMT", "RETURN_STMT", "BREAK_STMT", "CONTINUE_STMT",
    "SWITCH_STMT", "CASE_STMT", "DEFAULT_STMT", "PRINTF_STMT", "SCANF_STMT",
    "ASSIGN_EXPR", "COMPOUND_ASSIGN_EXPR", "BINARY_EXPR", "UNARY_EXPR",
    "INT_LITERAL", "FLOAT_LITERAL", "CHAR_LITERAL", "STRING_LITERAL",
    "IDENTIFIER", "ARRAY_ACCESS", "FUNC_CALL", "STRUCT_ACCESS",
    "POINTER_DEREF", "ADDRESS_OF"
};

static const char *data_type_names[] = {
    "void", "int", "float", "char", "string",
    "int*", "float*", "char*", "void*", "struct", "unknown"
};

static const char *op_type_names[] = {
    "+", "-", "*", "/", "%",
    "==", "!=", "<", ">", "<=", ">=",
    "&&", "||", "!",
    "-", "*", "&", "++", "--",
    "=", "+=", "-=", "*=", "/=",
    ".", "->"
};

const char *node_type_str(NodeType t) {
    if (t >= 0 && t < NODE_TYPE_COUNT)
        return node_type_names[t];
    return "UNKNOWN_NODE";
}

const char *data_type_str(DataType t) {
    if (t >= TYPE_VOID && t <= TYPE_UNKNOWN)
        return data_type_names[t];
    return "unknown";
}

const char *op_type_str(OpType op) {
    if (op >= OP_ADD && op <= OP_ARROW)
        return op_type_names[op];
    return "?";
}

/* ============================================================
 *  Internal: allocate and zero a new node
 * ============================================================ */
ASTNode *create_node(NodeType type, int line) {
    ASTNode *n = (ASTNode *)calloc(1, sizeof(ASTNode));
    if (!n) { fprintf(stderr, "Error: out of memory\n"); exit(1); }
    n->node_type = type;
    n->data_type = TYPE_UNKNOWN;
    n->line_no   = line;
    return n;
}

/* ============================================================
 *  Literal Nodes
 * ============================================================ */
ASTNode *create_int_node(int value, int line) {
    ASTNode *n = create_node(NODE_INT_LITERAL, line);
    n->val.ival  = value;
    n->data_type = TYPE_INT;
    return n;
}

ASTNode *create_float_node(float value, int line) {
    ASTNode *n = create_node(NODE_FLOAT_LITERAL, line);
    n->val.fval  = value;
    n->data_type = TYPE_FLOAT;
    return n;
}

ASTNode *create_char_node(char value, int line) {
    ASTNode *n = create_node(NODE_CHAR_LITERAL, line);
    n->val.cval  = value;
    n->data_type = TYPE_CHAR;
    return n;
}

ASTNode *create_string_node(const char *value, int line) {
    ASTNode *n = create_node(NODE_STRING_LITERAL, line);
    n->val.sval  = strdup(value);
    n->data_type = TYPE_STRING;
    return n;
}

/* ============================================================
 *  Identifier & Access Nodes
 * ============================================================ */
ASTNode *create_ident_node(const char *name, int line) {
    ASTNode *n = create_node(NODE_IDENTIFIER, line);
    n->name = strdup(name);
    return n;
}

ASTNode *create_array_access_node(const char *name, ASTNode *index, int line) {
    ASTNode *n = create_node(NODE_ARRAY_ACCESS, line);
    n->name = strdup(name);
    n->children[0] = index;
    return n;
}

ASTNode *create_struct_access_node(ASTNode *obj, const char *member, OpType op, int line) {
    ASTNode *n = create_node(NODE_STRUCT_ACCESS, line);
    n->name = strdup(member);
    n->op = op;
    n->children[0] = obj;
    return n;
}

ASTNode *create_pointer_deref_node(ASTNode *expr, int line) {
    ASTNode *n = create_node(NODE_POINTER_DEREF, line);
    n->op = OP_DEREF;
    n->children[0] = expr;
    return n;
}

ASTNode *create_address_of_node(ASTNode *expr, int line) {
    ASTNode *n = create_node(NODE_ADDRESS_OF, line);
    n->op = OP_ADDR;
    n->children[0] = expr;
    return n;
}

/* ============================================================
 *  Operator Nodes
 * ============================================================ */
ASTNode *create_binary_node(OpType op, ASTNode *left, ASTNode *right, int line) {
    ASTNode *n = create_node(NODE_BINARY_EXPR, line);
    n->op = op;
    n->children[0] = left;
    n->children[1] = right;
    return n;
}

ASTNode *create_unary_node(OpType op, ASTNode *operand, int line) {
    ASTNode *n = create_node(NODE_UNARY_EXPR, line);
    n->op = op;
    n->children[0] = operand;
    return n;
}

ASTNode *create_assign_node(ASTNode *lhs, ASTNode *rhs, int line) {
    ASTNode *n = create_node(NODE_ASSIGN_EXPR, line);
    n->op = OP_ASSIGN;
    n->children[0] = lhs;
    n->children[1] = rhs;
    return n;
}

ASTNode *create_compound_assign_node(OpType op, ASTNode *lhs, ASTNode *rhs, int line) {
    ASTNode *n = create_node(NODE_COMPOUND_ASSIGN_EXPR, line);
    n->op = op;
    n->children[0] = lhs;
    n->children[1] = rhs;
    return n;
}

/* ============================================================
 *  Declaration Nodes
 * ============================================================ */
ASTNode *create_var_decl_node(DataType type, const char *name, ASTNode *init, int line) {
    ASTNode *n = create_node(NODE_VAR_DECL, line);
    n->data_type = type;
    n->name = strdup(name);
    n->children[0] = init;   /* may be NULL */
    return n;
}

ASTNode *create_array_decl_node(DataType type, const char *name, int size, int line) {
    ASTNode *n = create_node(NODE_ARRAY_DECL, line);
    n->data_type   = type;
    n->name        = strdup(name);
    n->array_size  = size;
    return n;
}

ASTNode *create_func_decl_node(DataType ret, const char *name,
                               ASTNode *params, ASTNode *body, int line) {
    ASTNode *n = create_node(NODE_FUNC_DECL, line);
    n->data_type    = ret;
    n->name         = strdup(name);
    n->children[0]  = params;   /* linked list of PARAM nodes */
    n->children[1]  = body;     /* COMPOUND_STMT */
    return n;
}

ASTNode *create_param_node(DataType type, const char *name, int is_ptr, int line) {
    ASTNode *n = create_node(NODE_PARAM, line);
    n->data_type = type;
    n->name      = strdup(name);
    n->val.ival  = is_ptr;
    return n;
}

ASTNode *create_struct_decl_node(const char *name, ASTNode *members, int line) {
    ASTNode *n = create_node(NODE_STRUCT_DECL, line);
    n->data_type   = TYPE_STRUCT;
    n->name        = strdup(name);
    n->children[0] = members;
    return n;
}

/* ============================================================
 *  Statement Nodes
 * ============================================================ */
ASTNode *create_compound_stmt_node(ASTNode *stmts, int line) {
    ASTNode *n = create_node(NODE_COMPOUND_STMT, line);
    n->children[0] = stmts;    /* linked list of statements */
    return n;
}

ASTNode *create_if_node(ASTNode *cond, ASTNode *then_b, ASTNode *else_b, int line) {
    ASTNode *n = create_node(NODE_IF_STMT, line);
    n->children[0] = cond;
    n->children[1] = then_b;
    n->children[2] = else_b;   /* may be NULL */
    return n;
}

ASTNode *create_while_node(ASTNode *cond, ASTNode *body, int line) {
    ASTNode *n = create_node(NODE_WHILE_STMT, line);
    n->children[0] = cond;
    n->children[1] = body;
    return n;
}

ASTNode *create_for_node(ASTNode *init, ASTNode *cond, ASTNode *upd,
                          ASTNode *body, int line) {
    ASTNode *n = create_node(NODE_FOR_STMT, line);
    n->children[0] = init;
    n->children[1] = cond;
    n->children[2] = upd;
    n->children[3] = body;
    return n;
}

ASTNode *create_do_while_node(ASTNode *body, ASTNode *cond, int line) {
    ASTNode *n = create_node(NODE_DO_WHILE_STMT, line);
    n->children[0] = body;
    n->children[1] = cond;
    return n;
}

ASTNode *create_return_node(ASTNode *expr, int line) {
    ASTNode *n = create_node(NODE_RETURN_STMT, line);
    n->children[0] = expr;     /* may be NULL */
    return n;
}

ASTNode *create_switch_node(ASTNode *expr, ASTNode *cases, int line) {
    ASTNode *n = create_node(NODE_SWITCH_STMT, line);
    n->children[0] = expr;
    n->children[1] = cases;    /* linked list of CASE/DEFAULT */
    return n;
}

ASTNode *create_case_node(ASTNode *val, ASTNode *stmts, int line) {
    ASTNode *n = create_node(NODE_CASE_STMT, line);
    n->children[0] = val;      /* case value */
    n->children[1] = stmts;    /* linked list of statements */
    return n;
}

ASTNode *create_default_node(ASTNode *stmts, int line) {
    ASTNode *n = create_node(NODE_DEFAULT_STMT, line);
    n->children[0] = stmts;
    return n;
}

ASTNode *create_printf_node(const char *fmt, ASTNode *args, int line) {
    ASTNode *n = create_node(NODE_PRINTF_STMT, line);
    n->val.sval    = strdup(fmt);
    n->children[0] = args;     /* linked list of expressions */
    return n;
}

ASTNode *create_scanf_node(const char *fmt, ASTNode *args, int line) {
    ASTNode *n = create_node(NODE_SCANF_STMT, line);
    n->val.sval    = strdup(fmt);
    n->children[0] = args;     /* linked list of &var expressions */
    return n;
}

/* ============================================================
 *  Function Call
 * ============================================================ */
ASTNode *create_func_call_node(const char *name, ASTNode *args, int line) {
    ASTNode *n = create_node(NODE_FUNC_CALL, line);
    n->name        = strdup(name);
    n->children[0] = args;     /* linked list of arguments */
    return n;
}

/* ============================================================
 *  List Management
 * ============================================================ */
ASTNode *append_node(ASTNode *list, ASTNode *node) {
    if (!list) return node;
    ASTNode *cur = list;
    while (cur->next) cur = cur->next;
    cur->next = node;
    return list;
}

/* ============================================================
 *  Pretty-Print AST
 * ============================================================ */
static void indent_print(int indent) {
    int i;
    for (i = 0; i < indent; i++) {
        if (i % 2 == 0) printf("| ");
        else printf("  ");
    }
}

void print_ast(ASTNode *node, int indent) {
    if (!node) return;

    indent_print(indent);
    printf("%s", node_type_str(node->node_type));

    /* Print extra info based on node type */
    switch (node->node_type) {
        case NODE_INT_LITERAL:
            printf(" : %d", node->val.ival);
            break;
        case NODE_FLOAT_LITERAL:
            printf(" : %.2f", node->val.fval);
            break;
        case NODE_CHAR_LITERAL:
            printf(" : '%c'", node->val.cval);
            break;
        case NODE_STRING_LITERAL:
            printf(" : \"%s\"", node->val.sval);
            break;
        case NODE_IDENTIFIER:
        case NODE_FUNC_CALL:
        case NODE_ARRAY_ACCESS:
            printf(" : %s", node->name);
            break;
        case NODE_VAR_DECL:
        case NODE_ARRAY_DECL:
        case NODE_PARAM:
            printf(" : %s %s", data_type_str(node->data_type), node->name);
            if (node->node_type == NODE_ARRAY_DECL)
                printf("[%d]", node->array_size);
            if (node->node_type == NODE_PARAM && node->val.ival)
                printf(" (pointer)");
            break;
        case NODE_FUNC_DECL:
            printf(" : %s %s()", data_type_str(node->data_type), node->name);
            break;
        case NODE_STRUCT_DECL:
            printf(" : struct %s", node->name);
            break;
        case NODE_STRUCT_ACCESS:
            printf(" : .%s (%s)", node->name, op_type_str(node->op));
            break;
        case NODE_BINARY_EXPR:
        case NODE_UNARY_EXPR:
        case NODE_COMPOUND_ASSIGN_EXPR:
            printf(" : %s", op_type_str(node->op));
            break;
        case NODE_PRINTF_STMT:
        case NODE_SCANF_STMT:
            printf(" : \"%s\"", node->val.sval);
            break;
        default:
            break;
    }

    printf("  (line %d)\n", node->line_no);

    /* Print children */
    {
        int i;
        for (i = 0; i < MAX_CHILDREN; i++) {
            if (node->children[i])
                print_ast(node->children[i], indent + 1);
        }
    }

    /* Print siblings (linked list) */
    if (node->next)
        print_ast(node->next, indent);
}

/* ============================================================
 *  Free AST
 * ============================================================ */
void free_ast(ASTNode *node) {
    int i;
    if (!node) return;
    for (i = 0; i < MAX_CHILDREN; i++)
        free_ast(node->children[i]);
    free_ast(node->next);
    if (node->name) free(node->name);
    if (node->node_type == NODE_STRING_LITERAL ||
        node->node_type == NODE_PRINTF_STMT ||
        node->node_type == NODE_SCANF_STMT) {
        if (node->val.sval) free(node->val.sval);
    }
    free(node);
}
