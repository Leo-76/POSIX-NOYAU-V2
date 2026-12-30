#ifndef PX_STDIO_INTERNAL_H
#define PX_STDIO_INTERNAL_H

#include <pthread.h>
#include <stdarg.h>
#include <stddef.h>
#include <sys/types.h>

enum {
    PX_F_READ = 1, PX_F_WRITE = 2, PX_F_APPEND = 4, PX_F_EOF = 8, PX_F_ERR = 16,
    PX_F_LINE = 32, PX_F_NONE = 64, PX_F_MYBUF = 128, PX_F_STATIC = 256,
    PX_F_TTYCHECK = 512     /* choose line buffering on first write if a terminal */
};

struct px_file {
    int fd;                         /* -1 for memory streams */
    unsigned flags;
    unsigned char *buf;
    size_t cap, rpos, rlen, wlen;
    unsigned char unget[8];
    int nunget;
    int orient;                     /* <0 bytes, >0 wide characters */
    ssize_t (*read)(struct px_file *, void *, size_t);
    ssize_t (*write)(struct px_file *, const void *, size_t);
    off_t (*seek)(struct px_file *, off_t, int);
    int (*close)(struct px_file *);
    void *cookie;
    pid_t pid;                      /* child of popen */
    pthread_mutex_t lock;
    struct px_file *prev, *next;
    unsigned char small[1];
};

/* All of these expect the stream lock to be held. */
int px_io_flush(struct px_file *f);
int px_io_fill(struct px_file *f);
int px_io_getc(struct px_file *f);
int px_io_unget(struct px_file *f, int c);
size_t px_io_write(struct px_file *f, const void *data, size_t n);
size_t px_io_read(struct px_file *f, void *data, size_t n);
int px_io_seek(struct px_file *f, off_t off, int whence);
off_t px_io_tell(struct px_file *f);

struct px_file *px_io_new(void);
void px_io_link(struct px_file *f);
void px_io_unlink(struct px_file *f);
int px_io_flush_all(void);
void px_io_use_fd(struct px_file *f, int fd);
int px_io_mode(const char *mode, unsigned *flags, int *oflags);

/* Formatting engine: `sink` returns non-zero on failure. */
typedef int (*px_sink)(void *ctx, const char *s, size_t n);
int px_format(px_sink sink, void *ctx, const char *fmt, va_list ap);
int px_scan(struct px_file *f, const char *fmt, va_list ap);

#endif
