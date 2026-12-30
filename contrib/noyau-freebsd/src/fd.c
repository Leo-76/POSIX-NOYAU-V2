#include <stdlib.h>
#include "fd.h"
static int lowest(const struct fdtab *t) {
    for (int i = 0; i < FD_MAX; i++) if (!t->f[i]) return i;
    return -1;
}
static struct file *get(const struct fdtab *t, int fd) { return fd >= 0 && fd < FD_MAX ? t->f[fd] : NULL; }
int fd_pipe(struct fdtab *t, int fd[2]) {
    struct pipe_ *p = calloc(1, sizeof *p);
    struct file *r = calloc(1, sizeof *r), *w = calloc(1, sizeof *w);
    int a = lowest(t), b = -1;
    if (a >= 0 && r) { t->f[a] = r; b = lowest(t); }
    if (!p || !r || !w || a < 0 || b < 0) {
        if (a >= 0) t->f[a] = NULL;
        free(p); free(r); free(w);
        return -1;
    }
    *r = (struct file){1, 0, p};
    *w = (struct file){1, 1, p};
    p->readers = p->writers = 1;
    t->f[b] = w;
    fd[0] = a; fd[1] = b;
    return 0;
}
int fd_dup(struct fdtab *t, int fd) {
    struct file *f = get(t, fd);
    int n = lowest(t);
    if (!f || n < 0) return -1;
    f->ref++;
    t->f[n] = f;
    return n;
}
int fd_close(struct fdtab *t, int fd) {
    struct file *f = get(t, fd);
    if (!f) return -1;
    t->f[fd] = NULL;
    if (--f->ref) return 0;
    if (f->writing) f->p->writers--; else f->p->readers--;
    if (!f->p->writers && !f->p->readers) free(f->p);
    free(f);
    return 0;
}
long fd_read(struct fdtab *t, int fd, void *b, size_t n) {
    struct file *f = get(t, fd);
    if (!f || f->writing) return -1;
    struct pipe_ *p = f->p;
    if (!p->len) return p->writers ? -2 : 0;
    size_t i;
    for (i = 0; i < n && p->len; i++, p->len--, p->head = (p->head + 1) % PIPE_SZ)
        ((unsigned char *)b)[i] = p->buf[p->head];
    return (long)i;
}
long fd_write(struct fdtab *t, int fd, const void *b, size_t n) {
    struct file *f = get(t, fd);
    if (!f || !f->writing) return -1;
    struct pipe_ *p = f->p;
    if (!p->readers) return -3;
    if (n && p->len == PIPE_SZ) return -2;
    size_t i;
    for (i = 0; i < n && p->len < PIPE_SZ; i++, p->len++)
        p->buf[(p->head + p->len) % PIPE_SZ] = ((const unsigned char *)b)[i];
    return (long)i;
}
