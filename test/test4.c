/* test4.c - Arrays, Pointers, and Structs */

struct Point {
    int x;
    int y;
};

int main() {
    /* Arrays */
    int arr[10];
    int i;
    int sum = 0;

    for (i = 0; i < 10; i = i + 1) {
        arr[i] = i * 2;
    }

    for (i = 0; i < 10; i = i + 1) {
        sum = sum + arr[i];
    }

    /* Pointers */
    int x = 42;
    int *p;
    p = &x;
    *p = 100;

    /* Structs */
    struct Point pt;
    pt.x = 10;
    pt.y = 20;

    printf("Sum: %d\n", sum);
    printf("x = %d\n", x);
    printf("Point: (%d, %d)\n", pt.x, pt.y);

    return 0;
}
