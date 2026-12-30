#include "common.h"
static const struct { const char *n; int s; } tab[] = {
#define S(x) {#x, SIG##x}
    S(HUP), S(INT), S(QUIT), S(ILL), S(TRAP), S(ABRT), S(BUS), S(FPE), S(KILL), S(USR1), S(SEGV), S(USR2), S(PIPE), S(ALRM), S(TERM),
    S(CHLD), S(CONT), S(STOP), S(TSTP), S(TTIN), S(TTOU), S(URG), S(XCPU), S(XFSZ), S(VTALRM), S(PROF), S(WINCH), S(SYS)};
#define N (int)(sizeof tab / sizeof *tab)
static int lookup(const char *s) {
    if (isdigit((unsigned char)*s)) return (int)number(s, "signal");
    if (!strncasecmp(s, "SIG", 3)) s += 3;
    for (int i = 0; i < N; i++) if (!strcasecmp(s, tab[i].n)) return tab[i].s;
    die(2, "unknown signal %s", s);
}
int main(int argc, char **argv) {
    prog = "kill";
    int sig = SIGTERM, i = 1;
    if (argc > 1 && !strcmp(argv[1], "-l")) {
        if (argc == 2) { for (int k = 0; k < N; k++) printf("%s%c", tab[k].n, k == N - 1 ? '\n' : ' '); return finish(); }
        int v = (int)number(argv[2], "status");
        if (v > 128) v -= 128;
        for (int k = 0; k < N; k++) if (tab[k].s == v) { puts(tab[k].n); return finish(); }
        die(2, "unknown signal");
    }
    if (argc > 2 && !strcmp(argv[1], "-s")) sig = lookup(argv[2]), i = 3;
    else if (argc > 1 && argv[1][0] == '-' && strcmp(argv[1], "--")) sig = lookup(argv[1] + 1), i = 2;
    if (i < argc && !strcmp(argv[i], "--")) i++;
    if (i >= argc) die(2, "missing process ID");
    for (; i < argc; i++) if (kill((pid_t)number(argv[i], "process ID"), sig)) warn(argv[i]);
    return status;
}
