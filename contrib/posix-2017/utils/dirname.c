#include "common.h"
#include <libgen.h>
int main(int argc, char **argv) {
    prog = "dirname";
    if (argc > 1 && !strcmp(argv[1], "--")) argv++, argc--;
    if (argc != 2) die(2, "usage: dirname string");
    puts(dirname(argv[1]));
    return finish();
}
