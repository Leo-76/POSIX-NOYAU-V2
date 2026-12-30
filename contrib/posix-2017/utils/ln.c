#include "fsops.h"
int main(int argc, char **argv) {
    prog = "ln";
    int force = 0, sym = 0, follow = 0, c;
    while ((c = getopt(argc, argv, "fsLP")) != -1) {
        if (c == 'f') force = 1; else if (c == 's') sym = 1; else if (c == 'L') follow = AT_SYMLINK_FOLLOW; else if (c == 'P') follow = 0; else return 2;
    }
    NEXT(argv, argc);
    if (argc < 2) die(2, "missing operand");
    struct stat st;
    int isdir = !stat(argv[argc - 1], &st) && S_ISDIR(st.st_mode);
    if (argc > 2 && !isdir) die(1, "%s: not a directory", argv[argc - 1]);
    for (int i = 0; i < argc - 1; i++) {
        char *dst = isdir ? join(argv[argc - 1], last(argv[i])) : xstrdup(argv[argc - 1]);
        struct stat s, d;
        if (force && !lstat(dst, &d)) {
            if (!sym && !stat(argv[i], &s) && s.st_dev == d.st_dev && s.st_ino == d.st_ino) { fprintf(stderr, "ln: same file: %s\n", dst); status = 1; free(dst); continue; }
            if (unlink(dst)) { warn(dst); free(dst); continue; }
        }
        if (sym ? symlink(argv[i], dst) : linkat(AT_FDCWD, argv[i], AT_FDCWD, dst, follow)) warn(dst);
        free(dst);
    }
    return status;
}
