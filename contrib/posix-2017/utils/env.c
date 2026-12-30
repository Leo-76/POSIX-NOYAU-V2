#include "common.h"
extern char **environ;
int main(int argc, char **argv) {
    prog = "env";
    int i = 1;
    static char *empty[] = {NULL};
    for (; i < argc && argv[i][0] == '-'; i++) {
        if (!strcmp(argv[i], "--")) { i++; break; }
        if (!strcmp(argv[i], "-i") || !strcmp(argv[i], "-")) environ = empty;
        else die(125, "unknown option %s", argv[i]);
    }
    for (; i < argc && strchr(argv[i], '='); i++) if (putenv(argv[i])) die(125, "cannot set %s", argv[i]);
    if (i == argc) { for (char **e = environ; e && *e; e++) puts(*e); return finish(); }
    execvp(argv[i], argv + i);
    int code = errno == ENOENT ? 127 : 126;
    die(code, "%s: %s", argv[i], strerror(errno));
}
