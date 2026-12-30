#include "common.h"
#include <wchar.h>
int main(int argc, char **argv) {
    prog = "wc";
    setlocale(LC_ALL, "");
    int l = 0, w = 0, b = 0, m = 0, c;
    while ((c = getopt(argc, argv, "lwcm")) != -1) {
        if (c == 'l') l = 1; else if (c == 'w') w = 1; else if (c == 'c') b = 1, m = 0; else if (c == 'm') m = 1, b = 0; else return 2;
    }
    if (!l && !w && !b && !m) l = w = b = 1;
    NEXT(argv, argc);
    unsigned long long tl = 0, tw = 0, tc = 0;
#define SHOW(L, W, C, name) do { const char *sep = ""; if (l) printf("%llu", L), sep = " "; if (w) printf("%s%llu", sep, W), sep = " "; \
    if (b || m) printf("%s%llu", sep, C); if (name) printf(" %s", (const char *)name); putchar('\n'); } while (0)
    for (int i = 0; i < argc || (!argc && !i); i++) {
        FILE *f = input(argc ? argv[i] : NULL);
        if (!f) continue;
        unsigned long long nl = 0, nw = 0, nc = 0;
        int ch, inword = 0;
        while ((ch = getc(f)) != EOF) {
            if (!m || (ch & 0xc0) != 0x80) nc++;
            nl += ch == '\n';
            if (isspace(ch)) inword = 0;
            else if (!inword) inword = 1, nw++;
        }
        release(f);
        SHOW(nl, nw, nc, argc ? argv[i] : NULL);
        tl += nl; tw += nw; tc += nc;
    }
    if (argc > 1) SHOW(tl, tw, tc, "total");
    return finish();
}
