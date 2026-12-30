#include "common.h"
int main(void) {
    char *n = ttyname(0);
    puts(n ? n : "not a tty");
    if (fflush(stdout)) return 3;
    return !n;
}
