#include "common.h"
int main(int argc, char **argv) {
    prog = "paste";
    const char *list = "\t";
    int serial = 0, c;
    while ((c = getopt(argc, argv, "sd:")) != -1) { if (c == 's') serial = 1; else if (c == 'd') list = optarg; else return 2; }
    NEXT(argv, argc);
    if (!argc) die(2, "missing file operand");
    char delims[256]; int nd = 0;          /* -1 entries (\0) mean no delimiter */
    for (const char *p = list; *p && nd < 255; p++) {
        char d = *p;
        if (d == '\\' && p[1]) { d = *++p; d = d == 'n' ? '\n' : d == 't' ? '\t' : d == '0' ? 0 : d; }
        delims[nd++] = d;
    }
    if (!nd) die(2, "empty delimiter list");
    FILE **f = xrealloc(NULL, (size_t)argc * sizeof *f);
    for (int i = 0; i < argc; i++) if (!(f[i] = input(argv[i])) && !serial) return 1;
    int ch;
    if (serial) {
        for (int i = 0; i < argc; i++) {
            if (!f[i]) continue;
            int k = 0, pending = 0;
            while ((ch = getc(f[i])) != EOF) {
                if (pending) { if (delims[k]) putchar(delims[k]); k = (k + 1) % nd; pending = 0; }
                if (ch == '\n') pending = 1; else putchar(ch);
            }
            putchar('\n');
        }
        return finish();
    }
    char *open_ = xrealloc(NULL, (size_t)argc);
    memset(open_, 1, (size_t)argc);
    for (;;) {
        char *out = NULL; size_t len = 0, cap = 0; int any = 0;
#define ADD(x) do { if (len == cap) out = xrealloc(out, cap = cap * 2 + 128); out[len++] = (char)(x); } while (0)
        for (int i = 0; i < argc; i++) {
            if (open_[i]) {
                int got = 0;
                while ((ch = getc(f[i])) != EOF) { got = any = 1; if (ch == '\n') break; ADD(ch); }
                if (!got) open_[i] = 0;
            }
            if (i < argc - 1 && delims[i % nd]) ADD(delims[i % nd]);
        }
        if (!any) break;
        fwrite(out, 1, len, stdout); putchar('\n');
        free(out);
    }
    return finish();
}
