# Mini C Compiler

A complete, multi-phase compiler for a subset of the C language, built using **Flex** and **Bison**, and written in C. This project was developed for an Automata Theory & Compiler Design (ATCD) course. 

It also includes a **Premium Web UI Visualizer** to interactively visualize the compiler phases.

## Features

This compiler supports a rich subset of "Mini C", including:
- **Data Types:** `int`, `float`, `char`, `void`
- **Variables & Arrays:** Initializations, 1D arrays
- **Control Flow:** `if-else`, loops (`while`, `for`, `do-while`)
- **Advanced Control Flow:** `switch-case`, `break`, `continue`
- **Functions:** Declarations, calls, parameters, recursion
- **Advanced Types:** Pointers and `struct` definitions
- **Operators:** Arithmetic, relational, logical, compound assignment (`+=`, etc.), inc/dec (`++`, `--`)

## Compiler Phases

The compiler runs through 4 primary phases:
1. **Lexical Analysis (Flex):** Tokenizes the input source code (`lexer.l`).
2. **Syntax Analysis (Bison):** Parses tokens to validate grammar and constructs the Abstract Syntax Tree (AST) (`parser.y`, `ast.c`).
3. **Semantic Analysis:** Validates types, checks variable bounds/scopes, prevents duplicate declarations, and enforces semantic correctness (`semantic.c`, `symbol_table.c`).
4. **Intermediate Code Generation:** Traverses the AST to generate Three-Address Code (TAC) (`codegen.c`).

## Prerequisites

- **GCC** (MinGW on Windows)
- **Flex** and **Bison**
- **Node.js** (for the Web Visualizer)

Ensure `gcc`, `flex`, and `bison` are in your system `PATH`.

## Building the Compiler

To build the compiler on Windows, run the provided batch script mapping to your tools:

```cmd
build.bat
```

This script will run Bison, then Flex, and compile the generated C code with GCC into `minicc.exe`.

## Usage (Command Line)

```cmd
minicc.exe <input.c> [options]
```

### Options
- `--tokens`  : Show the list of generated tokens
- `--ast`     : Show the Abstract Syntax Tree structure
- `--symtab`  : Show the Symbol Table
- `--tac`     : Show the Three-Address Code output
- `--all`     : Show all phases (default behavior)

### Example
```cmd
minicc.exe test\test5.c --tac --symtab
```

## Running the Web Visualizer (Recommended)

The Web Visualizer offers a beautifully crafted graphical interface to trace your source code as it travels through the compiler phases.

1. Build the compiler using `build.bat`.
2. Navigate to the `web` folder:
    ```cmd
    cd web
    ```
3. Install dependencies:
    ```cmd
    npm install
    ```
4. Start the server:
    ```cmd
    npm start
    ```
5. Open your browser and go to `http://localhost:3000`.

## Architecture Details
- **Abstract Syntax Tree (AST):** Defined in `src/ast.h`. Uses a unified `ASTNode` structure that supports n-ary trees for complex language constructs (like structs or switch-case).
- **Symbol Table:** Implemented in `src/symbol_table.c` as an array of linked lists using a simple hashing approach. Includes scope tracking so nested scopes correctly shadow or restore outerscope variables.
- **Three-Address Code (TAC):** Generated in `src/codegen.c`. Supported operations handle pointer dereferencing, arrays, standard arithmetic, conditional branching (`goto`, `ifFalse`), and function calls (`param`, `call`).
