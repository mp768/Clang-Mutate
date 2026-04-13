#include <stdio.h>
#include "some_header.h"

int main() {
    printf("Hello World!\n");

    int a = add(2, 3);
    int b = a - 54;
    int c = a * b;
    int d = c / (a + 30);

    printf("a: %d, b: %d, c: %d, d: %d\n", a, b, c, d);

    return 0;
}