#include "common.h"
int main(int argc, char **argv) {
    prog = "strings";
    long min = 4; char fmt = 0; int c;
    while ((c = getopt(argc, argv, "an:t:")) != -1) {
        if (c == 'n') min = number(optarg, "length");
        else if (c == 't' && strchr("dox", *optarg)) fmt = *optarg;
        else if (c != 'a') return 2;
    }
    if (min < 1) die(2, "invalid length");
    NEXT(argv, argc);
    char *b = xrealloc(NULL, (size_t)min);
    for (int i = 0; i < argc || (!argc && !i); i++) {
        FILE *f = input(argc ? argv[i] : NULL);
        if (!f) continue;
        long long off = 0, start = 0; long n = 0; int ch;
        do {
            ch = getc(f);
            if (ch != EOF && (isprint(ch) || ch == '\t')) {
                if (!n) start = off;
                if (n < min) b[n] = (char)ch;
                if (++n == min) {
                    if (fmt) printf(fmt == 'd' ? "%lld " : fmt == 'o' ? "%llo " : "%llx ", start);
                    fwrite(b, 1, (size_t)min, stdout);
                } else if (n > min) putchar(ch);
            } else { if (n >= min) putchar('\n'); n = 0; }
            off++;
        } while (ch != EOF);
        release(f);
    }
    return finish();
}
