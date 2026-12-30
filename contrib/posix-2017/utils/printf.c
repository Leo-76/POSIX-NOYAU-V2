#include "common.h"
static char **args; static int nargs, used;
static const char *next(void) { if (used < nargs) return args[used++]; used++; return NULL; }
static int esc(const char **p, int percent_b) {      /* returns -1 for \c */
    const char *s = *p;
    int c = *s++;
    if (c >= '0' && c <= '7') {
        int v = 0, max = 3;
        if (percent_b && c == '0') max = 3; else s--;
        for (int i = 0; i < max && *s >= '0' && *s <= '7'; i++) v = v * 8 + *s++ - '0';
        putchar(v);
    } else if (percent_b && c == 'c') return -1;
    else {
        static const char from[] = "abfnrtv\\", to[] = "\a\b\f\n\r\t\v\\";
        const char *q = c ? strchr(from, c) : NULL;
        if (q) putchar(to[q - from]); else { putchar('\\'); if (c) putchar(c); else s--; }
    }
    *p = s;
    return 0;
}
static void check(const char *a, const char *end) {
    if (errno) { warn(a); errno = 0; }
    else if (end == a) { fprintf(stderr, "printf: %s: expected numeric value\n", a); status = 1; }
    else if (*end) { fprintf(stderr, "printf: %s: not completely converted\n", a); status = 1; }
}
static long long integer(const char *a) {
    if (!a || !*a) return 0;
    if (*a == '\'' || *a == '"') return (unsigned char)a[1];
    char *e; errno = 0;
    long long v = strtoll(a, &e, 0);
    if (errno == ERANGE && *a != '-') { errno = 0; v = (long long)strtoull(a, &e, 0); }
    check(a, e);
    return v;
}
int main(int argc, char **argv) {
    prog = "printf";
    if (argc > 1 && !strcmp(argv[1], "--")) argv++, argc--;
    if (argc < 2) die(2, "missing format");
    const char *fmt = argv[1];
    args = argv + 2; nargs = argc - 2;
    do {
        int before = used;
        for (const char *f = fmt; *f;) {
            if (*f == '\\') { f++; esc(&f, 0); continue; }
            if (*f != '%') { putchar(*f++); continue; }
            const char *start = f++;
            if (*f == '%') { putchar('%'); f++; continue; }
            char spec[64] = "%"; size_t n = 1;
            while (*f && strchr("-+ #0", *f) && n < 20) spec[n++] = *f++;
            for (int part = 0; part < 2; part++) {
                if (part) { if (*f != '.') break; spec[n++] = *f++; }
                if (*f == '*') { f++; n += (size_t)snprintf(spec + n, 16, "%d", (int)integer(next())); }
                else while (isdigit((unsigned char)*f) && n < 40) spec[n++] = *f++;
            }
            char c = *f;
            if (!c) { fputs(start, stdout); break; }
            f++;
            const char *a;
            if (strchr("diouxX", c)) {
                snprintf(spec + n, sizeof spec - n, "ll%c", c);
                printf(spec, integer(next()));
            } else if (strchr("feEgGaAF", c)) {
                a = next();
                double v = 0; char *e;
                if (a && *a) { if (*a == '\'' || *a == '"') v = (unsigned char)a[1]; else { errno = 0; v = strtod(a, &e); check(a, e); } }
                snprintf(spec + n, sizeof spec - n, "%c", c);
                printf(spec, v);
            } else if (c == 'c') {
                a = next();
                snprintf(spec + n, sizeof spec - n, "c");
                if (a && *a) printf(spec, *a);
            } else if (c == 's') {
                a = next();
                snprintf(spec + n, sizeof spec - n, "s");
                printf(spec, a ? a : "");
            } else if (c == 'b') {
                a = next();
                for (const char *p = a ? a : ""; *p;) {
                    if (*p != '\\') { putchar(*p++); continue; }
                    p++;
                    if (esc(&p, 1)) return finish();
                }
            } else die(1, "invalid conversion %%%c", c);
        }
        if (used == before) break;
    } while (used < nargs);
    return finish();
}
