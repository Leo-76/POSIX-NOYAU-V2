#include "common.h"
int main(void) {
    prog = "logname";
    char *n = getlogin();
    if (!n) die(1, "no login name");
    puts(n);
    return finish();
}
