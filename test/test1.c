/* test1.c - Variable Declarations and Arithmetic */
/* Tests: int, float, char, initialization, arithmetic ops */

int main() {
    int a = 10;
    int b = 20;
    int c;
    float x = 3.14;
    char ch = 'A';

    c = a + b;
    c = a * b - 5;
    c = (a + b) * (a - b);
    c = a / b + a % b;

    x = x + 1.5;

    return 0;
}
