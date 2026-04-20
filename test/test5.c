/* test5.c - Switch-Case, Break/Continue, Compound Assignments */

int main() {
    int day = 3;
    int count = 0;
    int i;

    /* Switch-case */
    switch (day) {
        case 1:
            printf("Monday\n");
            break;
        case 2:
            printf("Tuesday\n");
            break;
        case 3:
            printf("Wednesday\n");
            break;
        case 4:
            printf("Thursday\n");
            break;
        case 5:
            printf("Friday\n");
            break;
        default:
            printf("Weekend\n");
            break;
    }

    /* Break in loop */
    for (i = 0; i < 100; i = i + 1) {
        if (i == 10) {
            break;
        }
        count = count + 1;
    }

    /* Continue in loop */
    count = 0;
    for (i = 0; i < 20; i = i + 1) {
        if (i % 2 == 0) {
            continue;
        }
        count = count + 1;
    }

    /* Compound assignments */
    int x = 10;
    x += 5;
    x -= 2;
    x *= 3;
    x /= 2;

    /* Logical operators */
    int a = 1;
    int b = 0;
    if (a && !b) {
        printf("Logic works!\n");
    }
    if (a || b) {
        printf("OR works!\n");
    }

    printf("Count: %d, x: %d\n", count, x);

    return 0;
}
