/* <stdio.h> streams and wide-character stream I/O, over file descriptors, memory or pipes.
 * The first member mimics the host FILE so that header inlines (getc_unlocked, putc_unlocked) fall
 * through to __uflow/__overflow below. */
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>
#include <wchar.h>

#undef getc
#undef putc
#undef getchar
#undef putchar
#undef feof
#undef ferror
#undef fileno
#undef getc_unlocked
#undef putc_unlocked
#undef getchar_unlocked
#undef putchar_unlocked
#undef stdin
#undef stdout
#undef stderr
extern char **environ;

#define EOFBIT 0x10
#define ERRBIT 0x20
enum { RD = 1, WR = 2, APPEND = 4, HEAPBUF = 8, STATIC_F = 16, UNBUF = 32, LINEBUF = 64, MODESET = 128 };
typedef struct Stream {
    FILE pub;                       /* only _flags is used */
    int fd, mode, orient;
    unsigned char *buf; size_t size, rpos, rlen, wlen;
    unsigned char back[8]; int nback;
    void *owner; unsigned depth; int lock;
    pid_t pid;                      /* popen child */
    /* memory streams */
    char *mem; size_t mlen, mcap, mpos; int own, grow;
    char **outp; size_t *outsize; wchar_t **woutp; mbstate_t wst;
    struct Stream *next, *prev;
    unsigned char one;
} Stream;
#define S(f) ((Stream *)(void *)(f))

static unsigned char inbuf[BUFSIZ], outbuf[BUFSIZ];
static Stream sin_ = {.fd = 0, .mode = RD | STATIC_F, .buf = inbuf, .size = BUFSIZ};
static Stream sout_ = {.fd = 1, .mode = WR | STATIC_F, .buf = outbuf, .size = BUFSIZ};
static Stream serr_ = {.fd = 2, .mode = WR | STATIC_F | UNBUF | MODESET};
FILE *stdin = &sin_.pub, *stdout = &sout_.pub, *stderr = &serr_.pub;
static Stream *open_list;
static int list_lock;
static void spin(int *l) { while (__atomic_exchange_n(l, 1, __ATOMIC_ACQUIRE)) syscall(SYS_sched_yield); }
static void unspin(int *l) { __atomic_store_n(l, 0, __ATOMIC_RELEASE); }

static __thread char self;
int ftrylockfile(FILE *f) {
    Stream *s = S(f);
    if (__atomic_load_n(&s->owner, __ATOMIC_RELAXED) == &self) { s->depth++; return 0; }
    if (__atomic_exchange_n(&s->lock, 1, __ATOMIC_ACQUIRE)) return 1;
    __atomic_store_n(&s->owner, &self, __ATOMIC_RELAXED); s->depth = 1;
    return 0;
}
void flockfile(FILE *f) { while (ftrylockfile(f)) syscall(SYS_sched_yield); }
void funlockfile(FILE *f) {
    Stream *s = S(f);
    if (--s->depth) return;
    __atomic_store_n(&s->owner, NULL, __ATOMIC_RELAXED);
    __atomic_store_n(&s->lock, 0, __ATOMIC_RELEASE);
}
#define LOCKED(f, type, expr) do { flockfile(f); type r_ = (expr); funlockfile(f); return r_; } while (0)

static void seterr(Stream *s) { s->pub._flags |= ERRBIT; }
static void setup(Stream *s) {              /* choose buffering at first use */
    if (s->mode & MODESET) return;
    s->mode |= MODESET;
    if (!s->mem && !s->grow) {
        int saved = errno;
        if (isatty(s->fd)) s->mode |= LINEBUF;
        errno = saved;
    }
    if (!s->buf) {
        s->buf = malloc(BUFSIZ);
        if (s->buf) s->size = BUFSIZ, s->mode |= HEAPBUF; else s->mode |= UNBUF;
    }
}

/* ---- raw transfer: descriptor or memory ---- */
static int memgrow(Stream *s, size_t need) {
    size_t unit = s->woutp ? sizeof(wchar_t) : 1;
    if (need + 1 > s->mcap) {
        size_t cap = s->mcap * 2 > need + 64 ? s->mcap * 2 : need + 64;
        char *m = realloc(s->mem, cap * unit);
        if (!m) return -1;
        memset(m + s->mcap * unit, 0, (cap - s->mcap) * unit);
        s->mem = m; s->mcap = cap;
    }
    return 0;
}
static void publish(Stream *s) {
    size_t n = s->mpos < s->mlen ? s->mpos : s->mlen;
    if (s->woutp) *s->woutp = (wchar_t *)(void *)s->mem, ((wchar_t *)(void *)s->mem)[s->mlen] = 0;
    else *s->outp = s->mem, s->mem[s->mlen] = 0;
    *s->outsize = n;
}
static ssize_t rawwrite(Stream *s, const unsigned char *p, size_t n) {
    if (s->woutp) {                          /* bytes are UTF-8, stored as wide characters */
        for (size_t i = 0; i < n; i++) {
            char c = (char)p[i]; wchar_t wc;
            size_t r = mbrtowc(&wc, &c, 1, &s->wst);
            if (r == (size_t)-1) return -1;
            if (r == (size_t)-2) continue;
            if (memgrow(s, s->mpos + 1)) return -1;
            ((wchar_t *)(void *)s->mem)[s->mpos++] = wc;
            if (s->mpos > s->mlen) s->mlen = s->mpos;
        }
        publish(s);
        return (ssize_t)n;
    }
    if (s->grow) {
        if (memgrow(s, s->mpos + n)) return -1;
        memcpy(s->mem + s->mpos, p, n); s->mpos += n;
        if (s->mpos > s->mlen) s->mlen = s->mpos;
        publish(s);
        return (ssize_t)n;
    }
    if (s->mem) {                            /* fixed memory buffer */
        if (s->mode & APPEND) s->mpos = s->mlen;
        size_t room = s->mcap - s->mpos, k = n < room ? n : room;
        memcpy(s->mem + s->mpos, p, k); s->mpos += k;
        if (s->mpos > s->mlen) { s->mlen = s->mpos; if (s->mlen < s->mcap) s->mem[s->mlen] = 0; else if (!(s->mode & RD)) s->mem[s->mcap - 1] = 0; }
        if (k < n) { errno = ENOSPC; return k ? (ssize_t)k : -1; }
        return (ssize_t)k;
    }
    return write(s->fd, p, n);
}
static ssize_t rawread(Stream *s, unsigned char *p, size_t n) {
    if (s->mem) {
        size_t have = s->mpos < s->mlen ? s->mlen - s->mpos : 0, k = n < have ? n : have;
        memcpy(p, s->mem + s->mpos, k); s->mpos += k;
        return (ssize_t)k;
    }
    return read(s->fd, p, n);
}
static int writeall(Stream *s, const unsigned char *p, size_t n) {
    while (n) {
        ssize_t w = rawwrite(s, p, n);
        if (w <= 0) { if (w < 0 && errno == EINTR) continue; seterr(s); return -1; }
        p += w; n -= (size_t)w;
    }
    return 0;
}
static int flushw(Stream *s) {
    if (!s->wlen) return 0;
    int r = writeall(s, s->buf, s->wlen);
    s->wlen = 0;
    return r;
}
static off_t rawseek(Stream *s, off_t off, int whence) {
    if (!s->mem && !s->grow) return lseek(s->fd, off, whence);
    off_t base = whence == SEEK_SET ? 0 : whence == SEEK_CUR ? (off_t)s->mpos : (off_t)s->mlen;
    off_t at = base + off;
    if (at < 0 || (!s->grow && at > (off_t)s->mcap)) { errno = EINVAL; return -1; }
    if (s->grow && memgrow(s, (size_t)at)) return -1;
    s->mpos = (size_t)at;
    if (s->grow) { if (s->mpos > s->mlen) s->mlen = s->mpos; publish(s); }
    return at;
}
/* drop read-ahead so that the file offset matches the stream position */
static void unread(Stream *s) {
    off_t ahead = (off_t)(s->rlen - s->rpos) + s->nback;
    if (ahead) { int saved = errno; rawseek(s, -ahead, SEEK_CUR); errno = saved; }
    s->rpos = s->rlen = 0; s->nback = 0;
}

static int fflush_one(Stream *s) {
    if (s->wlen) return flushw(s);
    if (s->rlen > s->rpos || s->nback) unread(s);
    return 0;
}
int fflush(FILE *f) {
    if (f) { flockfile(f); int r = fflush_one(S(f)); funlockfile(f); return r ? EOF : 0; }
    int r = 0;
    spin(&list_lock);
    for (Stream *s = open_list; s; s = s->next) if (s->wlen) { flockfile(&s->pub); if (flushw(s)) r = EOF; funlockfile(&s->pub); }
    unspin(&list_lock);
    if (flushw(&sout_) | flushw(&serr_)) r = EOF;
    return r;
}

/* ---- byte input and output, unlocked ---- */
static int getbyte(Stream *s) {
    if (s->nback) return s->back[--s->nback];
    if (s->rpos < s->rlen) return s->buf[s->rpos++];
    if (!(s->mode & RD)) { seterr(s); errno = EBADF; return EOF; }
    if (s->pub._flags & EOFBIT) return EOF;
    setup(s);
    if (s->wlen && flushw(s)) return EOF;
    if (s->mode & (LINEBUF | UNBUF)) if (sout_.mode & LINEBUF) flushw(&sout_);
    unsigned char *to = s->mode & UNBUF ? &s->one : s->buf;
    ssize_t n;
    do n = rawread(s, to, s->mode & UNBUF ? 1 : s->size); while (n < 0 && errno == EINTR);
    if (n <= 0) { if (n) seterr(s); else s->pub._flags |= EOFBIT; return EOF; }
    if (s->mode & UNBUF) return s->one;
    s->rlen = (size_t)n; s->rpos = 1;
    return s->buf[0];
}
static size_t putbytes(Stream *s, const unsigned char *p, size_t n) {
    if (!(s->mode & WR)) { seterr(s); errno = EBADF; return 0; }
    setup(s);
    if (s->rlen > s->rpos || s->nback) unread(s);
    s->rpos = s->rlen = 0;
    if (s->mode & UNBUF) return writeall(s, p, n) ? 0 : n;
    for (size_t done = 0; done < n;) {
        if (s->wlen == s->size && flushw(s)) return done;
        size_t k = s->size - s->wlen;
        if (k > n - done) k = n - done;
        memcpy(s->buf + s->wlen, p + done, k);
        s->wlen += k; done += k;
    }
    if ((s->mode & LINEBUF) && memchr(p, '\n', n) && flushw(s)) return 0;
    return n;
}
int getc_unlocked(FILE *f) { return getbyte(S(f)); }
int putc_unlocked(int c, FILE *f) { unsigned char b = (unsigned char)c; return putbytes(S(f), &b, 1) ? b : EOF; }
int getchar_unlocked(void) { return getbyte(S(stdin)); }
int putchar_unlocked(int c) { return putc_unlocked(c, stdout); }
int __uflow(FILE *f) { return getbyte(S(f)); }
int __overflow(FILE *f, int c) { return putc_unlocked(c, f); }
int fgetc(FILE *f) { LOCKED(f, int, getbyte(S(f))); }
int getc(FILE *f) { return fgetc(f); }
int getchar(void) { return fgetc(stdin); }
int fputc(int c, FILE *f) { LOCKED(f, int, putc_unlocked(c, f)); }
int putc(int c, FILE *f) { return fputc(c, f); }
int putchar(int c) { return fputc(c, stdout); }
static int pushback(Stream *s, unsigned char c) {
    if (s->nback == (int)sizeof s->back) return 0;
    s->back[s->nback++] = c; s->pub._flags &= ~EOFBIT;
    return 1;
}
int ungetc(int c, FILE *f) {
    if (c == EOF) return EOF;
    flockfile(f);
    int r = pushback(S(f), (unsigned char)c) ? (unsigned char)c : EOF;
    funlockfile(f);
    return r;
}
char *fgets(char *restrict out, int n, FILE *restrict f) {
    if (n <= 0) return NULL;
    flockfile(f);
    int i = 0, c = 0;
    while (i < n - 1 && (c = getbyte(S(f))) != EOF) { out[i++] = (char)c; if (c == '\n') break; }
    int bad = (c == EOF && !i) || (S(f)->pub._flags & ERRBIT);
    funlockfile(f);
    if (bad && n > 1) return NULL;
    out[i] = 0;
    return out;
}
char *gets(char *out) {          /* obsolescent and unsafe by design: no bound */
    int i = 0, c;
    while ((c = getchar()) != EOF && c != '\n') out[i++] = (char)c;
    if (c == EOF && !i) return NULL;
    out[i] = 0;
    return out;
}
int fputs(const char *restrict s, FILE *restrict f) {
    size_t n = strlen(s);
    LOCKED(f, int, putbytes(S(f), (const unsigned char *)s, n) == n ? 0 : EOF);
}
int puts(const char *s) {
    flockfile(stdout);
    int r = fputs(s, stdout) == EOF || putc_unlocked('\n', stdout) == EOF ? EOF : 0;
    funlockfile(stdout);
    return r;
}
size_t fread(void *restrict out, size_t size, size_t n, FILE *restrict f) {
    size_t total, got = 0;
    if (!size || !n) return 0;
    if (__builtin_mul_overflow(size, n, &total)) { errno = EOVERFLOW; return 0; }
    flockfile(f);
    for (int c; got < total && (c = getbyte(S(f))) != EOF;) {
        ((unsigned char *)out)[got++] = (unsigned char)c;
        Stream *s = S(f);
        size_t k = s->nback ? 0 : s->rlen - s->rpos;
        if (k > total - got) k = total - got;
        if (k) { memcpy((char *)out + got, s->buf + s->rpos, k); s->rpos += k; got += k; }
    }
    funlockfile(f);
    return got / size;
}
size_t fwrite(const void *restrict p, size_t size, size_t n, FILE *restrict f) {
    size_t total;
    if (!size || !n) return 0;
    if (__builtin_mul_overflow(size, n, &total)) { errno = EOVERFLOW; return 0; }
    LOCKED(f, size_t, putbytes(S(f), p, total) / size);
}

/* ---- positioning and state ---- */
int fseeko(FILE *f, off_t off, int whence) {
    Stream *s = S(f);
    flockfile(f);
    int r = -1;
    if (whence != SEEK_SET && whence != SEEK_CUR && whence != SEEK_END) errno = EINVAL;
    else if (!flushw(s)) {
        if (whence == SEEK_CUR) off -= (off_t)(s->rlen - s->rpos) + s->nback;
        if (rawseek(s, off, whence) >= 0) { s->rpos = s->rlen = 0; s->nback = 0; s->pub._flags &= ~EOFBIT; r = 0; }
    }
    funlockfile(f);
    return r;
}
int fseek(FILE *f, long off, int whence) { return fseeko(f, off, whence); }
off_t ftello(FILE *f) {
    Stream *s = S(f);
    flockfile(f);
    if ((s->mode & APPEND) && s->wlen) flushw(s);
    off_t at = rawseek(s, 0, SEEK_CUR);
    if (at >= 0) at += (off_t)s->wlen - (off_t)(s->rlen - s->rpos) - s->nback;
    funlockfile(f);
    return at;
}
long ftell(FILE *f) { return ftello(f); }
void rewind(FILE *f) { flockfile(f); fseeko(f, 0, SEEK_SET); S(f)->pub._flags &= ~ERRBIT; funlockfile(f); }
int fgetpos(FILE *restrict f, fpos_t *restrict pos) { off_t at = ftello(f); if (at < 0) return -1; pos->__pos = at; return 0; }
int fsetpos(FILE *f, const fpos_t *pos) { return fseeko(f, pos->__pos, SEEK_SET); }
int feof(FILE *f) { return !!(S(f)->pub._flags & EOFBIT); }
int ferror(FILE *f) { return !!(S(f)->pub._flags & ERRBIT); }
void clearerr(FILE *f) { flockfile(f); S(f)->pub._flags &= ~(EOFBIT | ERRBIT); funlockfile(f); }
int fileno(FILE *f) { if (S(f)->fd < 0) { errno = EBADF; return -1; } return S(f)->fd; }
int setvbuf(FILE *restrict f, char *restrict buf, int mode, size_t n) {
    Stream *s = S(f);
    if (mode != _IOFBF && mode != _IOLBF && mode != _IONBF) return -1;
    if (s->mode & HEAPBUF) free(s->buf);
    s->mode &= ~(HEAPBUF | UNBUF | LINEBUF);
    s->mode |= MODESET;
    s->rpos = s->rlen = s->wlen = 0;
    if (mode == _IONBF) { s->mode |= UNBUF; s->buf = NULL; s->size = 0; return 0; }
    if (mode == _IOLBF) s->mode |= LINEBUF;
    if (!buf || !n) {
        n = n ? n : BUFSIZ;
        if (!(buf = malloc(n))) { s->mode |= UNBUF; s->buf = NULL; return -1; }
        s->mode |= HEAPBUF;
    }
    s->buf = (unsigned char *)buf; s->size = n;
    return 0;
}
void setbuf(FILE *restrict f, char *restrict buf) { setvbuf(f, buf, buf ? _IOFBF : _IONBF, BUFSIZ); }

/* ---- opening and closing ---- */
static int parsemode(const char *m, int *oflags, int *mode) {
    int plus = !!strchr(m, '+');
    if (*m == 'r') *oflags = plus ? O_RDWR : O_RDONLY, *mode = plus ? RD | WR : RD;
    else if (*m == 'w') *oflags = (plus ? O_RDWR : O_WRONLY) | O_CREAT | O_TRUNC, *mode = plus ? RD | WR : WR;
    else if (*m == 'a') *oflags = (plus ? O_RDWR : O_WRONLY) | O_CREAT | O_APPEND, *mode = (plus ? RD | WR : WR) | APPEND;
    else { errno = EINVAL; return -1; }
    if (strchr(m, 'e')) *oflags |= O_CLOEXEC;
    if (strchr(m, 'x')) *oflags |= O_EXCL;
    return 0;
}
static Stream *newstream(int fd, int mode) {
    Stream *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->fd = fd; s->mode = mode;
    spin(&list_lock);
    s->next = open_list;
    if (open_list) open_list->prev = s;
    open_list = s;
    unspin(&list_lock);
    return s;
}
FILE *fdopen(int fd, const char *m) {
    int oflags, mode;
    if (parsemode(m, &oflags, &mode)) return NULL;
    int have = fcntl(fd, F_GETFL, 0L);
    if (have < 0) return NULL;
    if (((mode & RD) && (have & O_ACCMODE) == O_WRONLY) || ((mode & WR) && (have & O_ACCMODE) == O_RDONLY)) { errno = EINVAL; return NULL; }
    if (mode & APPEND) fcntl(fd, F_SETFL, (long)(have | O_APPEND));
    if (strchr(m, 'e')) fcntl(fd, F_SETFD, (long)FD_CLOEXEC);
    Stream *s = newstream(fd, mode);
    return s ? &s->pub : NULL;
}
FILE *fopen(const char *restrict path, const char *restrict m) {
    int oflags, mode;
    if (parsemode(m, &oflags, &mode)) return NULL;
    int fd = open(path, oflags, 0666);
    if (fd < 0) return NULL;
    Stream *s = newstream(fd, mode);
    if (!s) { close(fd); return NULL; }
    return &s->pub;
}
static int shut(Stream *s) {             /* flush and release the backing object */
    int r = 0;
    if (s->wlen) r = flushw(s); else if (!s->mem && (s->rlen > s->rpos || s->nback)) unread(s);
    if (s->grow) publish(s);             /* the buffer now belongs to the caller */
    else if (s->mem) { if (s->own) free(s->mem); }
    else if (s->fd >= 0 && close(s->fd)) r = -1;
    s->mem = NULL; s->grow = 0; s->fd = -1;
    return r;
}
int fclose(FILE *f) {
    Stream *s = S(f);
    flockfile(f);
    int r = shut(s);
    if (s->mode & HEAPBUF) free(s->buf);
    s->buf = NULL; s->mode &= STATIC_F; s->rpos = s->rlen = s->wlen = 0; s->nback = 0;
    funlockfile(f);
    if (!(s->mode & STATIC_F)) {
        spin(&list_lock);
        if (s->prev) s->prev->next = s->next; else open_list = s->next;
        if (s->next) s->next->prev = s->prev;
        unspin(&list_lock);
        free(s);
    }
    return r ? EOF : 0;
}
FILE *freopen(const char *restrict path, const char *restrict m, FILE *restrict f) {
    Stream *s = S(f);
    int oflags, mode;
    if (parsemode(m, &oflags, &mode)) { fclose(f); return NULL; }
    flockfile(f);
    if (s->wlen) flushw(s);
    int old = s->fd, fd = -1;
    if (path) {
        if (old >= 0) close(old);
        fd = open(path, oflags, 0666);
        if (fd >= 0 && old >= 0 && fd != old && dup2(fd, old) == old) close(fd), fd = old;
    } else if (old >= 0) {               /* change mode: only what the descriptor already allows */
        int have = fcntl(old, F_GETFL, 0L);
        if (have >= 0 && ((have & O_ACCMODE) == O_RDWR || (have & O_ACCMODE) == (oflags & O_ACCMODE))) {
            fcntl(old, F_SETFL, (long)(oflags & O_APPEND));
            if (oflags & O_TRUNC) ftruncate(old, 0);
            fd = old;
        } else errno = EBADF;
    }
    s->fd = fd; s->rpos = s->rlen = s->wlen = 0; s->nback = 0; s->orient = 0; s->pub._flags = 0;
    s->mode = mode | (s->mode & (STATIC_F | HEAPBUF | UNBUF | (s == &serr_ ? MODESET : 0)));
    funlockfile(f);
    if (fd < 0) { fclose(f); return NULL; }
    return f;
}
FILE *fmemopen(void *restrict buf, size_t n, const char *restrict m) {
    int oflags, mode;
    if (parsemode(m, &oflags, &mode)) return NULL;
    if (!n || (!buf && !strchr(m, '+'))) { errno = EINVAL; return NULL; }
    char *mem = buf ? buf : calloc(1, n);
    if (!mem) return NULL;
    Stream *s = newstream(-1, mode | MODESET | UNBUF);
    if (!s) { if (!buf) free(mem); return NULL; }
    s->mem = mem; s->mcap = n; s->own = !buf;
    if (*m == 'r') s->mlen = n;
    else if (*m == 'a') s->mlen = s->mpos = strnlen(mem, n);
    else mem[0] = 0;
    return &s->pub;
}
static FILE *memstream(char **outp, wchar_t **woutp, size_t *size) {
    if ((!outp && !woutp) || !size) { errno = EINVAL; return NULL; }
    Stream *s = newstream(-1, WR | MODESET | UNBUF);
    if (!s) return NULL;
    s->grow = 1; s->outp = outp; s->woutp = woutp; s->outsize = size;
    if (memgrow(s, 0)) { fclose(&s->pub); return NULL; }
    publish(s);
    return &s->pub;
}
FILE *open_memstream(char **p, size_t *n) { return memstream(p, NULL, n); }
FILE *open_wmemstream(wchar_t **p, size_t *n) { return memstream(NULL, p, n); }

FILE *popen(const char *cmd, const char *m) {
    int read_end = *m == 'r';
    if (!read_end && *m != 'w') { errno = EINVAL; return NULL; }
    int fd[2];
    if (pipe(fd)) return NULL;
    int ours = read_end ? fd[0] : fd[1], theirs = read_end ? fd[1] : fd[0], target = read_end ? 1 : 0;
    Stream *s = newstream(ours, read_end ? RD : WR);
    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init(&fa);
    for (Stream *o = open_list; o; o = o->next) if (o->pid > 0 && o->fd >= 0) posix_spawn_file_actions_addclose(&fa, o->fd);
    posix_spawn_file_actions_addclose(&fa, ours);
    if (theirs != target) { posix_spawn_file_actions_adddup2(&fa, theirs, target); posix_spawn_file_actions_addclose(&fa, theirs); }
    char *argv[] = {"sh", "-c", "--", (char *)cmd, NULL};
    int err = s ? posix_spawn(&s->pid, "/bin/sh", &fa, NULL, argv, environ) : ENOMEM;
    posix_spawn_file_actions_destroy(&fa);
    close(theirs);
    if (err) { if (s) fclose(&s->pub); else close(ours); errno = err; return NULL; }
    if (strchr(m, 'e')) fcntl(ours, F_SETFD, (long)FD_CLOEXEC);
    return &s->pub;
}
int pclose(FILE *f) {
    pid_t pid = S(f)->pid;
    fclose(f);
    if (pid <= 0) { errno = ECHILD; return -1; }
    int st;
    while (waitpid(pid, &st, 0) < 0) if (errno != EINTR) return -1;
    return st;
}

FILE *tmpfile(void) {
    char name[] = "/tmp/tmpfXXXXXX";
    int fd = mkstemp(name);
    if (fd < 0) return NULL;
    unlink(name);
    FILE *f = fdopen(fd, "w+");
    if (!f) close(fd);
    return f;
}
char *tempnam(const char *dir, const char *prefix) {      /* obsolescent: name can be taken before use */
    const char *env = getenv("TMPDIR");
    if (env && *env) dir = env; else if (!dir || access(dir, W_OK)) dir = "/tmp";
    char path[PATH_MAX];
    for (int i = 0; i < 100; i++) {
        unsigned r;
        if (syscall(SYS_getrandom, &r, sizeof r, 0) != sizeof r) return NULL;
        if (snprintf(path, sizeof path, "%s/%.5s%08x", dir, prefix ? prefix : "file", r) >= (int)sizeof path) { errno = ENAMETOOLONG; return NULL; }
        if (access(path, F_OK) && errno == ENOENT) return strdup(path);
    }
    errno = EEXIST;
    return NULL;
}
char *tmpnam(char *out) {
    static char buf[L_tmpnam];
    char *p = tempnam("/tmp", "t");
    if (!p || strlen(p) >= L_tmpnam) { free(p); return NULL; }
    strcpy(out ? out : buf, p);
    free(p);
    return out ? out : buf;
}
int remove(const char *p) { return unlink(p) && (errno != EISDIR || rmdir(p)) ? -1 : 0; }
void perror(const char *s) {
    int e = errno;
    fprintf(stderr, "%s%s%s\n", s && *s ? s : "", s && *s ? ": " : "", strerror(e));
}

/* ---- wide streams (UTF-8) ---- */
int fwide(FILE *f, int mode) {
    Stream *s = S(f);
    flockfile(f);
    if (!s->orient && mode) s->orient = mode > 0 ? 1 : -1;
    int r = s->orient;
    funlockfile(f);
    return r;
}
static wint_t getwide(FILE *f) {
    mbstate_t st = {0};
    for (int n = 0;; n++) {
        int c = getbyte(S(f));
        if (c == EOF) { if (n) { errno = EILSEQ; seterr(S(f)); } return WEOF; }
        char b = (char)c; wchar_t wc;
        size_t r = mbrtowc(&wc, &b, 1, &st);
        if (r == (size_t)-1) { seterr(S(f)); return WEOF; }
        if (r != (size_t)-2) return (wint_t)wc;
    }
}
wint_t fgetwc(FILE *f) { fwide(f, 1); LOCKED(f, wint_t, getwide(f)); }
wint_t getwc(FILE *f) { return fgetwc(f); }
wint_t getwchar(void) { return fgetwc(stdin); }
wint_t ungetwc(wint_t wc, FILE *f) {
    if (wc == WEOF) return WEOF;
    char b[4];
    size_t n = wcrtomb(b, (wchar_t)wc, NULL);
    if (n == (size_t)-1) return WEOF;
    flockfile(f);
    Stream *s = S(f);
    int ok = s->nback + (int)n <= (int)sizeof s->back;
    while (ok && n) pushback(s, (unsigned char)b[--n]);
    funlockfile(f);
    return ok ? wc : WEOF;
}
wint_t fputwc(wchar_t wc, FILE *f) {
    char b[4];
    fwide(f, 1);
    size_t n = wcrtomb(b, wc, NULL);
    if (n == (size_t)-1) { seterr(S(f)); return WEOF; }
    LOCKED(f, wint_t, putbytes(S(f), (unsigned char *)b, n) == n ? (wint_t)wc : WEOF);
}
wint_t putwc(wchar_t wc, FILE *f) { return fputwc(wc, f); }
wint_t putwchar(wchar_t wc) { return fputwc(wc, stdout); }
wchar_t *fgetws(wchar_t *restrict out, int n, FILE *restrict f) {
    if (n <= 0) return NULL;
    fwide(f, 1);
    flockfile(f);
    int i = 0; wint_t c = 0;
    while (i < n - 1 && (c = getwide(f)) != WEOF) { out[i++] = (wchar_t)c; if (c == '\n') break; }
    int bad = (c == WEOF && !i) || (S(f)->pub._flags & ERRBIT);
    funlockfile(f);
    if (bad && n > 1) return NULL;
    out[i] = 0;
    return out;
}
int fputws(const wchar_t *restrict s, FILE *restrict f) {
    flockfile(f);
    int r = 0;
    for (; *s && !r; s++) if (fputwc(*s, f) == WEOF) r = -1;
    funlockfile(f);
    return r;
}

/* flush at normal termination, whether through exit below or a return from main */
static void (*handlers[64])(void);
static int nhandlers;
int atexit(void (*fn)(void)) {
    spin(&list_lock);
    int r = nhandlers < 64 ? (handlers[nhandlers++] = fn, 0) : -1;
    unspin(&list_lock);
    return r;
}
__attribute__((destructor)) static void finalize(void) {
    while (nhandlers) handlers[--nhandlers]();
    fflush(NULL);
}
void _Exit(int status) { _exit(status); }
void exit(int status) { finalize(); _exit(status); }
