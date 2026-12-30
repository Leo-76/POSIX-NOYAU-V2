#include "common.h"
#include <sys/utsname.h>
int main(int argc, char **argv) {
    prog = "uname";
    int m = 0, c;
    while ((c = getopt(argc, argv, "amnrsv")) != -1) {
        if (c == 'a') m = 31; else if (c == 's') m |= 1; else if (c == 'n') m |= 2; else if (c == 'r') m |= 4;
        else if (c == 'v') m |= 8; else if (c == 'm') m |= 16; else return 1;
    }
    struct utsname u;
    if (uname(&u)) die(1, "%s", strerror(errno));
    const char *f[] = {u.sysname, u.nodename, u.release, u.version, u.machine};
    if (!m) m = 1;
    for (int i = 0, first = 1; i < 5; i++) if (m >> i & 1) printf("%s%s", first ? "" : " ", f[i]), first = 0;
    putchar('\n');
    return finish();
}
