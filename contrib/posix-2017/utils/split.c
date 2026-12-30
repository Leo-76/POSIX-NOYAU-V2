#include "common.h"
int main(int argc, char **argv) {
    prog = "split";
    long lines = 1000, bytes = 0, alen = 2; int c;
    while ((c = getopt(argc, argv, "l:b:a:")) != -1) {
        if (c == 'l') lines = number(optarg, "line count");
        else if (c == 'a') alen = number(optarg, "suffix length");
        else if (c == 'b') {
            char *e; bytes = strtol(optarg, &e, 10);
            if (*e == 'k') bytes *= 1024, e++; else if (*e == 'm') bytes *= 1048576, e++;
            if (*e || bytes < 1) die(1, "invalid byte count");
        } else return 1;
    }
    if (lines < 1 || alen < 1 || alen > 64) die(1, "invalid argument");
    NEXT(argv, argc);
    FILE *in = input(argc ? argv[0] : NULL), *out = NULL;
    if (!in) return 1;
    const char *pre = argc > 1 ? argv[1] : "x";
    char *name = xrealloc(NULL, strlen(pre) + (size_t)alen + 1);
    char suf[65]; memset(suf, 'a', (size_t)alen); suf[alen] = 0;
    int first = 1, ch; long used = 0;
    while ((ch = getc(in)) != EOF) {
        if (!out) {
            if (!first) {
                long i = alen - 1;
                while (i >= 0 && suf[i] == 'z') suf[i--] = 'a';
                if (i < 0) die(1, "output file suffixes exhausted");
                suf[i]++;
            }
            first = 0;
            sprintf(name, "%s%s", pre, suf);
            if (!(out = fopen(name, "w"))) die(1, "%s: %s", name, strerror(errno));
        }
        putc(ch, out);
        if (bytes ? ++used >= bytes : ch == '\n' && ++used >= lines) { if (fclose(out)) die(1, "write error"); out = NULL; used = 0; }
    }
    if (out && fclose(out)) die(1, "write error");
    release(in);
    return status;
}
