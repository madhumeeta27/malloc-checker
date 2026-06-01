#include <stdlib.h>

void bad_example() {
    // ❌ No NULL check — checker should warn here
    int *p = malloc(sizeof(int) * 10);
    *p = 42;
}

void also_bad() {
    // ❌ Also no NULL check
    char *buf;
    buf = malloc(256);
    buf[0] = 'A';
}
