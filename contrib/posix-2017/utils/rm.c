#include "fsops.h"
int main(int argc, char **argv) {
    prog = "rm";
    int force = 0, ask = 0, rec = 0, c;
    while ((c = getopt(argc, argv, "fiRr")) != -1) {
        if (c == 'f') force = 1, ask = 0; else if (c == 'i') ask = 1, force = 0; else if (c == 'r' || c == 'R') rec = 1; else return 2;
    }
    NEXT(argv, argc);
    if (!argc && !force) die(2, "missing operand");
    for (int i = 0; i < argc; i++) {
        const char *b = last(argv[i]);
        if (!strcmp(b, ".") || !strcmp(b, "..") || !strcmp(b, "/")) { fprintf(stderr, "rm: refusing to remove %s\n", argv[i]); status = 1; continue; }
        removeat(AT_FDCWD, argv[i], argv[i], force, ask, rec);
    }
    return status;
}
