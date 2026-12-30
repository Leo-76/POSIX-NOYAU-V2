/* Buffering shared by every <stdio.h> function. */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "px_stdio_types.h"
#include "internal.h"

static ssize_t fd_read(struct px_file *f, void *b, size_t n) { return read(f->fd, b, n); }
static ssize_t fd_write(struct px_file *f, const void *b, size_t n) { return write(f->fd, b, n); }
static off_t fd_seek(struct px_file *f, off_t o, int w) { return lseek(f->fd, o, w); }
static int fd_close(struct px_file *f) { return close(f->fd); }

#define STD(n, fl) { .fd = n, .flags = (fl) | PX_F_STATIC, .read = fd_read, .write = fd_write, \
    .seek = fd_seek, .close = fd_close, .lock = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP }

static struct px_file std_in = STD(0, PX_F_READ);
static struct px_file std_out = STD(1, PX_F_WRITE | PX_F_TTYCHECK);
static struct px_file std_err = STD(2, PX_F_WRITE | PX_F_NONE);
px_FILE *const px_stdin = &std_in, *const px_stdout = &std_out, *const px_stderr = &std_err;

static struct px_file *open_streams;
static pthread_mutex_t list_lock = PTHREAD_MUTEX_INITIALIZER;

static void flush_at_exit(void) { px_io_flush_all(); }

__attribute__((constructor)) static void register_flush(void) { atexit(flush_at_exit); }

struct px_file *px_io_new(void)
{
    struct px_file *f = calloc(1, sizeof *f);
    pthread_mutexattr_t a;

    if (f == NULL)
        return NULL;
    f->fd = -1;
    pthread_mutexattr_init(&a);
    pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&f->lock, &a);
    pthread_mutexattr_destroy(&a);
    return f;
}

void px_io_use_fd(struct px_file *f, int fd)
{
    f->fd = fd;
    f->read = fd_read;
    f->write = fd_write;
    f->seek = fd_seek;
    f->close = fd_close;
    f->flags |= PX_F_TTYCHECK;
}

void px_io_link(struct px_file *f)
{
    pthread_mutex_lock(&list_lock);
    f->next = open_streams;
    if (open_streams != NULL)
        open_streams->prev = f;
    open_streams = f;
    pthread_mutex_unlock(&list_lock);
}

void px_io_unlink(struct px_file *f)
{
    pthread_mutex_lock(&list_lock);
    if (f->prev != NULL)
        f->prev->next = f->next;
    else if (open_streams == f)
        open_streams = f->next;
    if (f->next != NULL)
        f->next->prev = f->prev;
    f->prev = f->next = NULL;
    pthread_mutex_unlock(&list_lock);
}

int px_io_flush_all(void)
{
    int result = 0;

    pthread_mutex_lock(&list_lock);
    for (struct px_file *f = open_streams; f != NULL; f = f->next)
        if (px_io_flush(f) != 0)
            result = EOF;
    pthread_mutex_unlock(&list_lock);
    if (px_io_flush(&std_out) != 0 || px_io_flush(&std_err) != 0)
        result = EOF;
    return result;
}

static int write_all(struct px_file *f, const unsigned char *p, size_t n)
{
    while (n > 0) {
        ssize_t done = f->write(f, p, n);

        if (done <= 0) {
            f->flags |= PX_F_ERR;
            return EOF;
        }
        p += done;
        n -= (size_t)done;
    }
    return 0;
}

int px_io_flush(struct px_file *f)
{
    size_t n = f->wlen;

    f->wlen = 0;
    return n == 0 ? 0 : write_all(f, f->buf, n);
}

static void set_buffer(struct px_file *f)
{
    if (f->flags & PX_F_TTYCHECK) {
        int saved = errno;

        if (f->fd >= 0 && isatty(f->fd))
            f->flags |= PX_F_LINE;
        f->flags &= ~(unsigned)PX_F_TTYCHECK;
        errno = saved;
    }
    if (f->buf != NULL)
        return;
    if (!(f->flags & PX_F_NONE) && (f->buf = malloc(BUFSIZ)) != NULL) {
        f->cap = BUFSIZ;
        f->flags |= PX_F_MYBUF;
    } else {
        f->buf = f->small;
        f->cap = 1;
        f->flags |= PX_F_NONE;
    }
}

/* Gives unread input back to the file before writing. */
static void drop_input(struct px_file *f)
{
    off_t back = (off_t)(f->rlen - f->rpos) + f->nunget;

    if (back != 0 && f->seek != NULL) {
        int saved = errno;

        f->seek(f, -back, SEEK_CUR);
        errno = saved;
    }
    f->rpos = f->rlen = 0;
    f->nunget = 0;
}

size_t px_io_write(struct px_file *f, const void *data, size_t n)
{
    const unsigned char *p = data;

    if (f->orient == 0)
        f->orient = -1;

    if (!(f->flags & PX_F_WRITE)) {
        errno = EBADF;
        f->flags |= PX_F_ERR;
        return 0;
    }
    set_buffer(f);
    if (f->rlen != 0 || f->nunget != 0)
        drop_input(f);
    if (f->flags & PX_F_NONE)
        return write_all(f, p, n) == 0 ? n : 0;
    for (size_t i = 0; i < n; i++) {
        if (f->wlen == f->cap && px_io_flush(f) != 0)
            return i;
        f->buf[f->wlen++] = p[i];
    }
    if ((f->flags & PX_F_LINE) && memchr(p, '\n', n) != NULL && px_io_flush(f) != 0)
        return 0;
    return n;
}

int px_io_fill(struct px_file *f)
{
    ssize_t got;

    if (f->orient == 0)
        f->orient = -1;

    if (!(f->flags & PX_F_READ)) {
        errno = EBADF;
        f->flags |= PX_F_ERR;
        return EOF;
    }
    if (px_io_flush(f) != 0)
        return EOF;
    set_buffer(f);
    if ((f->flags & (PX_F_LINE | PX_F_NONE)) && f != &std_out && (std_out.flags & PX_F_LINE))
        px_io_flush(&std_out);
    f->rpos = f->rlen = 0;
    got = f->read(f, f->buf, f->cap);
    if (got <= 0) {
        f->flags |= got == 0 ? PX_F_EOF : PX_F_ERR;
        return EOF;
    }
    f->rlen = (size_t)got;
    return 0;
}

int px_io_getc(struct px_file *f)
{
    if (f->nunget > 0)
        return f->unget[--f->nunget];
    if (f->rpos >= f->rlen && ((f->flags & PX_F_EOF) || px_io_fill(f) != 0))
        return EOF;
    return f->buf[f->rpos++];
}

int px_io_unget(struct px_file *f, int c)
{
    if (c == EOF || f->nunget == (int)sizeof f->unget || !(f->flags & PX_F_READ))
        return EOF;
    f->unget[f->nunget++] = (unsigned char)c;
    f->flags &= ~(unsigned)PX_F_EOF;
    return (unsigned char)c;
}

size_t px_io_read(struct px_file *f, void *data, size_t n)
{
    unsigned char *p = data;
    size_t i = 0;

    while (i < n) {
        int c = px_io_getc(f);

        if (c == EOF)
            break;
        p[i++] = (unsigned char)c;
        if (f->nunget == 0 && f->rpos < f->rlen) {      /* copy the buffered run */
            size_t run = f->rlen - f->rpos;

            if (run > n - i)
                run = n - i;
            memcpy(p + i, f->buf + f->rpos, run);
            f->rpos += run;
            i += run;
        }
    }
    return i;
}

int px_io_seek(struct px_file *f, off_t off, int whence)
{
    if (f->seek == NULL) {
        errno = ESPIPE;
        return -1;
    }
    if (px_io_flush(f) != 0)
        return -1;
    if (whence == SEEK_CUR)
        off -= (off_t)(f->rlen - f->rpos) + f->nunget;
    if (f->seek(f, off, whence) < 0)
        return -1;
    f->rpos = f->rlen = 0;
    f->nunget = 0;
    f->flags &= ~(unsigned)PX_F_EOF;
    return 0;
}

off_t px_io_tell(struct px_file *f)
{
    off_t pos;

    if (f->seek == NULL) {
        errno = ESPIPE;
        return -1;
    }
    if ((f->flags & PX_F_APPEND) && px_io_flush(f) != 0)
        return -1;
    pos = f->seek(f, 0, SEEK_CUR);
    if (pos < 0)
        return -1;
    return pos - (off_t)(f->rlen - f->rpos) - f->nunget + (off_t)f->wlen;
}

int px_io_mode(const char *mode, unsigned *flags, int *oflags)
{
    switch (mode[0]) {
    case 'r': *flags = PX_F_READ; *oflags = 0; break;
    case 'w': *flags = PX_F_WRITE; *oflags = O_CREAT | O_TRUNC; break;
    case 'a': *flags = PX_F_WRITE | PX_F_APPEND; *oflags = O_CREAT | O_APPEND; break;
    default:
        errno = EINVAL;
        return -1;
    }
    for (const char *p = mode + 1; *p != '\0'; p++) {
        if (*p == '+')
            *flags |= PX_F_READ | PX_F_WRITE;
        else if (*p == 'x')
            *oflags |= O_EXCL;
        else if (*p == 'e')
            *oflags |= O_CLOEXEC;
    }
    *oflags |= (*flags & PX_F_READ) && (*flags & PX_F_WRITE) ? O_RDWR
             : (*flags & PX_F_WRITE) ? O_WRONLY : O_RDONLY;
    return 0;
}
