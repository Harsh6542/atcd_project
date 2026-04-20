@echo off
REM ============================================================
REM  build.bat - Mini C Compiler Build Script (Windows)
REM  ATCD Project
REM ============================================================

echo.
echo  ========================================
echo   Mini C Compiler - Build Script
echo  ========================================
echo.

REM Check tools
where bison >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: bison not found in PATH.
    echo Please install Bison and add it to your PATH.
    exit /b 1
)

where flex >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: flex not found in PATH.
    echo Please install Flex and add it to your PATH.
    exit /b 1
)

where gcc >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: gcc not found in PATH.
    echo Please install MinGW GCC and add it to your PATH.
    exit /b 1
)

REM Navigate to src directory
cd /d "%~dp0src"

echo [1/3] Running Bison on parser.y ...
bison -d parser.y
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: Bison failed!
    cd /d "%~dp0"
    exit /b 1
)
echo       Generated: parser.tab.c, parser.tab.h

echo [2/3] Running Flex on lexer.l ...
flex lexer.l
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: Flex failed!
    cd /d "%~dp0"
    exit /b 1
)
echo       Generated: lex.yy.c

echo [3/3] Compiling with GCC ...
gcc -o ..\minicc.exe main.c ast.c symbol_table.c semantic.c codegen.c parser.tab.c lex.yy.c -lm
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: Compilation failed!
    cd /d "%~dp0"
    exit /b 1
)
echo       Generated: minicc.exe

cd /d "%~dp0"

echo.
echo  ========================================
echo   BUILD SUCCESSFUL!
echo   Output: minicc.exe
echo.
echo   Usage: minicc.exe test\test1.c --all
echo  ========================================
echo.
