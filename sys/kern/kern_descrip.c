/* close_range et closefrom, a la maniere de BSD : agir sur une plage de descripteurs */
#include "k.h"
#include "sys/unistd.h"

long sys_close_range(u64 bas, u64 haut, int drapeaux)
{
    if ((drapeaux & ~CLOSE_RANGE_CLOEXEC) || bas > haut) return -EINVAL;
    for (u64 i = bas; i < OPEN_MAX && i <= haut; i++) {
        if (!cur->fd[i]) continue;
        if (drapeaux & CLOSE_RANGE_CLOEXEC) cur->cloexec |= 1u << i;
        else sys_close((int)i);
    }
    return 0;
}

long sys_close(int fd)
{
    struct file *f = fd_get(fd);
    if (!f) return -EBADF;
    cur->fd[fd] = NULL; cur->cloexec &= ~(1u << fd);
    knote_fdclose(fd);
    file_ferme(f);
    return 0;
}
static long dup_depuis(int fd, int min)
{
    struct file *f = fd_get(fd);
    if (!f) return -EBADF;
    if (min < 0 || min >= (int)cur->lim[4].cur) return -EINVAL;
    int n = fd_libre(min);
    if (n >= 0) { cur->fd[n] = f; f->refs++; cur->cloexec &= ~(1u << n); }
    return n;
}
long sys_dup(int fd) { return dup_depuis(fd, 0); }
long sys_dup2(int a, int b)
{
    struct file *f = fd_get(a);
    if (!f || b < 0 || (u64)b >= cur->lim[4].cur) return -EBADF;
    if (a == b) return b;
    if (cur->fd[b]) sys_close(b);
    cur->fd[b] = f; f->refs++; cur->cloexec &= ~(1u << b);
    return b;
}
long sys_fcntl(int fd, int cmd, long arg)
{
    struct file *f = fd_get(fd);
    if (!f) return -EBADF;
    switch (cmd) {
    case F_GETLK: case F_SETLK: case F_SETLKW: return verrou_fcntl(f, cmd, (u64)arg);
    case F_DUPFD: return dup_depuis(fd, (int)arg);
    case F_GETFD: return (cur->cloexec >> fd) & 1;
    case F_SETFD: if (arg & FD_CLOEXEC) cur->cloexec |= 1u << fd; else cur->cloexec &= ~(1u << fd); return 0;
    case F_GETFL: return f->flags & (O_ACCMODE | O_APPEND | O_NONBLOCK);
    case F_SETFL: f->flags = (f->flags & ~(O_APPEND | O_NONBLOCK)) | (arg & (O_APPEND | O_NONBLOCK)); return 0;
    }
    return -EINVAL;
}

long descrip_appel(struct cadre *c)
{
    u64 a = c->rdi, b = c->rsi, d = c->rdx;
    long r;
    switch (c->rax) {
    case SYS_close: return sys_close((int)a);
    case SYS_dup: return sys_dup((int)a);
    case SYS_dup2: return sys_dup2((int)a, (int)b);
    case SYS_dup3:
        if ((d & ~(u64)O_CLOEXEC) || a == b) return -EINVAL;
        if ((r = sys_dup2((int)a, (int)b)) >= 0 && (d & O_CLOEXEC)) cur->cloexec |= 1u << r;
        return r;
    case SYS_fcntl: return sys_fcntl((int)a, (int)b, (long)d);
    case SYS_close_range: return sys_close_range(a, b, (int)d);
    }
    return -ENOSYS;
}
