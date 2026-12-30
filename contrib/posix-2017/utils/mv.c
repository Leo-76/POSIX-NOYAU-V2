#include "fsops.h"
int main(int argc, char **argv) {
    prog = "mv";
    int force = 0, ask = 0, c;
    while ((c = getopt(argc, argv, "fi")) != -1) { if (c == 'f') force = 1, ask = 0; else if (c == 'i') ask = 1, force = 0; else return 2; }
    NEXT(argv, argc);
    if (argc < 2) die(2, "missing operand");
    struct stat st;
    int isdir = !stat(argv[argc - 1], &st) && S_ISDIR(st.st_mode);
    if (argc > 2 && !isdir) die(1, "%s: not a directory", argv[argc - 1]);
    for (int i = 0; i < argc - 1; i++) {
        char *dst = isdir ? join(argv[argc - 1], last(argv[i])) : xstrdup(argv[argc - 1]);
        struct stat s, d;
        int exists = !lstat(dst, &d);
        if (lstat(argv[i], &s)) warn(argv[i]);
        else if (exists && s.st_dev == d.st_dev && s.st_ino == d.st_ino) { fprintf(stderr, "mv: same file: %s\n", dst); status = 1; }
        else if (!(exists && !force && (ask || (isatty(0) && !S_ISLNK(d.st_mode) && access(dst, W_OK))) && !yes("overwrite", dst)) &&
                 rename(argv[i], dst)) {
            if (errno != EXDEV) warn(argv[i]);
            else if (exists && remove(dst)) warn(dst);
            else {
                struct copyopt o = {.recurse = 1, .preserve = 1};
                int before = status;
                status = 0;
                if (!copy(argv[i], dst, &o, 0) && !status) removeat(AT_FDCWD, argv[i], argv[i], 1, 0, 1);
                status |= before;
            }
        }
        free(dst);
    }
    return status;
}
