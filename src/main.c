/*
 * main.c - Mini C Compiler Driver
 * Mini C Compiler - ATCD Project
 *
 * Orchestrates all compiler phases:
 *   1. Lexical Analysis (Flex)
 *   2. Syntax Analysis + AST (Bison)
 *   3. Semantic Analysis
 *   4. Three-Address Code Generation
 *
 * Usage: minicc <input.c> [--tokens] [--ast] [--symtab] [--tac] [--all]
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "symbol_table.h"
#include "semantic.h"
#include "codegen.h"

/* From parser */
extern FILE *yyin;
extern ASTNode *ast_root;
extern int yyparse(void);

/* From lexer */
extern int line_num;

/* Token printing flag (used by lexer) */
int print_tokens = 0;

/* ============================================================ */
static void print_banner(void) {
    printf("\n");
    printf("  ============================================================\n");
    printf("  |                                                          |\n");
    printf("  |              MINI C COMPILER  v1.0                       |\n");
    printf("  |          Automata Theory & Compiler Design               |\n");
    printf("  |                                                          |\n");
    printf("  |   Phases: Lexer -> Parser -> Semantic -> Code Gen        |\n");
    printf("  |   Tools:  Flex + Bison + GCC                             |\n");
    printf("  |                                                          |\n");
    printf("  ============================================================\n");
    printf("\n");
}

static void print_usage(const char *prog) {
    printf("Usage: %s <input.c> [options]\n\n", prog);
    printf("Options:\n");
    printf("  --tokens   Show lexical analysis (token list)\n");
    printf("  --ast      Show abstract syntax tree\n");
    printf("  --symtab   Show symbol table\n");
    printf("  --tac      Show three-address code\n");
    printf("  --all      Show all phases (default)\n");
    printf("  --help     Show this help message\n");
    printf("\n");
}

/* ============================================================ */
int main(int argc, char *argv[]) {
    int show_tokens = 0;
    int show_ast    = 0;
    int show_symtab = 0;
    int show_tac    = 0;
    int show_all    = 0;
    char *input_file = NULL;
    int i;

    print_banner();

    /* Parse command-line arguments */
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--tokens") == 0)      show_tokens = 1;
        else if (strcmp(argv[i], "--ast") == 0)     show_ast = 1;
        else if (strcmp(argv[i], "--symtab") == 0)  show_symtab = 1;
        else if (strcmp(argv[i], "--tac") == 0)     show_tac = 1;
        else if (strcmp(argv[i], "--all") == 0)     show_all = 1;
        else if (strcmp(argv[i], "--help") == 0)    { print_usage(argv[0]); return 0; }
        else if (argv[i][0] != '-')                input_file = argv[i];
        else { fprintf(stderr, "Unknown option: %s\n", argv[i]); return 1; }
    }

    if (!input_file) {
        fprintf(stderr, "Error: no input file specified.\n");
        print_usage(argv[0]);
        return 1;
    }

    /* Default: show all */
    if (!show_tokens && !show_ast && !show_symtab && !show_tac)
        show_all = 1;
    if (show_all) {
        show_tokens = show_ast = show_symtab = show_tac = 1;
    }

    /* Open input file */
    yyin = fopen(input_file, "r");
    if (!yyin) {
        fprintf(stderr, "Error: cannot open file '%s'\n", input_file);
        return 1;
    }

    printf("  Input file: %s\n", input_file);
    printf("\n");

    /* ========================================
     * PHASE 1: Lexical Analysis
     * ======================================== */
    if (show_tokens) {
        printf("========== PHASE 1: LEXICAL ANALYSIS ==========\n\n");
        printf("  %-4s:%-3s  %-16s  %s\n", "Line", "Col", "Token Type", "Value");
        printf("  %-4s %-3s  %-16s  %s\n", "----", "---", "----------------", "-----");
        print_tokens = 1;
    }

    /* ========================================
     * PHASE 2: Syntax Analysis (Parsing + AST)
     * ======================================== */
    int parse_result = yyparse();
    print_tokens = 0;

    if (parse_result != 0) {
        fprintf(stderr, "\n  Parsing FAILED. Stopping compilation.\n");
        fclose(yyin);
        return 1;
    }

    printf("\n========== PHASE 2: SYNTAX ANALYSIS ==========\n\n");
    printf("  Parsing completed successfully.\n");

    if (!ast_root) {
        fprintf(stderr, "\n  Error: AST root is NULL.\n");
        fclose(yyin);
        return 1;
    }

    /* Print AST */
    if (show_ast) {
        printf("\n========== ABSTRACT SYNTAX TREE ==========\n\n");
        print_ast(ast_root, 0);
    }

    /* ========================================
     * PHASE 3: Semantic Analysis
     * ======================================== */
    SemanticAnalyzer *sa = semantic_create();
    int sem_errors = semantic_analyze(sa, ast_root);

    if (show_symtab) {
        SymbolTable *st = semantic_get_symtab(sa);
        symtab_print(st);
    }

    /* ========================================
     * PHASE 4: Three-Address Code Generation
     * ======================================== */
    if (sem_errors == 0) {
        if (show_tac) {
            CodeGenerator *cg = codegen_create();
            int instr_count = codegen_generate(cg, ast_root);
            codegen_print(cg);
            codegen_destroy(cg);
        }
    } else {
        printf("\n  Skipping code generation due to %d semantic error(s).\n",
               sem_errors);
    }

    /* ========================================
     * Summary
     * ======================================== */
    printf("\n========== COMPILATION SUMMARY ==========\n\n");
    printf("  Source file : %s\n", input_file);
    printf("  Total lines : %d\n", line_num);
    printf("  Parse       : %s\n", parse_result == 0 ? "SUCCESS" : "FAILED");
    printf("  Semantic    : %d error(s), %d warning(s)\n",
           sa->error_count, sa->warning_count);
    if (sem_errors == 0)
        printf("  Code Gen    : SUCCESS\n");
    else
        printf("  Code Gen    : SKIPPED\n");
    printf("\n  %s\n\n",
           (parse_result == 0 && sem_errors == 0)
           ? ">>> Compilation SUCCESSFUL <<<"
           : ">>> Compilation FAILED <<<");

    /* Cleanup */
    semantic_destroy(sa);
    free_ast(ast_root);
    fclose(yyin);

    return (parse_result == 0 && sem_errors == 0) ? 0 : 1;
}
