/* aiguillage des appels de osfmk/linux/ (arguments : rdi rsi rdx r10 r8), et les avis du noyau */
#include "linux.h"

long linux_appel(struct cadre_trap *c)
{
    uint64_t a = c->rdi, b = c->rsi, d = c->rdx;
    switch (c->rax) {
    case SYS_eventfd: return sys_eventfd(a, (int)b);
    case SYS_timerfd_create: return sys_timerfd_create((int)a, (int)b);
    case SYS_timerfd_settime: return sys_timerfd_settime((int)a, (int)b, d, c->r10);
    case SYS_timerfd_gettime: return sys_timerfd_gettime((int)a, b);
    case SYS_signalfd: return sys_signalfd((int)a, (unsigned)b, (int)d);
    case SYS_masque: return sys_masque((unsigned)a);
    case SYS_inotify_init: return sys_inotify_init((int)a);
    case SYS_inotify_add_watch: return sys_inotify_add_watch((int)a, b, (unsigned)d);
    case SYS_inotify_rm_watch: return sys_inotify_rm_watch((int)a, (int)b);
    case SYS_epoll_create: return sys_epoll_create((int)a);
    case SYS_epoll_ctl: return sys_epoll_ctl((int)a, (int)b, (int)d, c->r10);
    case SYS_epoll_wait: return sys_epoll_wait((int)a, b, (int)d, (int)c->r10);
    case SYS_memfd_create: return sys_memfd_create(a, (int)b);
    case SYS_mmap: return sys_mmap(a, (int)b);
    case SYS_munmap: return sys_munmap(a, b);
    case SYS_mincore: return sys_mincore(a, b, d);
    case SYS_mremap: return sys_mremap(a, b, d, (int)c->r10);
    case SYS_madvise: return sys_madvise(a, b, (int)d);
    case SYS_flock: return sys_flock((int)a, (int)b);
    case SYS_copy_file_range: return sys_copy_file_range((int)a, b, (int)d, c->r10, c->r8);
    case SYS_prctl: return sys_prctl((int)a, b);
    case SYS_sendmmsg: return sys_sendmmsg((int)a, b, (unsigned)d, (int)c->r10);
    case SYS_recvmmsg: return sys_recvmmsg((int)a, b, (unsigned)d, (int)c->r10);
    case SYS_sysinfo: return sys_sysinfo(a);
    case SYS_getrandom: return sys_getrandom(a, b);
    case SYS_setxattr: case SYS_getxattr: case SYS_listxattr: case SYS_removexattr: return xattr_appel(c);
    }
    return -ENOSYS;
}

void linux_oubli(struct fichier *f)
{
    epoll_oublie(f);
    flock_oublie(f);
    memfd_oublie(f->v);
}

/* parent et dernier nom d'un chemin normalise */
static struct vnode *parent_de(const char *chemin, const char **nom)
{
    char t[96];
    const char *s = strrchr(chemin, '/');
    if (!s || (size_t)(s - chemin) >= sizeof t) return NULL;
    memcpy(t, chemin, (size_t)(s - chemin)); t[s - chemin] = 0;
    *nom = s + 1;
    return fs_vnode(t[0] ? t : "/");
}
void linux_cree(const char *chemin)
{
    const char *nom;
    struct vnode *r = parent_de(chemin, &nom);
    if (r) inotify_note(r, IN_CREATE, nom);
}
void linux_supprime(const char *chemin, struct vnode *v)
{
    const char *nom;
    struct vnode *r = parent_de(chemin, &nom);
    xattr_oublie(v);
    inotify_note(v, IN_DELETE_SELF, "");
    if (r) inotify_note(r, IN_DELETE, nom);
}
