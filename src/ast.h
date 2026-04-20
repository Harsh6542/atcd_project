/*
 * ast.h - Abstract Syntax Tree definitions
 * Mini C Compiler - ATCD Project
 *
 * Defines all AST node types, data types, operator types,
 * and function prototypes for tree construction and traversal.
 */

#ifndef AST_H
#define AST_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ============================================================
 *  AST Node Types
 * ============================================================ */
typedef enum {
    /* Program Structure */
    NODE_PROGRAM,

    /* Declarations */
    NODE_VAR_DECL,
    NODE_ARRAY_DECL,
    NODE_FUNC_DECL,
    NODE_PARAM,
    NODE_STRUCT_DECL,

    /* Statements */
    NODE_COMPOUND_STMT,
    NODE_EXPR_STMT,
    NODE_IF_STMT,
    NODE_WHILE_STMT,
    NODE_FOR_STMT,
    NODE_DO_WHILE_STMT,
    NODE_RETURN_STMT,
    NODE_BREAK_STMT,
    NODE_CONTINUE_STMT,
    NODE_SWITCH_STMT,
    NODE_CASE_STMT,
    NODE_DEFAULT_STMT,
    NODE_PRINTF_STMT,
    NODE_SCANF_STMT,

    /* Expressions */
    NODE_ASSIGN_EXPR,
    NODE_COMPOUND_ASSIGN_EXPR,
    NODE_BINARY_EXPR,
    NODE_UNARY_EXPR,
    NODE_INT_LITERAL,
    NODE_FLOAT_LITERAL,
    NODE_CHAR_LITERAL,
    NODE_STRING_LITERAL,
    NODE_IDENTIFIER,
    NODE_ARRAY_ACCESS,
    NODE_FUNC_CALL,
    NODE_STRUCT_ACCESS,
    NODE_POINTER_DEREF,
    NODE_ADDRESS_OF,

    NODE_TYPE_COUNT  /* sentinel */
} NodeType;

/* ============================================================
 *  Data Types (for type checking)
 * ============================================================ */
typedef enum {
    TYPE_VOID,
    TYPE_INT,
    TYPE_FLOAT,
    TYPE_CHAR,
    TYPE_STRING,
    TYPE_INT_PTR,
    TYPE_FLOAT_PTR,
    TYPE_CHAR_PTR,
    TYPE_VOID_PTR,
    TYPE_STRUCT,
    TYPE_UNKNOWN
} DataType;

/* ============================================================
 *  Operator Types
 * ============================================================ */
typedef enum {
    /* Arithmetic */
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD,
    /* Relational */
    OP_EQ, OP_NEQ, OP_LT, OP_GT, OP_LTE, OP_GTE,
    /* Logical */
    OP_AND, OP_OR, OP_NOT,
    /* Unary */
    OP_NEG,            /* unary minus */
    OP_DEREF,          /* pointer dereference * */
    OP_ADDR,           /* address-of & */
    OP_INC, OP_DEC,    /* ++ -- (prefix) */
    /* Assignment */
    OP_ASSIGN,
    OP_ADD_ASSIGN, OP_SUB_ASSIGN,
    OP_MUL_ASSIGN, OP_DIV_ASSIGN,
    /* Member Access */
    OP_DOT,            /* struct.member */
    OP_ARROW           /* ptr->member */
} OpType;

/* ============================================================
 *  AST Node Structure
 * ============================================================ */
#define MAX_CHILDREN 4

typedef struct ASTNode {
    NodeType    node_type;
    DataType    data_type;
    OpType      op;
    int         line_no;

    char       *name;           /* identifier / function / struct name */

    /* Literal values */
    union {
        int     ival;
        float   fval;
        char    cval;
        char   *sval;
    } val;

    int         array_size;     /* for array declarations */

    /* Tree structure */
    struct ASTNode *children[MAX_CHILDREN];
    struct ASTNode *next;       /* linked-list sibling (stmts, params, args) */
} ASTNode;

/* ============================================================
 *  AST Node Creation Functions
 * ============================================================ */

/* Generic */
ASTNode *create_node(NodeType type, int line);

/* Literals */
ASTNode *create_int_node(int value, int line);
ASTNode *create_float_node(float value, int line);
ASTNode *create_char_node(char value, int line);
ASTNode *create_string_node(const char *value, int line);

/* Identifiers & Access */
ASTNode *create_ident_node(const char *name, int line);
ASTNode *create_array_access_node(const char *name, ASTNode *index, int line);
ASTNode *create_struct_access_node(ASTNode *obj, const char *member, OpType op, int line);
ASTNode *create_pointer_deref_node(ASTNode *expr, int line);
ASTNode *create_address_of_node(ASTNode *expr, int line);

/* Operators */
ASTNode *create_binary_node(OpType op, ASTNode *left, ASTNode *right, int line);
ASTNode *create_unary_node(OpType op, ASTNode *operand, int line);
ASTNode *create_assign_node(ASTNode *lhs, ASTNode *rhs, int line);
ASTNode *create_compound_assign_node(OpType op, ASTNode *lhs, ASTNode *rhs, int line);

/* Declarations */
ASTNode *create_var_decl_node(DataType type, const char *name, ASTNode *init, int line);
ASTNode *create_array_decl_node(DataType type, const char *name, int size, int line);
ASTNode *create_func_decl_node(DataType ret, const char *name, ASTNode *params, ASTNode *body, int line);
ASTNode *create_param_node(DataType type, const char *name, int is_ptr, int line);
ASTNode *create_struct_decl_node(const char *name, ASTNode *members, int line);

/* Statements */
ASTNode *create_compound_stmt_node(ASTNode *stmts, int line);
ASTNode *create_if_node(ASTNode *cond, ASTNode *then_b, ASTNode *else_b, int line);
ASTNode *create_while_node(ASTNode *cond, ASTNode *body, int line);
ASTNode *create_for_node(ASTNode *init, ASTNode *cond, ASTNode *upd, ASTNode *body, int line);
ASTNode *create_do_while_node(ASTNode *body, ASTNode *cond, int line);
ASTNode *create_return_node(ASTNode *expr, int line);
ASTNode *create_switch_node(ASTNode *expr, ASTNode *cases, int line);
ASTNode *create_case_node(ASTNode *val, ASTNode *stmts, int line);
ASTNode *create_default_node(ASTNode *stmts, int line);
ASTNode *create_printf_node(const char *fmt, ASTNode *args, int line);
ASTNode *create_scanf_node(const char *fmt, ASTNode *args, int line);

/* Function Calls */
ASTNode *create_func_call_node(const char *name, ASTNode *args, int line);

/* ============================================================
 *  Utility Functions
 * ============================================================ */
ASTNode *append_node(ASTNode *list, ASTNode *node);
void     print_ast(ASTNode *node, int indent);
void     free_ast(ASTNode *node);

const char *node_type_str(NodeType t);
const char *data_type_str(DataType t);
const char *op_type_str(OpType op);

#endif /* AST_H */
