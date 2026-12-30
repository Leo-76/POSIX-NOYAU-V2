#include "common.h"
#include <libgen.h>
int main(int argc, char **argv) {
    prog = "basename";
    if (argc > 1 && !strcmp(argv[1], "--")) argv++, argc--;
    if (argc < 2 || argc > 3) die(2, "usage: basename string [suffix]");
    char *b = *argv[1] ? basename(argv[1]) : argv[1];
    if (argc == 3) {
        size_t n = strlen(b), s = strlen(argv[2]);
        if (s < n && !strcmp(b + n - s, argv[2])) b[n - s] = 0;
    }
    puts(b);
    return finish();
}
