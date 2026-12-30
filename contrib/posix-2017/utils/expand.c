#include "common.h"
static long stops[128]; static int nstops; static long every = 8;
static void parse(const char *s) {
    while (*s) {
        char *e; long v = strtol(s, &e, 10);
        if (e == s || v < 1 || nstops == 128 || (nstops && v <= stops[nstops - 1])) die(1, "invalid tab list");
        stops[nstops++] = v;
        s = e; while (*s == ',' || isblank((unsigned char)*s)) s++;
    }
    if (nstops == 1) every = stops[0], nstops = 0;
}
/* next tab stop after column col, or -1 beyond an explicit list */
static long next(long col) {
    if (!nstops) return (col / every + 1) * every;
    for (int i = 0; i < nstops; i++) if (stops[i] > col) return stops[i];
    return -1;
}
int main(int argc, char **argv) {
    const char *slash = strrchr(argv[0], '/');
    int un = !strcmp(slash ? slash + 1 : argv[0], "unexpand");
    prog = un ? "unexpand" : "expand";
    int all = 0, c;
    while ((c = getopt(argc, argv, "at:")) != -1) {
        if (c == 't') { parse(optarg); all = 1; }
        else if (c == 'a' && un) all = 1; else return 1;
    }
    NEXT(argv, argc);
    for (int i = 0; i < argc || (!argc && !i); i++) {
        FILE *f = input(argc ? argv[i] : NULL);
        if (!f) continue;
        long col = 0, pending = 0; int ch, leading = 1;      /* pending: blank columns not yet written */
        while ((ch = getc(f)) != EOF) {
            if (!un) {
                if (ch == '\t') { long t = next(col); if (t < 0) t = col + 1; while (col < t) putchar(' '), col++; continue; }
            } else if ((ch == ' ' || ch == '\t') && (all || leading)) {
                long to = ch == ' ' ? col + 1 : next(col);
                if (to < 0) to = col + 1;
                long from = col - pending;
                col = to; pending = col - from;
                /* emit tabs for every stop crossed; a lone space just before a stop stays a space */
                for (long t; (t = next(from)) >= 0 && t <= col && (t - from > 1 || pending > t - from || ch == '\t'); from = t) putchar('\t'), pending = col - t;
                continue;
            }
            while (pending) putchar(' '), pending--;
            putchar(ch);
            if (ch == '\n') col = 0, leading = 1;
            else { if (ch == '\b') col -= col > 0; else col += (ch & 0xc0) != 0x80; leading = 0; }
        }
        while (pending) putchar(' '), pending--;
        release(f);
    }
    return finish();
}
