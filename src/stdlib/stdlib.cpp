#include "stdlib.h"

#include <cstdio>

extern "C" {
void print(int x) { printf("%d\n", x); }

int read() {
    int x;
    scanf("%d", &x);
    return x;
}
}
