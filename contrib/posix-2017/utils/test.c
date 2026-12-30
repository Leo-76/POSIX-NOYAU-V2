#include "common.h"
static char **a; static int n, i;
static int isunary(const char *s) { return s[0] == '-' && s[1] && !s[2] && strchr("bcdefghLnprSstuwxz", s[1]); }
static int isbinary(const char *s) {
    static const char *const b[] = {"=", "!=", "<", ">", "-eq", "-ne", "-gt", "-ge", "-lt", "-le", "-ef", "-nt", "-ot"};
    for (int k = 0; k < 13; k++) if (!strcmp(s, b[k])) return 1;
    return 0;
}
static int unary(char op, const char *s) {
    struct stat st;
    switch (op) {
    case 'n': return *s != 0; case 'z': return !*s;
    case 'r': return !access(s, R_OK); case 'w': return !access(s, W_OK); case 'x': return !access(s, X_OK);
    case 't': return isatty((int)number(s, "descriptor"));
    case 'h': case 'L': return !lstat(s, &st) && S_ISLNK(st.st_mode);
    }
    if (stat(s, &st)) return 0;
    switch (op) {
    case 'b': return S_ISBLK(st.st_mode); case 'c': return S_ISCHR(st.st_mode); case 'd': return S_ISDIR(st.st_mode);
    case 'e': return 1; case 'f': return S_ISREG(st.st_mode); case 'g': return !!(st.st_mode & S_ISGID);
    case 'p': return S_ISFIFO(st.st_mode); case 'S': return S_ISSOCK(st.st_mode); case 's': return st.st_size > 0;
    case 'u': return !!(st.st_mode & S_ISUID);
    }
    return 0;
}
static long long integer(const char *s) {
    char *e; errno = 0;
    long long v = strtoll(s, &e, 10);
    while (isblank((unsigned char)*e)) e++;
    if (e == s || *e || errno) die(2, "%s: integer expected", s);
    return v;
}
static int binary(const char *x, const char *op, const char *y) {
    if (!strcmp(op, "=")) return !strcmp(x, y);
    if (!strcmp(op, "!=")) return strcmp(x, y) != 0;
    if (!strcmp(op, "<")) return strcoll(x, y) < 0;
    if (!strcmp(op, ">")) return strcoll(x, y) > 0;
    struct stat s, t;
    int hx = !stat(x, &s), hy = !stat(y, &t);
    if (!strcmp(op, "-ef")) return hx && hy && s.st_ino == t.st_ino && s.st_dev == t.st_dev;
    if (!strcmp(op, "-nt") || !strcmp(op, "-ot")) {
        if (op[1] == 'o') { struct stat u = s; s = t; t = u; int h = hx; hx = hy; hy = h; }
        return hx && (!hy || s.st_mtim.tv_sec > t.st_mtim.tv_sec || (s.st_mtim.tv_sec == t.st_mtim.tv_sec && s.st_mtim.tv_nsec > t.st_mtim.tv_nsec));
    }
    long long p = integer(x), q = integer(y);
    switch (op[1] << 8 | op[2]) {
    case 'e' << 8 | 'q': return p == q; case 'n' << 8 | 'e': return p != q;
    case 'g' << 8 | 't': return p > q; case 'g' << 8 | 'e': return p >= q;
    case 'l' << 8 | 't': return p < q; default: return p <= q;
    }
}
static int expr(void);
static int primary(void) {
    if (i >= n) die(2, "argument expected");
    if (i + 2 < n && isbinary(a[i + 1])) { int r = binary(a[i], a[i + 1], a[i + 2]); i += 3; return r; }
    if (!strcmp(a[i], "!")) { i++; return !primary(); }
    if (!strcmp(a[i], "(") && i + 1 < n) { i++; int r = expr(); if (i >= n || strcmp(a[i++], ")")) die(2, "missing )"); return r; }
    if (isunary(a[i]) && i + 1 < n) { int r = unary(a[i][1], a[i + 1]); i += 2; return r; }
    return *a[i++] != 0;
}
static int term(void) { int r = primary(); while (i < n && !strcmp(a[i], "-a")) { i++; int q = primary(); r = r && q; } return r; }
static int expr(void) { int r = term(); while (i < n && !strcmp(a[i], "-o")) { i++; int q = term(); r = r || q; } return r; }
/* the POSIX rules by argument count come first; they resolve ambiguous operands */
static int eval(char **v, int c) {
    switch (c) {
    case 0: return 0;
    case 1: return *v[0] != 0;
    case 2:
        if (!strcmp(v[0], "!")) return !*v[1];
        if (isunary(v[0])) return unary(v[0][1], v[1]);
        break;
    case 3:
        if (isbinary(v[1])) return binary(v[0], v[1], v[2]);
        if (!strcmp(v[1], "-a")) return *v[0] && *v[2];
        if (!strcmp(v[1], "-o")) return *v[0] || *v[2];
        if (!strcmp(v[0], "!")) return !eval(v + 1, 2);
        if (!strcmp(v[0], "(") && !strcmp(v[2], ")")) return *v[1] != 0;
        break;
    case 4:
        if (!strcmp(v[0], "!")) return !eval(v + 1, 3);
        if (!strcmp(v[0], "(") && !strcmp(v[3], ")")) return eval(v + 1, 2);
        break;
    }
    a = v; n = c; i = 0;
    int r = expr();
    if (i != n) die(2, "too many arguments");
    return r;
}
int main(int argc, char **argv) {
    prog = "test";
    const char *s = strrchr(argv[0], '/');
    if (!strcmp(s ? s + 1 : argv[0], "[")) { if (strcmp(argv[argc - 1], "]")) die(2, "missing ]"); argc--; }
    return !eval(argv + 1, argc - 1);
}
