/* mesg: permit or deny messages to the terminal. */
#include "common.h"
int main(int argc, char **argv) {
    prog = "mesg";
    const char *t = ttyname(0);
    if (!t) t = ttyname(1);
    if (!t) t = ttyname(2);
    struct stat s;
    if (!t || stat(t, &s)) die(2, "not a terminal");
    if (argc == 1) { puts(s.st_mode & S_IWGRP ? "is y" : "is n"); return s.st_mode & S_IWGRP ? 0 : 1; }
    if (strcmp(argv[1], "y") && strcmp(argv[1], "n")) die(2, "usage: mesg [y|n]");
    mode_t m = argv[1][0] == 'y' ? s.st_mode | S_IWGRP : s.st_mode & ~(mode_t)(S_IWGRP | S_IWOTH);
    if (chmod(t, m & 07777)) die(2, "%s: %s", t, strerror(errno));
    return argv[1][0] == 'y' ? 0 : 1;
}
