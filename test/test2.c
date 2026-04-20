/* test2.c - Control Flow: if-else, while, for, do-while */

int main() {
    int i;
    int sum = 0;
    int n = 10;

    /* if-else */
    if (n > 0) {
        sum = 1;
    } else {
        sum = 0;
    }

    /* nested if */
    if (n > 100) {
        sum = 100;
    } else if (n > 50) {
        sum = 50;
    } else {
        sum = n;
    }

    /* while loop */
    i = 0;
    while (i < n) {
        sum = sum + i;
        i = i + 1;
    }

    /* for loop */
    sum = 0;
    for (i = 1; i <= n; i = i + 1) {
        sum = sum + i;
    }

    /* do-while */
    i = 0;
    do {
        sum = sum + 1;
        i = i + 1;
    } while (i < 5);

    return sum;
}
