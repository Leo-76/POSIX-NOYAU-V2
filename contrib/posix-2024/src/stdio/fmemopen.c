/* fmemopen - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include "internal.h"

struct region {
    char *data, *owned;
    size_t size, len, pos;
    int append;
};

static ssize_t region_read(struct px_file *f, void *dst, size_t n)
{
    struct region *r = f->cookie;

    if (r->pos >= r->len)
        return 0;
    if (n > r->len - r->pos)
        n = r->len - r->pos;
    memcpy(dst, r->data + r->pos, n);
    r->pos += n;
    return (ssize_t)n;
}

static ssize_t region_write(struct px_file *f, const void *src, size_t n)
{
    struct region *r = f->cookie;

    if (r->append)
        r->pos = r->len;
    if (r->pos >= r->size) {
        errno = ENOSPC;
        return -1;
    }
    if (n > r->size - r->pos)
        n = r->size - r->pos;
    memcpy(r->data + r->pos, src, n);
    r->pos += n;
    if (r->pos > r->len) {
        r->len = r->pos;
        if (r->len < r->size)
            r->data[r->len] = '\0';
    }
    return (ssize_t)n;
}

static off_t region_seek(struct px_file *f, off_t off, int whence)
{
    struct region *r = f->cookie;
    off_t base = whence == SEEK_SET ? 0 : whence == SEEK_CUR ? (off_t)r->pos : (off_t)r->len;

    if (base + off < 0 || (size_t)(base + off) > r->size) {
        errno = EINVAL;
        return -1;
    }
    r->pos = (size_t)(base + off);
    return base + off;
}

static int region_close(struct px_file *f)
{
    struct region *r = f->cookie;

    free(r->owned);
    free(r);
    return 0;
}

px_FILE *px_fmemopen(void *restrict buf, size_t size, const char *restrict mode)
{
    unsigned flags;
    int oflags;
    struct region *r;
    px_FILE *f;

    if (px_io_mode(mode, &flags, &oflags) != 0)
        return NULL;
    f = px_io_new();
    r = calloc(1, sizeof *r);
    if (f == NULL || r == NULL)
        goto fail;
    if (buf == NULL) {
        buf = r->owned = calloc(1, size ? size : 1);
        if (buf == NULL)
            goto fail;
    }
    r->data = buf;
    r->size = size;
    if (flags & PX_F_APPEND) {
        r->append = 1;
        r->len = r->pos = r->owned ? 0 : strnlen(buf, size);
    } else if (oflags & O_TRUNC) {
        if (size > 0)
            r->data[0] = '\0';
    } else {
        r->len = size;
    }
    f->flags = flags;
    f->read = region_read;
    f->write = region_write;
    f->seek = region_seek;
    f->close = region_close;
    f->cookie = r;
    px_io_link(f);
    return f;

fail:
    free(r);
    free(f);
    return NULL;
}
