#include "fsops.h"
int main(int argc, char **argv) {
    prog = "cp";
    struct copyopt o = {0};
    int follow = -1, c;
    while ((c = getopt(argc, argv, "fiHLPRrp")) != -1) {
        switch (c) {
        case 'f': o.force = 1; break; case 'i': o.interactive = 1; break; case 'p': o.preserve = 1; break;
        case 'R': case 'r': o.recurse = 1; break;
        case 'H': follow = 1; break; case 'L': follow = 2; break; case 'P': follow = 0; break;
        default: return 2;
        }
    }
    o.follow = follow >= 0 ? follow : o.recurse ? 0 : 2;
    NEXT(argv, argc);
    if (argc < 2) die(2, "missing operand");
    struct stat st;
    int isdir = !stat(argv[argc - 1], &st) && S_ISDIR(st.st_mode);
    if (argc > 2 && !isdir) die(1, "%s: not a directory", argv[argc - 1]);
    for (int i = 0; i < argc - 1; i++) {
        char *dst = isdir ? join(argv[argc - 1], last(argv[i])) : xstrdup(argv[argc - 1]);
        copy(argv[i], dst, &o, 1);
        free(dst);
    }
    return status;
}
