/* tubes : pipe, pipe2, lecture et ecriture */
#include "k.h"

long pipe_lit(struct file *f, u64 ubuf, u64 n)
{
    struct pipe *p = f->pipe;
    while (p->lu == p->ecrit) {
        if (!p->ecrivains || !n) return 0;
        if (f->flags & O_NONBLOCK) return -EAGAIN;
        if (dormir(p)) return -ERESTART;
    }
    u64 i = 0;
    for (; i < n && p->lu != p->ecrit; i++) ((char *)ubuf)[i] = p->buf[p->lu++ % PIPE_BUF];
    reveiller(p);
    return (long)i;
}

long pipe_ecrit(struct file *f, u64 ubuf, u64 n)
{
    struct pipe *p = f->pipe;
    u64 i = 0;
    while (i < n) {
        if (!p->lecteurs) { signal_envoie(cur, SIGPIPE); return -EPIPE; }
        u32 place = PIPE_BUF - (p->ecrit - p->lu);
        /* une ecriture d'au plus PIPE_BUF octets est atomique */
        if (!place || (n <= PIPE_BUF && place < n)) {
            if (f->flags & O_NONBLOCK) return i ? (long)i : -EAGAIN;
            if (dormir(p)) return i ? (long)i : -ERESTART;
            continue;
        }
        while (i < n && p->ecrit - p->lu < PIPE_BUF) p->buf[p->ecrit++ % PIPE_BUF] = ((char *)ubuf)[i++];
        reveiller(p);
    }
    return (long)i;
}

long sys_pipe(u64 ufd)
{
    if (!user_ok(ufd, 8, 1)) return -EFAULT;
    int a = fd_libre(0), b = a < 0 ? a : fd_libre(a + 1);
    if (b < 0) return b;
    struct pipe *p = pipe_alloue();
    struct file *l = file_alloue(), *e = l ? file_alloue() : NULL;
    if (!p || !e) { if (p) pipe_libere(p); if (l) l->refs = 0; return -ENFILE; }
    l->pipe = e->pipe = p; l->flags = O_RDONLY; e->flags = O_WRONLY;
    p->lecteurs = p->ecrivains = 1;
    cur->fd[a] = l; cur->fd[b] = e; cur->cloexec &= ~((1u << a) | (1u << b));
    ((i32 *)ufd)[0] = a; ((i32 *)ufd)[1] = b;
    return 0;
}

long pipe_appel(struct cadre *c)
{
    u64 a = c->rdi, b = c->rsi;
    long r;
    switch (c->rax) {
    case SYS_pipe: return sys_pipe(a);
    case SYS_pipe2: {
        int fds[2];
        if (b & ~(u64)(O_CLOEXEC | O_NONBLOCK)) return -EINVAL;
        if ((r = sys_pipe(a))) return r;
        if (copyin(fds, a, sizeof fds)) return -EFAULT;
        for (int i = 0; i < 2; i++) {
            if (b & O_CLOEXEC) cur->cloexec |= 1u << fds[i];
            if (b & O_NONBLOCK) fd_get(fds[i])->flags |= O_NONBLOCK;
        }
        return 0;
    }
    }
    return -ENOSYS;
}
