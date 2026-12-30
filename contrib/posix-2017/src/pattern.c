/* fnmatch, glob, getopt, basename, dirname. */
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fnmatch.h>
#include <glob.h>
#include <libgen.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <wctype.h>

/* Match one bracket expression at p (after '['). Returns the end, or NULL if unterminated. */
static const char *bracket(const char *p, unsigned char c, int fold, int *hit) {
    int neg = 0, found = 0;
    if (*p == '!' || *p == '^') neg = 1, p++;
    int c2 = fold ? (isupper(c) ? tolower(c) : toupper(c)) : c;
    for (int first = 1;; first = 0) {
        if (!*p) return NULL;
        if (*p == ']' && !first) break;
        if (*p == '[' && p[1] == ':') {
            const char *e = strstr(p + 2, ":]");
            if (e && e - p - 2 < 16) {
                char name[16] = "";
                memcpy(name, p + 2, (size_t)(e - p - 2));
                wctype_t t = wctype(name);
                if (t && (iswctype(c, t) || iswctype((wint_t)c2, t))) found = 1;
                p = e + 2;
                continue;
            }
        }
        unsigned char lo;
        if (*p == '[' && (p[1] == '.' || p[1] == '=') && p[2] && p[3] == p[1] && p[4] == ']') lo = (unsigned char)p[2], p += 5;
        else { if (*p == '\\' && p[1]) p++; lo = (unsigned char)*p++; }
        unsigned char hi = lo;
        if (*p == '-' && p[1] && p[1] != ']') {
            p++;
            if (*p == '\\' && p[1]) p++;
            hi = (unsigned char)*p++;
        }
        if ((c >= lo && c <= hi) || (c2 >= lo && c2 <= hi)) found = 1;
    }
    *hit = found != neg;
    return p + 1;
}

int fnmatch(const char *pat, const char *s, int flags) {
    const char *start = s, *star = NULL, *back = NULL;
    int path = flags & FNM_PATHNAME, fold = 0;
#define PERIOD(q) ((flags & FNM_PERIOD) && *(q) == '.' && ((q) == start || (path && (q)[-1] == '/')))
    for (;;) {
        if (*pat == '*') {
            if (PERIOD(s)) return FNM_NOMATCH;
            star = ++pat; back = s;
            continue;
        }
        if (!*s) return *pat ? FNM_NOMATCH : 0;
        int ok = 0;
        const char *next = pat + 1;
        unsigned char c = (unsigned char)*s;
        if (*pat == '?') ok = !(path && c == '/') && !PERIOD(s);
        else if (*pat == '[') {
            int hit = 0;
            const char *e = bracket(pat + 1, c, fold, &hit);
            if (!e) ok = c == '[';
            else next = e, ok = hit && !(path && c == '/') && !PERIOD(s);
        } else if (*pat) {
            const char *q = pat;
            if (*q == '\\' && !(flags & FNM_NOESCAPE) && q[1]) q++, next = q + 1;
            ok = (unsigned char)*q == c || (fold && tolower((unsigned char)*q) == tolower(c));
        }
        if (ok) { pat = next; s++; continue; }
        /* backtrack: let the last star absorb one more character */
        if (!star || !*back || (path && *back == '/')) return FNM_NOMATCH;
        s = ++back; pat = star;
    }
#undef PERIOD
}

/* ---- glob ---- */
static int magic(const char *s, size_t n, int flags) {
    int open = 0;
    for (size_t i = 0; i < n; i++) {
        if (s[i] == '\\' && !(flags & GLOB_NOESCAPE)) { i++; continue; }
        if (s[i] == '*' || s[i] == '?' || (s[i] == ']' && open)) return 1;
        if (s[i] == '[') open = 1;
    }
    return 0;
}
typedef struct { char **v; size_t n, cap; } List;
static int push(List *l, const char *a) {
    if (l->n == l->cap) {
        size_t c = l->cap ? l->cap * 2 : 16;
        char **v = realloc(l->v, c * sizeof *v);
        if (!v) return -1;
        l->v = v; l->cap = c;
    }
    return (l->v[l->n] = strdup(a)) ? (l->n++, 0) : -1;
}
static int expand(char *path, size_t len, const char *pat, int flags, int (*errf)(const char *, int), List *out) {
    while (*pat == '/') { if (len + 1 >= 4096) return 0; path[len++] = '/'; pat++; }
    path[len] = 0;
    struct stat st;
    if (!*pat) {
        if (!len || lstat(path, &st)) return 0;
        if ((flags & GLOB_MARK) && path[len - 1] != '/' && !stat(path, &st) && S_ISDIR(st.st_mode)) strcpy(path + len, "/");
        return push(out, path) ? GLOB_NOSPACE : 0;
    }
    size_t clen = strcspn(pat, "/");
    char comp[512];
    if (clen >= sizeof comp) return 0;
    memcpy(comp, pat, clen); comp[clen] = 0;
    if (!magic(comp, clen, flags)) {
        size_t n = len;
        for (size_t i = 0; i < clen && n < 4095; i++) {
            if (comp[i] == '\\' && !(flags & GLOB_NOESCAPE) && comp[i + 1]) i++;
            path[n++] = comp[i];
        }
        return expand(path, n, pat + clen, flags, errf, out);
    }
    DIR *d = opendir(len ? path : ".");
    if (!d) {
        if (errno == ENOTDIR || errno == ENOENT) return 0;
        if ((errf && errf(path, errno)) || (flags & GLOB_ERR)) return GLOB_ABORTED;
        return 0;
    }
    int r = 0;
    for (struct dirent *e; !r && (e = readdir(d));) {
        if (fnmatch(comp, e->d_name, FNM_PERIOD | (flags & GLOB_NOESCAPE ? FNM_NOESCAPE : 0))) continue;
        size_t n = strlen(e->d_name);
        if (len + n + 2 >= 4096) continue;
        memcpy(path + len, e->d_name, n + 1);
        r = expand(path, len + n, pat + clen, flags, errf, out);
        path[len] = 0;
    }
    closedir(d);
    return r;
}
static int bycoll(const void *a, const void *b) { return strcoll(*(char *const *)a, *(char *const *)b); }
int glob(const char *restrict pat, int flags, int (*errf)(const char *, int), glob_t *restrict g) {
    List out = {0};
    char path[4096];
    size_t offs = flags & GLOB_DOOFFS ? g->gl_offs : 0;
    if (!(flags & GLOB_APPEND)) g->gl_pathc = 0, g->gl_pathv = NULL;
    int r = expand(path, 0, pat, flags, errf, &out);
    int none = !out.n;
    if (!r && none) {
        if ((flags & GLOB_NOCHECK) || ((flags & GLOB_NOMAGIC) && !magic(pat, strlen(pat), flags)))
            r = push(&out, pat) ? GLOB_NOSPACE : 0;
        else r = GLOB_NOMATCH;
    }
    if (!(flags & GLOB_NOSORT) && out.n) qsort(out.v, out.n, sizeof *out.v, bycoll);
    size_t old = g->gl_pathc;
    char **v = realloc(g->gl_pathv, (offs + old + out.n + 1) * sizeof *v);
    if (!v) { for (size_t i = 0; i < out.n; i++) free(out.v[i]); free(out.v); return GLOB_NOSPACE; }
    if (!g->gl_pathv) for (size_t i = 0; i < offs; i++) v[i] = NULL;
    if (out.n) memcpy(v + offs + old, out.v, out.n * sizeof *v);
    g->gl_pathv = v; g->gl_pathc = old + out.n;
    v[offs + g->gl_pathc] = NULL;
    free(out.v);
    return r;
}
void globfree(glob_t *g) {
    if (!g->gl_pathv) return;
    size_t offs = 0;
    while (offs < 4096 && g->gl_pathc && !g->gl_pathv[offs]) offs++;
    for (size_t i = 0; i < g->gl_pathc; i++) free(g->gl_pathv[offs + i]);
    free(g->gl_pathv);
    g->gl_pathv = NULL; g->gl_pathc = 0;
}

/* ---- getopt ---- */
char *optarg; int optind = 1, opterr = 1, optopt;
int getopt(int argc, char *const argv[], const char *spec) {
    static int pos = 1;
    if (!optind) optind = 1, pos = 1;
    optarg = NULL;
    if (*spec == '+') spec++;
    if (optind >= argc || !argv[optind] || argv[optind][0] != '-' || !argv[optind][1]) return -1;
    if (!strcmp(argv[optind], "--")) { optind++; return -1; }
    int c = (unsigned char)argv[optind][pos++];
    const char *p = c == ':' ? NULL : strchr(spec, c);
    int last = !argv[optind][pos];
    if (!p) {
        optopt = c;
        if (opterr && *spec != ':') fprintf(stderr, "%s: illegal option -- %c\n", argv[0], c);
        if (last) optind++, pos = 1;
        return '?';
    }
    if (p[1] == ':') {
        if (!last) optarg = argv[optind] + pos;
        else if (optind + 1 < argc) optarg = argv[++optind];
        else {
            optind++; pos = 1; optopt = c;
            if (*spec == ':') return ':';
            if (opterr) fprintf(stderr, "%s: option requires an argument -- %c\n", argv[0], c);
            return '?';
        }
        optind++; pos = 1;
    } else if (last) optind++, pos = 1;
    return c;
}

char *basename(char *s) {
    if (!s || !*s) return ".";
    size_t n = strlen(s);
    while (n > 1 && s[n - 1] == '/') s[--n] = 0;
    if (n == 1) return s;
    char *p = strrchr(s, '/');
    return p ? p + 1 : s;
}
char *dirname(char *s) {
    if (!s || !*s) return ".";
    size_t n = strlen(s);
    while (n > 1 && s[n - 1] == '/') n--;
    while (n && s[n - 1] != '/') n--;
    if (!n) return ".";
    while (n > 1 && s[n - 1] == '/') n--;
    s[n] = 0;
    return s;
}
