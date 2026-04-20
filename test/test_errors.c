/* test_errors.c - Deliberate errors for error-handling demo */

int main() {
    /* ERROR 1: Undeclared variable */
    x = 10;

    /* ERROR 2: Type mismatch */
    int a = 10;
    float b = 3.14;
    char c = 'A';

    /* ERROR 3: Duplicate declaration */
    int a;

    /* ERROR 4: Break outside loop */
    break;

    /* ERROR 5: Continue outside loop */
    continue;

    /* ERROR 6: Undeclared function call */
    int result = undefined_func(1, 2);

    return 0;
}
