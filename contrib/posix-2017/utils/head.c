#include "common.h"
int main(int argc, char **argv) {
    prog = "head";
    long n = 10, bytes = -1;
    int c;
    while ((c = getopt(argc, argv, "n:c:")) != -1) {
        if (c == 'n') n = number(optarg, "line count");
        else if (c == 'c') bytes = number(optarg, "byte count");
        else return 2;
    }
    NEXT(argv, argc);
    for (int i = 0; i < argc || (!argc && !i); i++) {
        FILE *f = input(argc ? argv[i] : NULL);
        if (!f) continue;
        if (argc > 1) printf("%s==> %s <==\n", i ? "\n" : "", argv[i]);
        int ch;
        if (bytes >= 0) for (long k = 0; k < bytes && (ch = getc(f)) != EOF; k++) putchar(ch);
        else for (long k = 0; k < n && (ch = getc(f)) != EOF;) { putchar(ch); k += ch == '\n'; }
        release(f);
    }
    return finish();
}
