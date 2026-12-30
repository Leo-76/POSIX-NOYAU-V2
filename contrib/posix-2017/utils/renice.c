#include "common.h"
#include <sys/resource.h>
int main(int argc, char **argv) {
    prog = "renice";
    int which = PRIO_PROCESS, i = 1; long inc = 0; int have = 0;
    for (; i < argc; i++) {
        if (!strcmp(argv[i], "-g")) which = PRIO_PGRP;
        else if (!strcmp(argv[i], "-p")) which = PRIO_PROCESS;
        else if (!strcmp(argv[i], "-u")) which = PRIO_USER;
        else if (!strcmp(argv[i], "-n") && i + 1 < argc) inc = number(argv[++i], "increment"), have = 1;
        else break;
    }
    if (!have || i == argc) die(2, "usage: renice [-g|-p|-u] -n increment ID...");
    for (; i < argc; i++) {
        struct passwd *p = which == PRIO_USER ? getpwnam(argv[i]) : NULL;
        id_t id = p ? p->pw_uid : (id_t)number(argv[i], "ID");
        errno = 0;
        int cur = getpriority(which, id);
        if ((cur == -1 && errno) || setpriority(which, id, cur + (int)inc)) warn(argv[i]);
    }
    return status;
}
