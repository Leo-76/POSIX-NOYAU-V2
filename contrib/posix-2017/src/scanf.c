/* Formatted input. Numbered (%n$) arguments are not supported. The wide family shares the engine:
 * input units are then code points. */
#include <errno.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

typedef struct { const char *s; const wchar_t *ws; FILE *f; long count; int last, wide; } In;
static int get(In *in) {
    int c;
    if (in->f) { if (in->wide) { wint_t w = fgetwc(in->f); c = w == WEOF ? EOF : (int)w; } else c = getc(in->f); }
    else if (in->ws) c = *in->ws ? (int)*in->ws++ : EOF;
    else c = *in->s ? (unsigned char)*in->s++ : EOF;
    if (c != EOF) in->count++;
    return in->last = c;
}
static void unget(In *in) {
    if (in->last == EOF) return;
    if (in->f) { if (in->wide) ungetwc((wint_t)in->last, in->f); else ungetc(in->last, in->f); }
    else if (in->ws) in->ws--;
    else in->s--;
    in->count--;
    in->last = EOF;
}
/* next character of the format: code point in wide mode, byte otherwise */
static int fmtchar(In *in, const char **f) {
    if (!in->wide) return (unsigned char)*(*f)++;
    wchar_t w = 0; mbstate_t st = {0};
    size_t n = mbrtowc(&w, *f, 4, &st);
    if (n == 0 || n >= (size_t)-2) return (unsigned char)*(*f)++;
    *f += n;
    return (int)w;
}
/* is c in the scanlist [start, end)? */
static int listed(In *in, const char *p, const char *end, int c) {
    int prev = -1;
    while (p < end) {
        if (*p == '-' && prev >= 0 && p + 1 < end) {
            const char *q = p + 1; int hi = fmtchar(in, &q);
            if (prev <= hi) { if (c >= prev && c <= hi) return 1; p = q; prev = -1; continue; }
        }
        int x = fmtchar(in, &p);
        if (x == c) return 1;
        prev = x;
    }
    return 0;
}
static int space(int c) { return c == ' ' || (c >= '\t' && c <= '\r'); }
static int skip(In *in) { int c; while (space(c = get(in))) {} unget(in); return c; }

enum { L_NONE, L_HH, L_H, L_L, L_LL, L_J, L_Z, L_T, L_LD };
static void store(void *p, int len, uintmax_t v) {
    switch (len) {
    case L_HH: *(unsigned char *)p = (unsigned char)v; break;
    case L_H: *(unsigned short *)p = (unsigned short)v; break;
    case L_NONE: *(unsigned *)p = (unsigned)v; break;
    case L_L: *(unsigned long *)p = (unsigned long)v; break;
    case L_LL: *(unsigned long long *)p = v; break;
    case L_J: *(uintmax_t *)p = v; break;
    case L_Z: *(size_t *)p = (size_t)v; break;
    case L_T: *(ptrdiff_t *)p = (ptrdiff_t)v; break;
    default: *(unsigned long long *)p = v;
    }
}

/* collect the longest prefix of a number; returns its length, 0 on matching failure */
static int digitval(int c) { return c >= '0' && c <= '9' ? c - '0' : c < 128 && (c | 32) >= 'a' && (c | 32) <= 'z' ? (c | 32) - 'a' + 10 : 99; }
typedef struct { char *p; size_t n, cap; long width; In *in; int c; } Tok;
static void advance(Tok *t) {          /* accept current char, read the next within width */
    if (t->n + 2 > t->cap) {
        char *q = realloc(t->p, t->cap * 2 + 64);
        if (!q) { t->c = EOF; return; }
        t->p = q; t->cap = t->cap * 2 + 64;
    }
    t->p[t->n++] = (char)t->c;
    t->c = (long)t->n < t->width ? get(t->in) : EOF;
    if ((long)t->n >= t->width) t->in->last = EOF;
}
static int word(Tok *t, const char *w) { while (*w && t->c != EOF && (t->c | 32) == *w) advance(t), w++; return !*w; }
static int scannum(Tok *t, int base, int isfloat) {
    if (t->c == '+' || t->c == '-') advance(t);
    int digits = 0, ok = 1;
    if (isfloat && ((t->c | 32) == 'i' || (t->c | 32) == 'n')) {
        if ((t->c | 32) == 'i') { ok = word(t, "inf"); if (ok && t->c != EOF && (t->c | 32) == 'i') ok = word(t, "inity"); }
        else ok = word(t, "nan");
        return ok;
    }
    if (t->c == '0') {
        advance(t); digits = 1;
        if (t->c != EOF && (t->c | 32) == 'x' && (base == 0 || base == 16)) { advance(t); base = 16; digits = 0; }
        else if (base == 0) base = isfloat ? 10 : 8;
    }
    if (base == 0) base = 10;
    int dot = 0;
    while (t->c != EOF) {
        if (digitval(t->c) < base) digits = 1;
        else if (isfloat && t->c == '.' && !dot) dot = 1;
        else break;
        advance(t);
    }
    if (!digits) return 0;
    if (isfloat && t->c != EOF && (t->c | 32) == (base == 16 ? 'p' : 'e')) {
        advance(t);
        if (t->c == '+' || t->c == '-') advance(t);
        if (t->c == EOF || digitval(t->c) >= 10) return 0;
        while (t->c != EOF && digitval(t->c) < 10) advance(t);
    }
    return 1;
}

static int scan(In *in, const char *f, va_list ap) {
    int assigned = 0, converted = 0;
    for (; *f; f++) {
        if (space((unsigned char)*f)) { skip(in); continue; }
        if (*f != '%') {
            const char *q = f;
            int want = fmtchar(in, &q), c = get(in);
            f = q - 1;
            if (c != want) { if (c == EOF) goto eof; unget(in); break; }
            continue;
        }
        f++;
        if (*f == '%') {
            skip(in);
            int c = get(in);
            if (c != '%') { if (c == EOF) goto eof; unget(in); break; }
            continue;
        }
        int suppress = 0, alloc = 0, len = L_NONE;
        long width = 0;
        if (*f == '*') suppress = 1, f++;
        while (*f >= '0' && *f <= '9') width = width * 10 + *f++ - '0';
        if (*f == 'm') alloc = 1, f++;
        switch (*f) {
        case 'h': if (f[1] == 'h') f += 2, len = L_HH; else f++, len = L_H; break;
        case 'l': if (f[1] == 'l') f += 2, len = L_LL; else f++, len = L_L; break;
        case 'j': f++, len = L_J; break;
        case 'z': f++, len = L_Z; break;
        case 't': f++, len = L_T; break;
        case 'L': f++, len = L_LD; break;
        }
        char conv = *f;
        if (conv == 'C') conv = 'c', len = L_L;
        if (conv == 'S') conv = 's', len = L_L;
        if (conv == 'n') { if (!suppress) store(va_arg(ap, void *), len, (uintmax_t)in->count); continue; }
        if (conv != 'c' && conv != '[') skip(in);
        if (conv == 'c' || conv == 's' || conv == '[') {
            int neg = 0;
            const char *ls = NULL, *le = NULL;
            if (conv == '[') {
                f++;
                if (*f == '^') neg = 1, f++;
                ls = f;
                if (*f == ']') f++;
                while (*f && *f != ']') f++;
                if (!*f) break;
                le = f;
            }
            if (!width) width = conv == 'c' ? 1 : -1;
            int wide = len == L_L;
            void *dst = suppress ? NULL : va_arg(ap, void *);
            size_t cap = 0, n = 0;
            char *s = alloc ? NULL : dst;
            wchar_t *w = alloc ? NULL : dst;
            mbstate_t st = {0};
            long taken = 0;
            int c = EOF;
            while (width < 0 || taken < width) {
                c = get(in);
                if (c == EOF) break;
                if (conv == '[' ? listed(in, ls, le, c) == neg : conv == 's' && space(c)) { unget(in); break; }
                taken++;
                if (suppress) continue;
                if (alloc && n + 2 > cap) {
                    cap = cap * 2 + 32;
                    void *q = realloc(wide ? (void *)w : (void *)s, cap * (wide ? sizeof(wchar_t) : 1));
                    if (!q) goto eof;
                    if (wide) w = q; else s = q;
                }
                if (in->wide) {
                    if (wide) w[n++] = (wchar_t)c;
                    else {
                        char mb[4]; size_t r = wcrtomb(mb, (wchar_t)c, NULL);
                        if (r == (size_t)-1) goto eof;
                        if (alloc && n + r + 1 > cap) { char *q = realloc(s, cap = (n + r) * 2 + 32); if (!q) goto eof; s = q; }
                        memcpy(s + n, mb, r); n += r;
                    }
                } else if (wide) {
                    char byte = (char)c; wchar_t wc;
                    size_t r = mbrtowc(&wc, &byte, 1, &st);
                    if (r == (size_t)-1) goto eof;
                    if (r != (size_t)-2) w[n++] = wc;
                } else s[n++] = (char)c;
            }
            if (!taken) { if (alloc) free(wide ? (void *)w : (void *)s); if (c == EOF) goto eof; break; }
            if (conv == 'c' && taken < width) { if (alloc) free(wide ? (void *)w : (void *)s); goto eof; }
            if (!suppress) {
                if (conv != 'c') { if (wide) w[n] = 0; else s[n] = 0; }
                if (alloc) *(void **)dst = wide ? (void *)w : (void *)s;
                assigned++;
            }
            converted = 1;
            continue;
        }
        int base = conv == 'd' || conv == 'u' ? 10 : conv == 'i' ? 0 : conv == 'o' ? 8 : (conv | 32) == 'x' || conv == 'p' ? 16 : -1;
        int isfloat = !!strchr("aAeEfFgG", conv);
        if (base < 0 && !isfloat) break;
        Tok t = {.width = width ? width : 1L << 30, .in = in};
        t.c = get(in);
        if (t.c == EOF) goto eof;
        int ok = scannum(&t, isfloat ? 10 : base, isfloat);
        if (t.c != EOF) unget(in);          /* one character of pushback, as ISO C allows */
        if (!ok || !t.n) { free(t.p); break; }
        t.p[t.n] = 0;
        if (!suppress) {
            void *dst = va_arg(ap, void *);
            if (isfloat) {
                if (len == L_LD) *(long double *)dst = strtold(t.p, NULL);
                else if (len == L_L) *(double *)dst = strtod(t.p, NULL);
                else *(float *)dst = strtof(t.p, NULL);
            } else if (conv == 'p') *(void **)dst = (void *)(uintptr_t)strtoull(t.p, NULL, 16);
            else if (conv == 'd' || conv == 'i') store(dst, len, (uintmax_t)strtoll(t.p, NULL, base));
            else store(dst, len, strtoull(t.p, NULL, base));
            assigned++;
        }
        free(t.p);
        converted = 1;
    }
    return assigned;
eof:
    return assigned || converted ? assigned : EOF;
}

int vsscanf(const char *restrict s, const char *restrict f, va_list ap) { In in = {.s = s, .last = EOF}; return scan(&in, f, ap); }
int vfscanf(FILE *restrict file, const char *restrict f, va_list ap) {
    In in = {.f = file, .last = EOF};
    flockfile(file);
    int r = scan(&in, f, ap);
    funlockfile(file);
    return r;
}
int vscanf(const char *restrict f, va_list ap) { return vfscanf(stdin, f, ap); }
static int wscan(In *in, const wchar_t *f, va_list ap) {
    size_t n = wcstombs(NULL, f, 0);
    if (n == (size_t)-1) return EOF;
    char *nf = malloc(n + 1);
    if (!nf) return EOF;
    wcstombs(nf, f, n + 1);
    int r = scan(in, nf, ap);
    free(nf);
    return r;
}
int vswscanf(const wchar_t *restrict s, const wchar_t *restrict f, va_list ap) { In in = {.ws = s, .last = EOF, .wide = 1}; return wscan(&in, f, ap); }
int vfwscanf(FILE *restrict file, const wchar_t *restrict f, va_list ap) {
    In in = {.f = file, .last = EOF, .wide = 1};
    fwide(file, 1);
    flockfile(file);
    int r = wscan(&in, f, ap);
    funlockfile(file);
    return r;
}
int vwscanf(const wchar_t *restrict f, va_list ap) { return vfwscanf(stdin, f, ap); }
#define WRAP(decl, call) decl { va_list ap; va_start(ap, f); int r = call; va_end(ap); return r; }
WRAP(int sscanf(const char *restrict s, const char *restrict f, ...), vsscanf(s, f, ap))
WRAP(int fscanf(FILE *restrict s, const char *restrict f, ...), vfscanf(s, f, ap))
WRAP(int scanf(const char *restrict f, ...), vfscanf(stdin, f, ap))
WRAP(int swscanf(const wchar_t *restrict s, const wchar_t *restrict f, ...), vswscanf(s, f, ap))
WRAP(int fwscanf(FILE *restrict s, const wchar_t *restrict f, ...), vfwscanf(s, f, ap))
WRAP(int wscanf(const wchar_t *restrict f, ...), vfwscanf(stdin, f, ap))

/* <stdio.h> line input */
ssize_t getdelim(char **restrict line, size_t *restrict cap, int delim, FILE *restrict f) {
    if (!line || !cap) { errno = EINVAL; return -1; }
    size_t n = 0;
    int c;
    flockfile(f);
    while ((c = getc_unlocked(f)) != EOF) {
        if (!*line || n + 2 > *cap) {
            size_t want = *cap * 2 > n + 128 ? *cap * 2 : n + 128;
            char *q = realloc(*line, want);
            if (!q) { funlockfile(f); errno = ENOMEM; return -1; }
            *line = q; *cap = want;
        }
        (*line)[n++] = (char)c;
        if (c == (unsigned char)delim) break;
    }
    funlockfile(f);
    if (!n) return -1;
    (*line)[n] = 0;
    return (ssize_t)n;
}
ssize_t getline(char **restrict line, size_t *restrict cap, FILE *restrict f) { return getdelim(line, cap, '\n', f); }
