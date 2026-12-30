/* strfmon - POSIX.1-2024, <monetary.h>. The C locale defines no currency
 * symbol, separator or grouping; negative amounts take a "-" sign. */
#include <errno.h>
#include <limits.h>
#include <locale.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "px_monetary.h"

struct out {
    char *s;
    size_t len, max;
    int full;
};

static void put(struct out *o, const char *s, size_t n)
{
    if (o->full || n >= o->max - o->len) {
        o->full = 1;
        return;
    }
    memcpy(o->s + o->len, s, n);
    o->len += n;
}

static void spaces(struct out *o, long n)
{
    while (n-- > 0)
        put(o, " ", 1);
}

static int number(const char **f)
{
    int v = 0;

    while (**f >= '0' && **f <= '9' && v < 10000)
        v = v * 10 + *(*f)++ - '0';
    return v;
}

static ssize_t format(char *restrict s, size_t max, const char *f, va_list ap)
{
    struct out o = {s, 0, max, max == 0};

    for (; *f != '\0'; f++) {
        char fill = ' ', body[512];
        int paren = 0, left = 0, width, width_left = -1, right = 2, n, negative;
        double v;

        if (*f != '%') {
            put(&o, f, 1);
            continue;
        }
        f++;
        if (*f == '%') {
            put(&o, "%", 1);
            continue;
        }
        for (;; f++) {
            if (*f == '=' && f[1] != '\0')
                fill = *++f;
            else if (*f == '(')
                paren = 1;
            else if (*f == '-')
                left = 1;
            else if (*f != '^' && *f != '+' && *f != '!')
                break;
        }
        width = number(&f);
        if (*f == '#') {
            f++;
            width_left = number(&f);
        }
        if (*f == '.') {
            f++;
            right = number(&f);
        }
        if ((*f != 'i' && *f != 'n') || width > 4096 || width_left > 400 || right > 100) {
            errno = EINVAL;
            return -1;
        }
        v = va_arg(ap, double);
        negative = signbit(v) && !isnan(v);
        n = snprintf(body, sizeof body, "%.*f", right, fabs(v));
        char field[1024];
        size_t len = 0;
        int pad = 0;

        if (width_left >= 0) {              /* align the integer digits */
            int digits = (int)strcspn(body, ".");

            pad = width_left > digits ? width_left - digits : 0;
        }
        if (negative)
            field[len++] = paren ? '(' : '-';
        else if (width_left >= 0)
            field[len++] = ' ';             /* room for the sign */
        memset(field + len, fill, (size_t)pad);
        len += (size_t)pad;
        memcpy(field + len, body, (size_t)n);
        len += (size_t)n;
        if (negative && paren)
            field[len++] = ')';
        if (!left)
            spaces(&o, (long)width - (long)len);
        put(&o, field, len);
        if (left)
            spaces(&o, (long)width - (long)len);
    }
    if (o.full) {
        errno = E2BIG;
        return -1;
    }
    o.s[o.len] = '\0';
    return (ssize_t)o.len;
}

ssize_t px_strfmon(char *restrict s, size_t max, const char *restrict fmt, ...)
{
    va_list ap;
    ssize_t r;

    va_start(ap, fmt);
    r = format(s, max, fmt, ap);
    va_end(ap);
    return r;
}

ssize_t px_strfmon_l(char *restrict s, size_t max, locale_t loc, const char *restrict fmt, ...)
{
    va_list ap;
    ssize_t r;

    (void)loc;
    va_start(ap, fmt);
    r = format(s, max, fmt, ap);
    va_end(ap);
    return r;
}
