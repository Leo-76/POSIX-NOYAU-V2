#include "mode.h"
int main(int argc, char **argv) {
    prog = "mkdir";
    int parents = 0, c; const char *mode = NULL;
    while ((c = getopt(argc, argv, "pm:")) != -1) { if (c == 'p') parents = 1; else if (c == 'm') mode = optarg; else return 2; }
    NEXT(argv, argc);
    if (!argc) die(2, "missing operand");
    mode_t mask = umask(0); umask(mask);
    mode_t m = mode ? parse_mode(mode, 0777) : 0;
    for (int i = 0; i < argc; i++) {
        char *p = argv[i];
        if (parents) {
            for (char *s = p + 1; *s; s++) if (*s == '/' && s[1]) {
                *s = 0;
                umask(mask & ~0300);       /* intermediate directories stay usable by us */
                if (mkdir(p, 0777) && errno != EEXIST) warn(p);
                umask(mask);
                *s = '/';
            }
        }
        if (mkdir(p, 0777)) {
            struct stat st;
            if (!(parents && errno == EEXIST && !stat(p, &st) && S_ISDIR(st.st_mode))) warn(p);
        } else if (mode && chmod(p, m)) warn(p);
    }
    return status;
}
