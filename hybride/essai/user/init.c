/* Premier processus : lance les essais, ou le shell (relance s'il s'arrete). */
#include "u.h"
static int lance(const char *prog, const char *arg)
{
    int p = fork();
    if (!p) {
        char *av[] = { (char *)prog, (char *)arg, 0 };
        execv(prog, av);
        quitte(127);
    }
    return p;
}
int main(int argc, char **argv)
{
    int essai = argc > 1 && !strcmp(argv[1], "essai"), st;
    int p = essai ? lance("/bin/essais", "tout") : lance("/bin/sh", 0);
    for (;;) {                                 /* adopte et enterre les orphelins */
        int q = attend(&st);
        if (q != p) continue;
        if (essai) { printf("init : essais termines, code %d\n", st); eteint(); }
        printf("init : le shell s'est arrete, il repart\n");
        p = lance("/bin/sh", 0);
    }
}
