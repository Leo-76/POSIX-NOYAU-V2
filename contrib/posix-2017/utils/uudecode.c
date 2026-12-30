#include "common.h"
static int b64val(int c) {
    return c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1;
}
int main(int argc, char **argv) {
    prog = "uudecode";
    const char *out = NULL; int c;
    while ((c = getopt(argc, argv, "o:")) != -1) { if (c != 'o') return 1; out = optarg; }
    NEXT(argv, argc);
    FILE *f = input(argc ? argv[0] : NULL);
    if (!f) return 1;
    char *line = NULL; size_t cap = 0;
    unsigned mode; int base64 = 0, pos = 0;
    for (;;) {
        if (getline(&line, &cap, f) <= 0) die(1, "no begin line");
        line[strcspn(line, "\n")] = 0;
        if (sscanf(line, "begin-base64 %o %n", &mode, &pos) == 1) { base64 = 1; break; }
        if (sscanf(line, "begin %o %n", &mode, &pos) == 1) break;
    }
    const char *name = out ? out : line + pos;
    FILE *o = !strcmp(name, "/dev/stdout") ? stdout : fopen(name, "w");
    if (!o) die(1, "%s: %s", name, strerror(errno));
    if (o != stdout) fchmod(fileno(o), mode & 0777);
    char *l = NULL; size_t lc = 0; int ended = 0;
    while (getline(&l, &lc, f) > 0) {
        l[strcspn(l, "\r\n")] = 0;
        if (base64) {
            if (!strcmp(l, "====")) { ended = 1; break; }
            unsigned v = 0; int bits = 0;
            for (char *p = l; *p && *p != '='; p++) {
                int x = b64val((unsigned char)*p);
                if (x < 0) continue;
                v = v << 6 | (unsigned)x; bits += 6;
                if (bits >= 8) { bits -= 8; putc((int)(v >> bits & 255), o); }
            }
        } else {
            if (!strcmp(l, "end")) { ended = 1; break; }
            int n = (*l - 32) & 63;
            size_t len = strlen(l), i = 1;
            while (n > 0) {
                unsigned v = 0;
                for (int k = 0; k < 4; k++, i++) v = v << 6 | (i < len ? (unsigned)(l[i] - 32) & 63 : 0);
                for (int k = 16; k >= 0 && n > 0; k -= 8, n--) putc((int)(v >> k & 255), o);
            }
        }
    }
    if (!ended) die(1, "unexpected end of input");
    if (o == stdout) return finish();
    if (fclose(o)) die(1, "write error");
    return 0;
}
