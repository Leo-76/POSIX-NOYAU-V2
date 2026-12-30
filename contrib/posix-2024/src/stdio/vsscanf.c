/* vsscanf - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include "internal.h"

struct source {
    const char *s;
    size_t left;
};

static ssize_t from_string(struct px_file *f, void *data, size_t n)
{
    struct source *src = f->cookie;

    if (n > src->left)
        n = src->left;
    memcpy(data, src->s, n);
    src->s += n;
    src->left -= n;
    return (ssize_t)n;
}

int px_vsscanf(const char *restrict s, const char *restrict fmt, va_list ap)
{
    struct source src = {s, strlen(s)};
    unsigned char buf[256];
    struct px_file f = {.fd = -1, .flags = PX_F_READ, .buf = buf, .cap = sizeof buf,
                        .read = from_string, .cookie = &src};

    return px_scan(&f, fmt, ap);
}
