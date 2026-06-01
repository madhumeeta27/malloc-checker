#include <stdlib.h>

void good_example() {
    // ✅ Properly checks for NULL
    int *p = malloc(sizeof(int) * 10);
    if (p == NULL) {
        return;
    }
    *p = 42;
}

void also_good() {
    // ✅ Also fine — uses !p style check
    char *buf = malloc(256);
    if (!buf) {
        return;
    }
    buf[0] = 'A';
}
