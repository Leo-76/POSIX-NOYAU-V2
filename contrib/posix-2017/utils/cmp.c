#include "common.h"
int main(int argc, char **argv) {
    prog = "cmp";
    int all = 0, quiet = 0, c;
    while ((c = getopt(argc, argv, "ls")) != -1) { if (c == 'l') all = 1; else if (c == 's') quiet = 1; else return 2; }
    NEXT(argv, argc);
    if (argc != 2) die(2, "usage: cmp [-l|-s] file1 file2");
    FILE *a = input(argv[0]), *b = input(argv[1]);
    if (!a || !b) return 2;
    unsigned long long byte = 0, line = 1; int differ = 0;
    for (;;) {
        int x = getc(a), y = getc(b);
        byte++;
        if (x == EOF || y == EOF) {
            if (ferror(a) || ferror(b)) die(2, "read error");
            if (x != y) { if (!quiet) fprintf(stderr, "cmp: EOF on %s\n", argv[x == EOF ? 0 : 1]); return 1; }
            break;
        }
        if (x != y) {
            differ = 1;
            if (quiet) return 1;
            if (!all) { printf("%s %s differ: char %llu, line %llu\n", argv[0], argv[1], byte, line); return 1; }
            printf("%llu %o %o\n", byte, x, y);
        }
        line += x == '\n';
    }
    return finish() ? 2 : differ;
}
