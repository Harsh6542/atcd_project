/* test3.c - Functions */

int add(int a, int b) {
    return a + b;
}

int factorial(int n) {
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}

float average(float x, float y) {
    float sum;
    sum = x + y;
    return sum / 2.0;
}

void greet() {
    printf("Hello, World!\n");
    return;
}

int main() {
    int result;
    float avg;

    result = add(10, 20);
    result = factorial(5);
    avg = average(3.5, 7.5);
    greet();

    printf("Result: %d\n", result);
    printf("Average: %f\n", avg);

    return 0;
}
