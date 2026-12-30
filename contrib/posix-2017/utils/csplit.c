/* csplit: split a file at line numbers or regular expressions. */
#include "common.h"
#include <regex.h>
#include <signal.h>
static char **lines; static size_t nlines;
static const char *prefix = "xx";
static int digits = 2, keep, silent, nfiles;
static void name_of(int i, char *out, size_t n) { snprintf(out, n, "%s%0*d", prefix, digits, i); }
static void cleanup(void) {
    char name[PATH_MAX];
    if (!keep) for (int i = 0; i < nfiles; i++) { name_of(i, name, sizeof name); unlink(name); }
}
static void interrupted(int s) { cleanup(); signal(s, SIG_DFL); raise(s); }
static void fail(const char *msg) { fprintf(stderr, "csplit: %s\n", msg); cleanup(); exit(1); }
static void piece(size_t from, size_t to) {
    char name[PATH_MAX];
    name_of(nfiles, name, sizeof name);
    FILE *f = fopen(name, "w");
    if (!f) fail("cannot create file");
    nfiles++;
    long bytes = 0;
    for (size_t i = from; i < to; i++) { fputs(lines[i], f); bytes += (long)strlen(lines[i]); }
    if (fclose(f)) fail("write error");
    if (!silent) printf("%ld\n", bytes);
}
int main(int argc, char **argv) {
    prog = "csplit";
    int i = 1;
    for (; i < argc && argv[i][0] == '-' && argv[i][1]; i++) {
        if (!strcmp(argv[i], "-k")) keep = 1; else if (!strcmp(argv[i], "-s")) silent = 1;
        else if (!strcmp(argv[i], "-f") && i + 1 < argc) prefix = argv[++i];
        else if (!strcmp(argv[i], "-n") && i + 1 < argc) digits = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--")) { i++; break; }
        else die(1, "usage: csplit [-ks] [-f prefix] [-n number] file arg...");
    }
    if (argc - i < 2) die(1, "missing operand");
    FILE *f = input(argv[i++]);
    if (!f) return 1;
    char *line = NULL; size_t cap = 0, ncap = 0;
    while (getline(&line, &cap, f) >= 0) {
        if (nlines == ncap) lines = xrealloc(lines, (ncap = ncap * 2 + 256) * sizeof *lines);
        lines[nlines++] = xstrdup(line);
    }
    signal(SIGINT, interrupted); signal(SIGHUP, interrupted); signal(SIGTERM, interrupted);
    size_t start = 0;                 /* first line of the current section */
    size_t at = 0;                    /* current line for searches */
    const char *previous = NULL;
    for (; i < argc; i++) {
        const char *a = argv[i];
        long repeat = 1;
        if (*a == '{') {
            if (!previous) fail("repeat without pattern");
            repeat = atol(a + 1);
            a = previous;
        } else previous = a;
        for (long r = 0; r < repeat; r++) {
            if (*a == '/' || *a == '%') {
                const char *end = strrchr(a + 1, *a);
                if (!end) fail("missing delimiter");
                char *pat = strndup(a + 1, (size_t)(end - a - 1));
                long offset = atol(end + 1);
                regex_t re;
                if (regcomp(&re, pat, REG_NOSUB)) fail("bad regular expression");
                size_t k = at;
                if (k == start && (start > 0 || r > 0 || *argv[i] == '{')) k++;     /* do not match the same line again */
                for (; k < nlines; k++) {
                    char *s = xstrdup(lines[k]); s[strcspn(s, "\n")] = 0;
                    int hit = !regexec(&re, s, 0, NULL, 0);
                    free(s);
                    if (hit) break;
                }
                regfree(&re); free(pat);
                if (k == nlines) { piece(start, nlines); fail("pattern not found"); }
                long target = (long)k + offset;
                if (target < (long)start || target > (long)nlines) fail("offset out of range");
                if (*a == '/') piece(start, (size_t)target);
                start = (size_t)target;
                at = offset < 0 ? k : start;
            } else {
                char *e;
                long n = strtol(a, &e, 10) * (*argv[i] == '{' ? r + 2 : 1);
                if (*e || n < 1) fail("invalid argument");
                if ((size_t)(n - 1) < start || (size_t)(n - 1) > nlines) { piece(start, nlines); fail("line number out of range"); }
                piece(start, (size_t)(n - 1));
                start = at = (size_t)(n - 1);
            }
        }
    }
    piece(start, nlines);
    return finish();
}
