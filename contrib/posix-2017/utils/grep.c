#include "common.h"
static char **pats; static regex_t *res; static int np;
static int fixed, extended, icase, invert, whole, count, listonly, quiet, silent, number_, matched;
static void add(const char *s) {             /* a pattern list is newline separated */
    for (;;) {
        size_t n = strcspn(s, "\n");
        pats = xrealloc(pats, (size_t)(np + 1) * sizeof *pats);
        pats[np] = xrealloc(NULL, n + 1);
        memcpy(pats[np], s, n); pats[np++][n] = 0;
        if (!s[n] || !s[n + 1]) break;
        s += n + 1;
    }
}
static int match(const char *line) {
    for (int i = 0; i < np; i++) {
        if (fixed) {
            size_t n = strlen(pats[i]);
            if (whole) { if (strlen(line) == n && (icase ? !strcasecmp(line, pats[i]) : !strcmp(line, pats[i]))) return 1; continue; }
            if (!n) return 1;
            for (const char *p = line; *p; p++) if (!(icase ? strncasecmp(p, pats[i], n) : strncmp(p, pats[i], n))) return 1;
        } else {
            regmatch_t m;
            if (!regexec(&res[i], line, 1, &m, 0) && (!whole || (m.rm_so == 0 && !line[m.rm_eo]))) return 1;
        }
    }
    return 0;
}
int main(int argc, char **argv) {
    prog = "grep";
    setlocale(LC_ALL, "");
    int c, given = 0;
    while ((c = getopt(argc, argv, "EFcilnqsvxe:f:")) != -1) {
        switch (c) {
        case 'E': extended = 1; break; case 'F': fixed = 1; break; case 'c': count = 1; break; case 'i': icase = 1; break;
        case 'l': listonly = 1; break; case 'n': number_ = 1; break; case 'q': quiet = 1; break; case 's': silent = 1; break;
        case 'v': invert = 1; break; case 'x': whole = 1; break;
        case 'e': add(optarg); given = 1; break;
        case 'f': {
            FILE *f = fopen(optarg, "r"); if (!f) die(2, "%s: %s", optarg, strerror(errno));
            char *l = NULL; size_t cap = 0; ssize_t n;
            while ((n = getline(&l, &cap, f)) > 0) { if (l[n - 1] == '\n') l[n - 1] = 0; add(l); }
            fclose(f); given = 1; break;
        }
        default: return 2;
        }
    }
    NEXT(argv, argc);
    if (!given) { if (!argc) die(2, "missing pattern"); add(*argv++); argc--; }
    if (!fixed) {
        res = xrealloc(NULL, (size_t)np * sizeof *res);
        for (int i = 0; i < np; i++) {
            int e = regcomp(&res[i], pats[i], (extended ? REG_EXTENDED : 0) | (icase ? REG_ICASE : 0));
            if (e) { char msg[128]; regerror(e, &res[i], msg, sizeof msg); die(2, "%s: %s", pats[i], msg); }
        }
    }
    int error = 0;
    char *line = NULL; size_t cap = 0; ssize_t len;
    for (int i = 0; i < argc || (!argc && !i); i++) {
        const char *name = argc && strcmp(argv[i], "-") ? argv[i] : "(standard input)";
        FILE *f = !argc || !strcmp(argv[i], "-") ? stdin : fopen(argv[i], "r");
        if (!f) { if (!silent) warn(argv[i]); error = 1; continue; }
        long ln = 0, hits = 0;
        while ((len = getline(&line, &cap, f)) > 0) {
            ln++;
            if (line[len - 1] == '\n') line[len - 1] = 0;
            if (match(line) == invert) continue;
            hits++; matched = 1;
            if (quiet) return 0;
            if (listonly) break;
            if (count) continue;
            if (argc > 1) printf("%s:", name);
            if (number_) printf("%ld:", ln);
            puts(line);
        }
        if (ferror(f)) { if (!silent) warn(name); error = 1; }
        if (listonly) { if (hits) puts(name); }
        else if (count && !quiet) { if (argc > 1) printf("%s:", name); printf("%ld\n", hits); }
        if (f != stdin) fclose(f);
    }
    if (finish() && !error) return 2;
    return error ? 2 : !matched;
}
