#include "common.h"
int main(int argc, char **argv) {
    prog = "rmdir";
    int parents = 0, c;
    while ((c = getopt(argc, argv, "p")) != -1) { if (c == 'p') parents = 1; else return 2; }
    NEXT(argv, argc);
    if (!argc) die(2, "missing operand");
    for (int i = 0; i < argc; i++) {
        char *p = argv[i];
        for (;;) {
            if (rmdir(p)) { warn(p); break; }
            if (!parents) break;
            size_t n = strlen(p);
            while (n && p[n - 1] == '/') n--;
            while (n && p[n - 1] != '/') n--;
            while (n && p[n - 1] == '/') n--;
            if (!n) break;
            p[n] = 0;
        }
    }
    return status;
}
