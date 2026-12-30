/* vsnprintf - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <limits.h>
#include <string.h>
#include "internal.h"

struct target {
    char *s;
    size_t len, max;
};

static int to_string(void *ctx, const char *s, size_t n)
{
    struct target *t = ctx;

    if (t->len < t->max) {
        size_t room = t->max - t->len;

        memcpy(t->s + t->len, s, n < room ? n : room);
    }
    t->len += n;
    return 0;
}

int px_vsnprintf(char *restrict s, size_t size, const char *restrict fmt, va_list ap)
{
    struct target t = {s, 0, size ? size - 1 : 0};
    int n = px_format(to_string, &t, fmt, ap);

    if (size != 0)
        s[t.len < t.max ? t.len : t.max] = '\0';
    return n;
}
