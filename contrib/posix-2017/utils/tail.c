#include "common.h"
int main(int argc, char **argv) {
    prog = "tail";
    const char *count = "10";
    int bytes = 0, follow = 0, c;
    while ((c = getopt(argc, argv, "n:c:f")) != -1) {
        if (c == 'n') count = optarg, bytes = 0;
        else if (c == 'c') count = optarg, bytes = 1;
        else if (c == 'f') follow = 1;
        else return 2;
    }
    NEXT(argv, argc);
    int from_start = *count == '+';
    long n = number(count + (*count == '+' || *count == '-'), "count");
    FILE *f = input(argc ? argv[0] : NULL);
    if (!f) return 1;
    char *d = NULL;
    size_t len = 0, cap = 0;
    int ch;
    if (from_start) {
        long seen = 1;
        while (seen < n && (ch = getc(f)) != EOF) seen += bytes || ch == '\n';
        while ((ch = getc(f)) != EOF) putchar(ch);
    } else {
        while ((ch = getc(f)) != EOF) {
            if (len == cap) d = xrealloc(d, cap = cap * 2 + 4096);
            d[len++] = (char)ch;
        }
        size_t at = len;
        if (bytes) at = (size_t)n < len ? len - (size_t)n : 0;
        else if (n) {
            long lines = 0;
            while (at > 0) { if (d[at - 1] == '\n' && at != len && ++lines == n) break; at--; }
        }
        if (len > at) fwrite(d + at, 1, len - at, stdout);
    }
    if (follow && (f != stdin || argc)) {
        for (;;) {
            fflush(stdout);
            clearerr(f);
            while ((ch = getc(f)) != EOF) putchar(ch);
            if (ferror(f) || ferror(stdout)) break;
            nanosleep(&(struct timespec){0, 200000000}, NULL);
        }
    }
    release(f);
    return finish();
}
