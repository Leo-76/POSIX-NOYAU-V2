#include "common.h"
static long fields, chars;
static const char *key(const char *s) {
    for (long i = 0; i < fields && *s; i++) { while (isblank((unsigned char)*s)) s++; while (*s && !isblank((unsigned char)*s)) s++; }
    for (long i = 0; i < chars && *s; i++) s++;
    return s;
}
int main(int argc, char **argv) {
    prog = "uniq";
    int count = 0, dup = 0, uni = 0, c;
    while ((c = getopt(argc, argv, "cduf:s:")) != -1) {
        if (c == 'c') count = 1; else if (c == 'd') dup = 1; else if (c == 'u') uni = 1;
        else if (c == 'f') fields = number(optarg, "fields"); else if (c == 's') chars = number(optarg, "chars"); else return 2;
    }
    NEXT(argv, argc);
    FILE *in = input(argc ? argv[0] : NULL);
    if (!in) return 1;
    if (argc > 1 && strcmp(argv[1], "-") && !freopen(argv[1], "w", stdout)) die(1, "%s: %s", argv[1], strerror(errno));
    char *prev = NULL, *line = NULL; size_t pc = 0, lc = 0;
    long n = 0;
    for (;;) {
        ssize_t r = getline(&line, &lc, in);
        if (r > 0) line[strcspn(line, "\n")] = 0;
        if (r > 0 && n && !strcmp(key(prev), key(line))) { n++; continue; }
        if (n && !(dup && n < 2) && !(uni && n > 1)) { if (count) printf("%ld ", n); puts(prev); }
        if (r <= 0) break;
        char *t = prev; prev = line; line = t;
        size_t tc = pc; pc = lc; lc = tc;
        n = 1;
    }
    return finish();
}
