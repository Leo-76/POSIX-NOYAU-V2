/* uuidgen [-n nombre] : identifiants uniques de version 4 (tires au hasard, RFC 9562) */
#include "libc.h"
#include "unistd.h"
#include <sys/uuid.h>

int main(int ac, char **av)
{
    long n = 1;
    int c;
    while ((c = getopt(ac, av, "n:")) != -1) {
        char *f;
        if (c != 'n') goto usage;
        n = strtol(optarg, &f, 10);
        if (*f || n < 1 || n > 2048) { dprintf(2, "uuidgen: nombre de 1 a 2048\n"); return 1; }
    }
    if (optind != ac) goto usage;
    while (n--) {
        struct uuid u;
        if (uuidgen(&u, 1)) { perror("uuidgen"); return 1; }
        const unsigned char *o = u.o;
        for (int i = 0; i < 16; i++) printf("%s%02x", i == 4 || i == 6 || i == 8 || i == 10 ? "-" : "", o[i]);
        putchar('\n');
    }
    return fflush(stdout) ? 1 : 0;
usage:
    dprintf(2, "usage: uuidgen [-n nombre]\n");
    return 1;
}
