#include "common.h"
static long width = 80;
static int bytes, spaces;
static long advance(long col, unsigned char c) {
    if (bytes) return col + 1;
    if (c == '\b') return col ? col - 1 : 0;
    if (c == '\r') return 0;
    if (c == '\t') return col + 8 - col % 8;
    return col + ((c & 0xc0) != 0x80);
}
int main(int argc, char **argv) {
    prog = "fold";
    int c;
    while ((c = getopt(argc, argv, "bsw:")) != -1) {
        if (c == 'b') bytes = 1; else if (c == 's') spaces = 1; else if (c == 'w') width = number(optarg, "width"); else return 2;
    }
    if (width < 1) die(2, "invalid width");
    NEXT(argv, argc);
    char *out = NULL; size_t cap = 0, len;
    for (int i = 0; i < argc || (!argc && !i); i++) {
        FILE *f = input(argc ? argv[i] : NULL);
        if (!f) continue;
        long col = 0; len = 0;
        int ch;
        while ((ch = getc(f)) != EOF) {
            if (ch == '\n') { fwrite(out, 1, len, stdout); putchar('\n'); len = 0; col = 0; continue; }
            while (advance(col, (unsigned char)ch) > width && len) {
                size_t cut = len;
                if (spaces) for (size_t k = len; k; k--) if (isblank((unsigned char)out[k - 1])) { cut = k; break; }
                fwrite(out, 1, cut, stdout); putchar('\n');
                memmove(out, out + cut, len - cut); len -= cut;
                col = 0;
                for (size_t k = 0; k < len; k++) col = advance(col, (unsigned char)out[k]);
            }
            if (len + 1 > cap) out = xrealloc(out, cap = cap * 2 + 256);
            out[len++] = (char)ch;
            col = advance(col, (unsigned char)ch);
        }
        fwrite(out, 1, len, stdout);
        release(f);
    }
    return finish();
}
