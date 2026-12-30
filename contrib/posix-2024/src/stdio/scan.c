/* The scanf engine. */
#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "px_stdio_types.h"
#include "internal.h"

struct in {
    struct px_file *f;
    long count;             /* characters consumed */
    long width;             /* left in the current field */
    char *text;             /* the field being collected */
    size_t len, cap;
    int oom;
};

static int peek(struct in *in)
{
    int c;

    if (in->width == 0)
        return EOF;
    c = px_io_getc(in->f);
    if (c != EOF)
        px_io_unget(in->f, c);
    return c;
}

static int take(struct in *in)
{
    int c = px_io_getc(in->f);

    if (c != EOF) {
        in->count++;
        in->width--;
    }
    return c;
}

static void keep(struct in *in, int c)
{
    if (in->len + 1 >= in->cap) {
        size_t cap = in->cap ? in->cap * 2 : 64;
        char *grown = realloc(in->text, cap);

        if (grown == NULL) {
            in->oom = 1;
            return;
        }
        in->text = grown;
        in->cap = cap;
    }
    in->text[in->len++] = (char)c;
    in->text[in->len] = '\0';
}

/* Consumes the next character if it is one of `set` (case-insensitive letters). */
static int accept(struct in *in, const char *set)
{
    int c = peek(in);

    if (c == EOF || c == '\0' || strchr(set, tolower(c)) == NULL)
        return 0;
    keep(in, take(in));
    return 1;
}

static int digits(struct in *in, int base)
{
    int n = 0;

    for (;;) {
        int c = peek(in);
        int v = c == EOF ? 99 : isdigit(c) ? c - '0' : isalpha(c) ? tolower(c) - 'a' + 10 : 99;

        if (v >= base)
            return n;
        keep(in, take(in));
        n++;
    }
}

static int word(struct in *in, const char *rest)
{
    for (; *rest != '\0'; rest++) {
        int c = peek(in);

        if (c == EOF || tolower(c) != *rest)
            return 0;
        keep(in, take(in));
    }
    return 1;
}

/* Collects the longest prefix of a number; returns 0 if it is not a valid one. */
static int collect_integer(struct in *in, int base)
{
    int any = 0;

    accept(in, "+-");
    if ((base == 0 || base == 16) && peek(in) == '0') {
        keep(in, take(in));
        any = 1;
        if (accept(in, "x")) {
            base = 16;
            any = 0;
        } else if (base == 0) {
            base = 8;
        }
    }
    if (digits(in, base ? base : 10) > 0)
        any = 1;
    return any;
}

static int collect_float(struct in *in)
{
    int base = 10, n = 0;

    accept(in, "+-");
    if (accept(in, "i")) {
        if (!word(in, "nf"))
            return 0;
        return accept(in, "i") ? word(in, "nity") : 1;
    }
    if (accept(in, "n")) {
        if (!word(in, "an"))
            return 0;
        if (accept(in, "(")) {
            while (peek(in) != EOF && (isalnum(peek(in)) || peek(in) == '_'))
                keep(in, take(in));
            return accept(in, ")");
        }
        return 1;
    }
    if (peek(in) == '0') {
        keep(in, take(in));
        n = 1;
        if (accept(in, "x")) {
            base = 16;
            n = 0;
        }
    }
    n += digits(in, base);
    if (accept(in, "."))
        n += digits(in, base);
    if (n == 0)
        return 0;
    if (accept(in, base == 16 ? "p" : "e")) {
        accept(in, "+-");
        return digits(in, 10) > 0;
    }
    return 1;
}

static void store_integer(void *p, char length, uintmax_t v)
{
    switch (length) {
    case 'H': *(char *)p = (char)v; break;
    case 'h': *(short *)p = (short)v; break;
    case 'l': *(long *)p = (long)v; break;
    case 'q': case 'L': *(long long *)p = (long long)v; break;
    case 'j': *(intmax_t *)p = (intmax_t)v; break;
    case 'z': *(size_t *)p = (size_t)v; break;
    case 't': *(ptrdiff_t *)p = (ptrdiff_t)v; break;
    default: *(int *)p = (int)v; break;
    }
}

/* Builds the membership table of a %[ set and returns the text after ']'. */
static const char *scanset(const char *p, unsigned char set[256])
{
    int negate = *p == '^', first = 1;

    p += negate;
    memset(set, negate, 256);
    for (; *p != '\0' && (first || *p != ']'); p++, first = 0) {
        unsigned char a = (unsigned char)*p, b = a;

        if (p[1] == '-' && p[2] != ']' && p[2] != '\0') {
            b = (unsigned char)p[2];
            p += 2;
        }
        for (int c = a; c <= b; c++)
            set[c] = !negate;
    }
    return *p == ']' ? p + 1 : NULL;
}

/* Fetches the pointer for %n$: all scanf arguments are pointers. */
static void *positional(va_list args, int n)
{
    va_list ap;
    void *p = NULL;

    va_copy(ap, args);
    while (n-- > 0)
        p = va_arg(ap, void *);
    va_end(ap);
    return p;
}

int px_scan(struct px_file *f, const char *fmt, va_list args)
{
    struct in in = {.f = f, .width = -1};
    int assigned = 0, matched_any = 0, input_failure = 0;
    va_list ap;

    va_copy(ap, args);
    while (*fmt != '\0') {
        int suppress = 0, allocate = 0, position = 0, c;
        long width = 0;
        char length = 0, conv;
        void *dest = NULL;

        in.width = -1;
        if (isspace((unsigned char)*fmt)) {
            while (isspace((unsigned char)*fmt))
                fmt++;
            while ((c = peek(&in)) != EOF && isspace(c))
                take(&in);
            continue;
        }
        if (*fmt != '%' || fmt[1] == '%') {
            if (*fmt == '%') {
                fmt++;
                while ((c = peek(&in)) != EOF && isspace(c))
                    take(&in);
            }
            c = peek(&in);
            if (c != (unsigned char)*fmt) {
                input_failure = c == EOF;
                break;
            }
            take(&in);
            fmt++;
            continue;
        }
        fmt++;
        if (*fmt == '*') {
            suppress = 1;
            fmt++;
        }
        for (; isdigit((unsigned char)*fmt); fmt++)
            width = width * 10 + (*fmt - '0');
        if (*fmt == '$') {
            position = (int)width;
            width = 0;
            for (fmt++; isdigit((unsigned char)*fmt); fmt++)
                width = width * 10 + (*fmt - '0');
        }
        if (*fmt == 'm') {
            allocate = 1;
            fmt++;
        }
        if (*fmt != '\0' && strchr("hljztL", *fmt) != NULL) {
            length = *fmt++;
            if (length == 'h' && *fmt == 'h') { length = 'H'; fmt++; }
            else if (length == 'l' && *fmt == 'l') { length = 'q'; fmt++; }
        }
        conv = *fmt != '\0' ? *fmt++ : '\0';
        if (conv == 'C') { conv = 'c'; length = 'l'; }
        if (conv == 'S') { conv = 's'; length = 'l'; }
        if (conv == '\0')
            break;
        if (!suppress)
            dest = position ? positional(args, position) : va_arg(ap, void *);

        if (conv == 'n') {
            if (!suppress)
                store_integer(dest, length, (uintmax_t)in.count);
            continue;
        }
        if (conv != 'c' && conv != '[')
            while ((c = peek(&in)) != EOF && isspace(c))
                take(&in);
        if (peek(&in) == EOF) {
            input_failure = 1;
            break;
        }
        in.width = width ? width : conv == 'c' ? 1 : -1;
        in.len = 0;

        if (conv == 'd' || conv == 'i' || conv == 'u' || conv == 'o' || conv == 'x'
            || conv == 'X' || conv == 'p') {
            int base = conv == 'i' ? 0 : conv == 'o' ? 8 : conv == 'x' || conv == 'X' || conv == 'p' ? 16 : 10;

            if (!collect_integer(&in, base) || in.oom)
                break;
            uintmax_t v = conv == 'd' || conv == 'i' ? (uintmax_t)strtoimax(in.text, NULL, base)
                                                     : strtoumax(in.text, NULL, base);
            if (!suppress) {
                if (conv == 'p')
                    *(void **)dest = (void *)(uintptr_t)v;
                else
                    store_integer(dest, length, v);
            }
        } else if (conv != '\0' && strchr("aAeEfFgG", conv) != NULL) {
            if (!collect_float(&in) || in.oom)
                break;
            if (!suppress) {
                if (length == 'L')
                    *(long double *)dest = strtold(in.text, NULL);
                else if (length == 'l')
                    *(double *)dest = strtod(in.text, NULL);
                else
                    *(float *)dest = strtof(in.text, NULL);
            }
        } else if (conv == 's' || conv == 'c' || conv == '[') {
            unsigned char set[256];

            if (conv == '[' && (fmt = scanset(fmt, set)) == NULL)
                break;
            while ((c = peek(&in)) != EOF) {
                if (conv == 's' && isspace(c))
                    break;
                if (conv == '[' && !set[c])
                    break;
                keep(&in, take(&in));
            }
            if (in.oom || in.len == 0 || (conv == 'c' && width && (long)in.len != width))
                break;
            if (!suppress) {
                size_t n = in.len, extra = conv != 'c';
                void *to = dest;

                if (allocate) {
                    to = malloc((n + extra) * (length == 'l' ? sizeof(wchar_t) : 1));
                    if (to == NULL)
                        break;
                    *(void **)dest = to;
                }
                if (length == 'l') {
                    for (size_t i = 0; i < n + extra; i++)
                        ((wchar_t *)to)[i] = i < n ? (unsigned char)in.text[i] : 0;
                } else {
                    memcpy(to, in.text, n);
                    if (extra)
                        ((char *)to)[n] = '\0';
                }
            }
        } else {
            break;
        }
        matched_any = 1;
        if (!suppress)
            assigned++;
    }
    va_end(ap);
    free(in.text);
    if (in.oom)
        errno = ENOMEM;
    return (input_failure || (f->flags & PX_F_ERR)) && !matched_any ? EOF : assigned;
}
