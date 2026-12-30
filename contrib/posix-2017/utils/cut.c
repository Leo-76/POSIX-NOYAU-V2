#include "common.h"
static struct range { long a, b; } *r;
static int nr;
static void parse(char *list) {
    for (char *t = strtok(list, ", \t"); t; t = strtok(NULL, ", \t")) {
        long a = 1, b = LONG_MAX;
        char *e = t;
        if (*e != '-') a = strtol(e, &e, 10);
        if (*e == '-') { if (*++e) b = strtol(e, &e, 10); } else b = a;
        if (*e || a < 1 || b < a) die(2, "invalid list");
        r = xrealloc(r, (size_t)(nr + 1) * sizeof *r);
        r[nr++] = (struct range){a, b};
    }
    if (!nr) die(2, "empty list");
}
static int wanted(long i) { for (int k = 0; k < nr; k++) if (i >= r[k].a && i <= r[k].b) return 1; return 0; }
int main(int argc, char **argv) {
    prog = "cut";
    char mode = 0, delim = '\t';
    int suppress = 0, nsplit = 0, c;
    while ((c = getopt(argc, argv, "b:c:f:d:sn")) != -1) {
        if (c == 'b' || c == 'c' || c == 'f') { if (mode) die(2, "only one list allowed"); mode = (char)c; parse(optarg); }
        else if (c == 'd') { if (strlen(optarg) != 1) die(2, "delimiter must be one byte"); delim = *optarg; }
        else if (c == 's') suppress = 1; else if (c == 'n') nsplit = 1; else return 2;
    }
    (void)nsplit;
    if (!mode) die(2, "a list is required");
    NEXT(argv, argc);
    char *line = NULL; size_t cap = 0; ssize_t len;
    for (int i = 0; i < argc || (!argc && !i); i++) {
        FILE *f = input(argc ? argv[i] : NULL);
        if (!f) continue;
        while ((len = getline(&line, &cap, f)) > 0) {
            if (line[len - 1] == '\n') line[--len] = 0;
            if (mode == 'b') { for (long k = 0; k < len; k++) if (wanted(k + 1)) putchar(line[k]); }
            else if (mode == 'c') {
                long pos = 0;
                for (long k = 0; k < len; k++) { pos += (line[k] & 0xc0) != 0x80; if (wanted(pos)) putchar(line[k]); }
            } else if (!memchr(line, delim, (size_t)len)) { if (suppress) continue; fwrite(line, 1, (size_t)len, stdout); }
            else {
                long field = 1; int printed = 0;
                for (char *p = line;; field++) {
                    char *e = memchr(p, delim, (size_t)(line + len - p));
                    size_t n = e ? (size_t)(e - p) : (size_t)(line + len - p);
                    if (wanted(field)) { if (printed) putchar(delim); fwrite(p, 1, n, stdout); printed = 1; }
                    if (!e) break;
                    p = e + 1;
                }
            }
            putchar('\n');
        }
        release(f);
    }
    return finish();
}
