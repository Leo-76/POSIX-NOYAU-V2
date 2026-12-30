/* open_memstream - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "internal.h"

struct memory {
    char **out;
    size_t *size_out;
    char *data;
    size_t len, cap, pos;
};

static void publish(struct memory *m)
{
    *m->out = m->data;
    *m->size_out = m->pos < m->len ? m->pos : m->len;
}

static ssize_t memory_write(struct px_file *f, const void *src, size_t n)
{
    struct memory *m = f->cookie;

    if (m->pos + n + 1 > m->cap) {
        size_t cap = (m->pos + n + 1) * 2;
        char *grown = realloc(m->data, cap);

        if (grown == NULL)
            return -1;
        m->data = grown;
        m->cap = cap;
    }
    if (m->pos > m->len)
        memset(m->data + m->len, 0, m->pos - m->len);
    memcpy(m->data + m->pos, src, n);
    m->pos += n;
    if (m->pos > m->len) {
        m->len = m->pos;
        m->data[m->len] = '\0';
    }
    publish(m);
    return (ssize_t)n;
}

static off_t memory_seek(struct px_file *f, off_t off, int whence)
{
    struct memory *m = f->cookie;
    off_t base = whence == SEEK_SET ? 0 : whence == SEEK_CUR ? (off_t)m->pos : (off_t)m->len;

    if (base + off < 0) {
        errno = EINVAL;
        return -1;
    }
    m->pos = (size_t)(base + off);
    publish(m);
    return (off_t)m->pos;
}

static int memory_close(struct px_file *f)
{
    publish(f->cookie);
    free(f->cookie);
    return 0;
}

px_FILE *px_open_memstream(char **out, size_t *size)
{
    struct memory *m;
    px_FILE *f;

    if (out == NULL || size == NULL) {
        errno = EINVAL;
        return NULL;
    }
    f = px_io_new();
    m = calloc(1, sizeof *m);
    if (f == NULL || m == NULL || (m->data = calloc(1, 64)) == NULL) {
        free(f);
        free(m);
        return NULL;
    }
    m->out = out;
    m->size_out = size;
    m->cap = 64;
    f->flags = PX_F_WRITE;
    f->write = memory_write;
    f->seek = memory_seek;
    f->close = memory_close;
    f->cookie = m;
    publish(m);
    px_io_link(f);
    return f;
}
