#include "common.h"
int main(int argc, char **argv) {
    prog = "pwd";
    int physical = 0, c;
    while ((c = getopt(argc, argv, "LP")) != -1) { if (c == '?') return 2; physical = c == 'P'; }
    char buf[PATH_MAX];
    const char *env = getenv("PWD");
    struct stat a, b;
    if (!physical && env && *env == '/' && !strstr(env, "/./") && !strstr(env, "/../") &&
        !stat(env, &a) && !stat(".", &b) && a.st_ino == b.st_ino && a.st_dev == b.st_dev) puts(env);
    else if (getcwd(buf, sizeof buf)) puts(buf);
    else die(1, "%s", strerror(errno));
    return finish();
}
