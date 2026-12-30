/* Wide character streams. In the C locale a wide character is one byte. */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "px_stdio.h"
#include "internal.h"

static void orient(px_FILE *f)
{
    if (f->orient == 0)
        f->orient = 1;
}

int px_fwide(px_FILE *f, int mode)
{
    int r;

    pthread_mutex_lock(&f->lock);
    if (f->orient == 0 && mode != 0)
        f->orient = mode > 0 ? 1 : -1;
    r = f->orient;
    pthread_mutex_unlock(&f->lock);
    return r;
}

wint_t px_fgetwc(px_FILE *f)
{
    int c;

    pthread_mutex_lock(&f->lock);
    orient(f);
    c = px_io_getc(f);
    pthread_mutex_unlock(&f->lock);
    return c == EOF ? WEOF : (wint_t)c;
}

wint_t px_getwc(px_FILE *f)
{
    return px_fgetwc(f);
}

wint_t px_getwchar(void)
{
    return px_fgetwc(px_stdin);
}

wint_t px_fputwc(wchar_t wc, px_FILE *f)
{
    unsigned char c = (unsigned char)wc;
    size_t done;

    if (wc < 0 || wc > 255) {
        errno = EILSEQ;
        pthread_mutex_lock(&f->lock);
        f->flags |= PX_F_ERR;
        pthread_mutex_unlock(&f->lock);
        return WEOF;
    }
    pthread_mutex_lock(&f->lock);
    orient(f);
    done = px_io_write(f, &c, 1);
    pthread_mutex_unlock(&f->lock);
    return done == 1 ? (wint_t)wc : WEOF;
}

wint_t px_putwc(wchar_t wc, px_FILE *f)
{
    return px_fputwc(wc, f);
}

wint_t px_putwchar(wchar_t wc)
{
    return px_fputwc(wc, px_stdout);
}

wint_t px_ungetwc(wint_t wc, px_FILE *f)
{
    int r;

    if (wc == WEOF || wc > 255)
        return WEOF;
    pthread_mutex_lock(&f->lock);
    orient(f);
    r = px_io_unget(f, (int)wc);
    pthread_mutex_unlock(&f->lock);
    return r == EOF ? WEOF : wc;
}

wchar_t *px_fgetws(wchar_t *restrict s, int n, px_FILE *restrict f)
{
    int i = 0, c = EOF, failed;

    if (n <= 0)
        return NULL;
    pthread_mutex_lock(&f->lock);
    orient(f);
    while (i < n - 1 && (c = px_io_getc(f)) != EOF) {
        s[i++] = c;
        if (c == '\n')
            break;
    }
    failed = (i == 0 && n > 1) || (c == EOF && (f->flags & PX_F_ERR));
    pthread_mutex_unlock(&f->lock);
    if (failed)
        return NULL;
    s[i] = L'\0';
    return s;
}

int px_fputws(const wchar_t *restrict s, px_FILE *restrict f)
{
    for (; *s != L'\0'; s++)
        if (px_fputwc(*s, f) == WEOF)
            return -1;
    return 0;
}

/* The bytes of a wide string, or NULL with errno set. */
static char *narrow(const wchar_t *w)
{
    size_t n = wcslen(w);
    char *s = malloc(n + 1);

    for (size_t i = 0; s != NULL && i <= n; i++) {
        if (w[i] < 0 || w[i] > 255) {
            free(s);
            errno = EILSEQ;
            return NULL;
        }
        s[i] = (char)w[i];
    }
    return s;
}

static int stream_sink(void *ctx, const char *s, size_t n)
{
    return px_io_write(ctx, s, n) != n;
}

int px_vfwprintf(px_FILE *restrict f, const wchar_t *restrict format, va_list ap)
{
    char *fmt = narrow(format);
    int r;

    if (fmt == NULL)
        return -1;
    pthread_mutex_lock(&f->lock);
    orient(f);
    r = px_format(stream_sink, f, fmt, ap);
    pthread_mutex_unlock(&f->lock);
    free(fmt);
    return r;
}

struct wide_buffer {
    wchar_t *s;
    size_t len, max;
};

static int buffer_sink(void *ctx, const char *s, size_t n)
{
    struct wide_buffer *b = ctx;

    for (size_t i = 0; i < n; i++, b->len++)
        if (b->len + 1 < b->max)
            b->s[b->len] = (unsigned char)s[i];
    return 0;
}

/* Unlike snprintf, not fitting is an error. */
int px_vswprintf(wchar_t *restrict s, size_t n, const wchar_t *restrict format, va_list ap)
{
    struct wide_buffer b = {s, 0, n};
    char *fmt = narrow(format);
    int r;

    if (fmt == NULL)
        return -1;
    r = px_format(buffer_sink, &b, fmt, ap);
    free(fmt);
    if (n == 0)
        return -1;
    s[b.len < n ? b.len : n - 1] = L'\0';
    if (r >= 0 && b.len >= n) {
        errno = EOVERFLOW;
        return -1;
    }
    return r;
}

int px_vfwscanf(px_FILE *restrict f, const wchar_t *restrict format, va_list ap)
{
    char *fmt = narrow(format);
    int r;

    if (fmt == NULL)
        return EOF;
    pthread_mutex_lock(&f->lock);
    orient(f);
    r = px_scan(f, fmt, ap);
    pthread_mutex_unlock(&f->lock);
    free(fmt);
    return r;
}

int px_vswscanf(const wchar_t *restrict s, const wchar_t *restrict format, va_list ap)
{
    char *in = narrow(s), *fmt = narrow(format);
    int r = in != NULL && fmt != NULL ? px_vsscanf(in, fmt, ap) : EOF;

    free(in);
    free(fmt);
    return r;
}

#define FORWARD(name, last, call) \
    va_list ap; \
    int r; \
    va_start(ap, last); \
    r = call; \
    va_end(ap); \
    return r

int px_vwprintf(const wchar_t *restrict format, va_list ap)
{
    return px_vfwprintf(px_stdout, format, ap);
}

int px_vwscanf(const wchar_t *restrict format, va_list ap)
{
    return px_vfwscanf(px_stdin, format, ap);
}

int px_wprintf(const wchar_t *restrict format, ...)
{
    FORWARD(wprintf, format, px_vwprintf(format, ap));
}

int px_fwprintf(px_FILE *restrict f, const wchar_t *restrict format, ...)
{
    FORWARD(fwprintf, format, px_vfwprintf(f, format, ap));
}

int px_swprintf(wchar_t *restrict s, size_t n, const wchar_t *restrict format, ...)
{
    FORWARD(swprintf, format, px_vswprintf(s, n, format, ap));
}

int px_wscanf(const wchar_t *restrict format, ...)
{
    FORWARD(wscanf, format, px_vwscanf(format, ap));
}

int px_fwscanf(px_FILE *restrict f, const wchar_t *restrict format, ...)
{
    FORWARD(fwscanf, format, px_vfwscanf(f, format, ap));
}

int px_swscanf(const wchar_t *restrict s, const wchar_t *restrict format, ...)
{
    FORWARD(swscanf, format, px_vswscanf(s, format, ap));
}

/* ---- open_wmemstream ---- */

struct wide_memory {
    wchar_t **out;
    size_t *size_out;
    wchar_t *data;
    size_t len, cap, pos;           /* in wide characters */
};

static void publish(struct wide_memory *m)
{
    *m->out = m->data;
    *m->size_out = m->pos < m->len ? m->pos : m->len;
}

static ssize_t memory_write(struct px_file *f, const void *src, size_t n)
{
    struct wide_memory *m = f->cookie;
    const unsigned char *bytes = src;

    if (m->pos + n + 1 > m->cap) {
        size_t cap = (m->pos + n + 1) * 2;
        wchar_t *grown = realloc(m->data, cap * sizeof *grown);

        if (grown == NULL)
            return -1;
        m->data = grown;
        m->cap = cap;
    }
    while (m->len < m->pos)
        m->data[m->len++] = L'\0';
    for (size_t i = 0; i < n; i++)
        m->data[m->pos++] = bytes[i];
    if (m->pos > m->len) {
        m->len = m->pos;
        m->data[m->len] = L'\0';
    }
    publish(m);
    return (ssize_t)n;
}

static off_t memory_seek(struct px_file *f, off_t off, int whence)
{
    struct wide_memory *m = f->cookie;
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

px_FILE *px_open_wmemstream(wchar_t **out, size_t *size)
{
    struct wide_memory *m;
    px_FILE *f;

    if (out == NULL || size == NULL) {
        errno = EINVAL;
        return NULL;
    }
    f = px_io_new();
    m = calloc(1, sizeof *m);
    if (f == NULL || m == NULL || (m->data = calloc(16, sizeof *m->data)) == NULL) {
        free(f);
        free(m);
        return NULL;
    }
    m->out = out;
    m->size_out = size;
    m->cap = 16;
    f->flags = PX_F_WRITE;
    f->orient = 1;
    f->write = memory_write;
    f->seek = memory_seek;
    f->close = memory_close;
    f->cookie = m;
    publish(m);
    px_io_link(f);
    return f;
}
