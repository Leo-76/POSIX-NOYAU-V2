#include "common.h"
int main(int argc, char **argv) {
    prog = "pathchk";
    int posix = 0, extra = 0, c;
    while ((c = getopt(argc, argv, "pP")) != -1) { if (c == 'p') posix = 1; else if (c == 'P') extra = 1; else return 1; }
    NEXT(argv, argc);
    if (!argc) die(1, "missing operand");
#define BAD(...) do { fprintf(stderr, "pathchk: " __VA_ARGS__); fputc('\n', stderr); status = 1; } while (0)
    for (int i = 0; i < argc; i++) {
        const char *p = argv[i];
        size_t len = strlen(p);
        if (!len && (extra || !posix)) { BAD("empty pathname"); continue; }
        if (len + 1 > (posix ? 256 : PATH_MAX)) BAD("%s: pathname too long", p);
        for (const char *s = p; *s;) {
            size_t n = strcspn(s, "/");
            if (n > (size_t)(posix ? 14 : NAME_MAX)) BAD("%s: component too long", p);
            if (extra && n && *s == '-') BAD("%s: component begins with -", p);
            if (posix) for (size_t k = 0; k < n; k++) if (!isalnum((unsigned char)s[k]) && !strchr("._-", s[k])) { BAD("%s: non-portable character", p); break; }
            s += n; while (*s == '/') s++;
        }
        struct stat st;
        if (!posix && len && lstat(p, &st) && errno != ENOENT) BAD("%s: %s", p, strerror(errno));
    }
    return status;
}
