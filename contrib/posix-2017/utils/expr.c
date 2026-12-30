#include "common.h"
static char **t; static int nt, at;
static const char *peek(void) { return at < nt ? t[at] : ""; }
static int isint(const char *s) { if (*s == '-') s++; if (!*s) return 0; while (isdigit((unsigned char)*s)) s++; return !*s; }
static long long num(const char *s) { if (!isint(s)) die(2, "non-integer argument"); errno = 0; long long v = strtoll(s, NULL, 10); if (errno) die(2, "number out of range"); return v; }
static char *str(long long v) { char b[24]; snprintf(b, sizeof b, "%lld", v); return xstrdup(b); }
static int null(const char *s) { return !*s || (isint(s) && !num(s)); }
static char *or_(void);
static char *primary(void) {
    if (at >= nt) die(2, "syntax error");
    if (!strcmp(t[at], "(")) { at++; char *r = or_(); if (strcmp(peek(), ")")) die(2, "syntax error"); at++; return r; }
    return xstrdup(t[at++]);
}
static char *match(void) {
    char *l = primary();
    while (!strcmp(peek(), ":")) {
        at++;
        char *r = primary();
        regex_t re; regmatch_t m[2];
        if (regcomp(&re, r, 0)) die(2, "bad regular expression");
        int hit = !regexec(&re, l, 2, m, 0) && m[0].rm_so == 0;
        if (re.re_nsub) l = hit && m[1].rm_so >= 0 ? (l[m[1].rm_eo] = 0, l + m[1].rm_so) : xstrdup("");
        else l = str(hit ? (long long)m[0].rm_eo : 0);
        regfree(&re);
    }
    return l;
}
static char *mul(void) {
    char *l = match();
    while (!strcmp(peek(), "*") || !strcmp(peek(), "/") || !strcmp(peek(), "%")) {
        char op = *t[at++];
        long long x = num(l), y = num(match()), r = 0;
        if (op == '*') { if (__builtin_mul_overflow(x, y, &r)) die(2, "overflow"); }
        else { if (!y) die(2, "division by zero"); if (y == -1) { if (op == '/' && __builtin_sub_overflow(0, x, &r)) die(2, "overflow"); } else r = op == '/' ? x / y : x % y; }
        l = str(r);
    }
    return l;
}
static char *add(void) {
    char *l = mul();
    while (!strcmp(peek(), "+") || !strcmp(peek(), "-")) {
        char op = *t[at++];
        long long x = num(l), y = num(mul()), r;
        if (op == '+' ? __builtin_add_overflow(x, y, &r) : __builtin_sub_overflow(x, y, &r)) die(2, "overflow");
        l = str(r);
    }
    return l;
}
static char *rel(void) {
    char *l = add();
    for (;;) {
        const char *op = peek();
        if (strcmp(op, "=") && strcmp(op, "!=") && strcmp(op, "<") && strcmp(op, "<=") && strcmp(op, ">") && strcmp(op, ">=")) return l;
        at++;
        char *r = add();
        int c;
        if (isint(l) && isint(r)) { long long x = num(l), y = num(r); c = (x > y) - (x < y); }
        else c = strcoll(l, r);
        int v = !strcmp(op, "=") ? c == 0 : !strcmp(op, "!=") ? c != 0 : !strcmp(op, "<") ? c < 0 : !strcmp(op, "<=") ? c <= 0 : !strcmp(op, ">") ? c > 0 : c >= 0;
        l = str(v);
    }
}
static char *and_(void) { char *l = rel(); while (!strcmp(peek(), "&")) { at++; char *r = rel(); l = !null(l) && !null(r) ? l : xstrdup("0"); } return l; }
static char *or_(void) { char *l = and_(); while (!strcmp(peek(), "|")) { at++; char *r = and_(); l = !null(l) ? l : !null(r) ? r : xstrdup("0"); } return l; }
int main(int argc, char **argv) {
    prog = "expr";
    t = argv + 1; nt = argc - 1;
    if (nt && !strcmp(t[0], "--")) t++, nt--;
    char *r = or_();
    if (at != nt) die(2, "syntax error");
    puts(r);
    if (finish()) return 3;
    return null(r);
}
