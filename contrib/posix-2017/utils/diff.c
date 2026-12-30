/* diff: compare files or directories, using the Myers shortest edit script. */
#include "common.h"
#include <time.h>
static int blanks, ed_fmt, fed, context = -1, unified, recursive, differs, trouble;
typedef struct { char **v; unsigned long *h; int n; int no_newline; char *changed; } File;
static int same_line(const char *a, const char *b) {
    if (!blanks) return !strcmp(a, b);
    for (;;) {                                   /* -b: runs of blanks are equal, trailing ones ignored */
        if (isspace((unsigned char)*a) || isspace((unsigned char)*b)) {
            int sa = isspace((unsigned char)*a), sb = isspace((unsigned char)*b);
            while (isspace((unsigned char)*a)) a++;
            while (isspace((unsigned char)*b)) b++;
            if ((!*a && !*b)) return 1;
            if (!sa || !sb) return 0;
            continue;
        }
        if (*a != *b) return 0;
        if (!*a) return 1;
        a++; b++;
    }
}
static int load(const char *name, File *f) {
    FILE *s = strcmp(name, "-") ? fopen(name, "r") : stdin;
    if (!s) { warn(name); return -1; }
    memset(f, 0, sizeof *f);
    char *line = NULL; size_t cap = 0; ssize_t n; int ncap = 0;
    while ((n = getline(&line, &cap, s)) >= 0) {
        if (n && line[n - 1] == '\n') line[--n] = 0; else f->no_newline = 1;
        if (f->n == ncap) { ncap = ncap * 2 + 256; f->v = xrealloc(f->v, (size_t)ncap * sizeof *f->v); f->h = xrealloc(f->h, (size_t)ncap * sizeof *f->h); }
        unsigned long h = 5381;
        for (char *p = line; *p; p++) if (!blanks || !isspace((unsigned char)*p)) h = h * 33 + (unsigned char)*p;
        f->h[f->n] = h; f->v[f->n++] = xstrdup(line);
    }
    free(line); release(s);
    f->changed = calloc((size_t)f->n + 1, 1);
    return 0;
}
static File A, B;
static int eq(int i, int j) {
    if (A.h[i] != B.h[j]) return 0;
    if ((A.no_newline && i == A.n - 1) != (B.no_newline && j == B.n - 1)) return 0;
    return same_line(A.v[i], B.v[j]);
}
/* linear-space divide and conquer on the middle snake */
static int *vf, *vb;
static void compare(int a0, int a1, int b0, int b1) {
    while (a0 < a1 && b0 < b1 && eq(a0, b0)) a0++, b0++;
    while (a0 < a1 && b0 < b1 && eq(a1 - 1, b1 - 1)) a1--, b1--;
    if (a0 == a1) { while (b0 < b1) B.changed[b0++] = 1; return; }
    if (b0 == b1) { while (a0 < a1) A.changed[a0++] = 1; return; }
    int n = a1 - a0, m = b1 - b0, delta = n - m, max = (n + m + 1) / 2;
    vf[1] = 0; vb[1] = 0;
    for (int d = 0; d <= max; d++) {
        for (int k = -d; k <= d; k += 2) {
            int x = k == -d || (k != d && vf[k - 1] < vf[k + 1]) ? vf[k + 1] : vf[k - 1] + 1;
            int y = x - k, x0 = x, y0 = y;
            while (x < n && y < m && eq(a0 + x, b0 + y)) x++, y++;
            vf[k] = x;
            int kr = delta - k;
            if ((delta & 1) && kr >= -(d - 1) && kr <= d - 1 && x + vb[kr] >= n) {
                compare(a0, a0 + x0, b0, b0 + y0);
                compare(a0 + x, a1, b0 + y, b1);
                return;
            }
        }
        for (int k = -d; k <= d; k += 2) {
            int x = k == -d || (k != d && vb[k - 1] < vb[k + 1]) ? vb[k + 1] : vb[k - 1] + 1;
            int y = x - k, x0 = x, y0 = y;
            while (x < n && y < m && eq(a1 - 1 - x, b1 - 1 - y)) x++, y++;
            vb[k] = x;
            int kf = delta - k;
            if (!(delta & 1) && kf >= -d && kf <= d && x + vf[kf] >= n) {
                compare(a0, a1 - x, b0, b1 - y);
                compare(a1 - x0, a1, b1 - y0, b1);
                return;
            }
        }
    }
}
typedef struct { int a0, a1, b0, b1; } Hunk;     /* half-open line ranges */
static void line(const char *prefix, File *f, int i) {
    printf("%s%s\n", prefix, f->v[i]);
    if (f->no_newline && i == f->n - 1) puts("\\ No newline at end of file");
}
static void range(int a, int b, char sep) { if (b - a > 1) printf("%d%c%d", a + 1, sep, b); else printf("%d", b > a ? a + 1 : a); }
static void stamp(const char *mark, const char *name, int iso) {
    struct stat st;
    if (stat(name, &st)) memset(&st, 0, sizeof st);
    char date[64];
    struct tm *t = localtime(&st.st_mtime);
    if (iso) {
        char zone[8]; strftime(date, sizeof date, "%Y-%m-%d %H:%M:%S", t); strftime(zone, sizeof zone, "%z", t);
        printf("%s %s\t%s.%09ld %s\n", mark, name, date, (long)st.st_mtim.tv_nsec, zone);
    } else { strftime(date, sizeof date, "%a %b %e %H:%M:%S %Y", t); printf("%s %s\t%s\n", mark, name, date); }
}
static void output(Hunk *h, int n, const char *na, const char *nb) {
    if (context < 0) {
        if (ed_fmt) {                             /* backwards so that line numbers stay valid */
            for (int i = n - 1; i >= 0; i--) {
                int del = h[i].a1 - h[i].a0, ins = h[i].b1 - h[i].b0;
                range(h[i].a0, h[i].a1, ','); putchar(!del ? 'a' : !ins ? 'd' : 'c'); putchar('\n');
                if (ins) {
                    for (int k = h[i].b0; k < h[i].b1; k++) {
                        if (!strcmp(B.v[k], ".")) { puts("..\n.\ns/.//"); if (k + 1 < h[i].b1) puts("a"); }
                        else { puts(B.v[k]); if (k + 1 == h[i].b1) puts("."); }
                    }
                }
            }
            return;
        }
        for (int i = 0; i < n; i++) {
            int del = h[i].a1 - h[i].a0, ins = h[i].b1 - h[i].b0;
            char op = !del ? 'a' : !ins ? 'd' : 'c';
            if (fed) {
                putchar(op); range(h[i].a0, h[i].a1, ' '); putchar('\n');
                for (int k = h[i].b0; k < h[i].b1; k++) puts(B.v[k]);
                if (ins) puts(".");
                continue;
            }
            range(h[i].a0, h[i].a1, ','); putchar(op); range(h[i].b0, h[i].b1, ','); putchar('\n');
            for (int k = h[i].a0; k < h[i].a1; k++) line("< ", &A, k);
            if (op == 'c') puts("---");
            for (int k = h[i].b0; k < h[i].b1; k++) line("> ", &B, k);
        }
        return;
    }
    stamp(unified ? "---" : "***", na, unified);
    stamp(unified ? "+++" : "---", nb, unified);
    for (int i = 0; i < n;) {
        int j = i;
        while (j + 1 < n && h[j + 1].a0 - h[j].a1 <= 2 * context) j++;
        int a0 = h[i].a0 - context, b0 = h[i].b0 - context, a1 = h[j].a1 + context, b1 = h[j].b1 + context;
        if (a0 < 0) a0 = 0;
        if (b0 < 0) b0 = 0;
        if (a1 > A.n) a1 = A.n;
        if (b1 > B.n) b1 = B.n;
        if (unified) {
            printf("@@ -%d", a1 > a0 ? a0 + 1 : a0); if (a1 - a0 != 1) printf(",%d", a1 - a0);
            printf(" +%d", b1 > b0 ? b0 + 1 : b0); if (b1 - b0 != 1) printf(",%d", b1 - b0);
            puts(" @@");
            int a = a0;
            for (int k = i; k <= j; k++) {
                while (a < h[k].a0) line(" ", &A, a++);
                while (a < h[k].a1) line("-", &A, a++);
                for (int b = h[k].b0; b < h[k].b1; b++) line("+", &B, b);
            }
            while (a < a1) line(" ", &A, a++);
        } else {
            puts("***************");
            int del = 0, ins = 0;
            for (int k = i; k <= j; k++) del |= h[k].a1 > h[k].a0, ins |= h[k].b1 > h[k].b0;
            printf("*** "); range(a0, a1, ','); puts(" ****");
            if (del) {
                int a = a0;
                for (int k = i; k <= j; k++) {
                    while (a < h[k].a0) line("  ", &A, a++);
                    while (a < h[k].a1) line(h[k].b1 > h[k].b0 ? "! " : "- ", &A, a++);
                }
                while (a < a1) line("  ", &A, a++);
            }
            printf("--- "); range(b0, b1, ','); puts(" ----");
            if (ins) {
                int b = b0;
                for (int k = i; k <= j; k++) {
                    while (b < h[k].b0) line("  ", &B, b++);
                    while (b < h[k].b1) line(h[k].a1 > h[k].a0 ? "! " : "+ ", &B, b++);
                }
                while (b < b1) line("  ", &B, b++);
            }
        }
        i = j + 1;
    }
}
static char options[64] = "";
static void files(const char *na, const char *nb, int in_dir) {
    if (load(na, &A) || load(nb, &B)) { trouble = 1; return; }
    int size = A.n + B.n + 4;
    int *f = xrealloc(NULL, (size_t)(2 * size + 1) * sizeof *f), *b = xrealloc(NULL, (size_t)(2 * size + 1) * sizeof *b);
    vf = f + size; vb = b + size;
    compare(0, A.n, 0, B.n);
    Hunk *h = NULL; int nh = 0, cap = 0, i = 0, j = 0;
    while (i < A.n || j < B.n) {
        if (i < A.n && !A.changed[i] && j < B.n && !B.changed[j]) { i++; j++; continue; }
        if (nh == cap) h = xrealloc(h, (size_t)(cap = cap * 2 + 16) * sizeof *h);
        h[nh] = (Hunk){i, i, j, j};
        while (i < A.n && A.changed[i]) i++;
        while (j < B.n && B.changed[j]) j++;
        h[nh].a1 = i; h[nh].b1 = j; nh++;
    }
    if (nh) {
        differs = 1;
        if (in_dir) printf("diff %s%s %s\n", options, na, nb);
        output(h, nh, na, nb);
    }
    free(f); free(b); free(h);
    for (int k = 0; k < A.n; k++) free(A.v[k]);
    for (int k = 0; k < B.n; k++) free(B.v[k]);
    free(A.v); free(A.h); free(A.changed); free(B.v); free(B.h); free(B.changed);
}
static int not_dots(const struct dirent *d) { return strcmp(d->d_name, ".") && strcmp(d->d_name, ".."); }
static int by_name(const struct dirent **a, const struct dirent **b) { return strcmp((*a)->d_name, (*b)->d_name); }
static char *joined(const char *d, const char *f) { char *r = xrealloc(NULL, strlen(d) + strlen(f) + 2); sprintf(r, "%s/%s", d, f); return r; }
static const char *kind(const struct stat *s) { return S_ISDIR(s->st_mode) ? "a directory" : S_ISREG(s->st_mode) ? "a regular file" : "a special file"; }
static void dirs(const char *a, const char *b) {
    struct dirent **x, **y;
    int nx = scandir(a, &x, not_dots, by_name), ny = scandir(b, &y, not_dots, by_name);
    if (nx < 0 || ny < 0) { warn(nx < 0 ? a : b); trouble = 1; return; }
    for (int i = 0, j = 0; i < nx || j < ny;) {
        int c = i >= nx ? 1 : j >= ny ? -1 : strcmp(x[i]->d_name, y[j]->d_name);
        if (c < 0) { printf("Only in %s: %s\n", a, x[i++]->d_name); differs = 1; continue; }
        if (c > 0) { printf("Only in %s: %s\n", b, y[j++]->d_name); differs = 1; continue; }
        char *p = joined(a, x[i]->d_name), *q = joined(b, y[j]->d_name);
        struct stat s, t;
        if (stat(p, &s) || stat(q, &t)) { warn(p); trouble = 1; }
        else if (S_ISDIR(s.st_mode) && S_ISDIR(t.st_mode)) { if (recursive) dirs(p, q); else printf("Common subdirectories: %s and %s\n", p, q); }
        else if (S_ISREG(s.st_mode) && S_ISREG(t.st_mode)) files(p, q, 1);
        else { printf("File %s is %s while file %s is %s\n", p, kind(&s), q, kind(&t)); differs = 1; }
        free(p); free(q); i++; j++;
    }
}
int main(int argc, char **argv) {
    prog = "diff";
    int i = 1;
    for (; i < argc && argv[i][0] == '-' && argv[i][1]; i++) {
        if (!strcmp(argv[i], "--")) { i++; break; }
        strncat(options, argv[i], sizeof options - strlen(options) - 2); strcat(options, " ");
        for (const char *a = argv[i] + 1; *a; a++) {
            if (*a == 'b') blanks = 1; else if (*a == 'e') ed_fmt = 1; else if (*a == 'f') fed = 1; else if (*a == 'r') recursive = 1;
            else if (*a == 'c') context = 3; else if (*a == 'u') context = 3, unified = 1;
            else if (*a == 'C' || *a == 'U') {
                const char *v = a[1] ? a + 1 : i + 1 < argc ? argv[++i] : NULL;
                if (!v) die(2, "missing context count");
                context = atoi(v); unified = *a == 'U';
                break;
            } else die(2, "unknown option -%c", *a);
        }
    }
    if (argc - i != 2) die(2, "usage: diff [-c|-e|-f|-u|-C n|-U n] [-br] file1 file2");
    const char *a = argv[i], *b = argv[i + 1];
    struct stat s, t;
    if (strcmp(a, "-") && stat(a, &s)) die(2, "%s: %s", a, strerror(errno));
    if (strcmp(b, "-") && stat(b, &t)) die(2, "%s: %s", b, strerror(errno));
    int ad = strcmp(a, "-") && S_ISDIR(s.st_mode), bd = strcmp(b, "-") && S_ISDIR(t.st_mode);
    if (ad && bd) dirs(a, b);
    else {
        const char *base;
        if (ad) base = strrchr(b, '/'), a = joined(a, base ? base + 1 : b);
        if (bd) base = strrchr(a, '/'), b = joined(b, base ? base + 1 : a);
        files(a, b, 0);
    }
    if (fflush(stdout)) return 2;
    return trouble ? 2 : differs;
}
