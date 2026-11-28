#include "stdlib.h"

#include <cstdio>

extern "C" {
void print(int x) { printf("%d\n", x); }

int input() {
    int x;
    scanf("%d", &x);
    return x;
}
}
