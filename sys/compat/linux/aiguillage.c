/* aiguillage des appels de sys/kern (appels Linux) (arguments : rdi rsi rdx r10 r8) */
#include "linux.h"

long linux_appel(struct cadre *c)
{
    u64 a = c->rdi, b = c->rsi, d = c->rdx;
    switch (c->rax) {
    case SYS_eventfd: return sys_eventfd(a, (int)b);
    case SYS_timerfd_create: return sys_timerfd_create((int)a, (int)b);
    case SYS_timerfd_settime: return sys_timerfd_settime((int)a, (int)b, d, c->r10);
    case SYS_timerfd_gettime: return sys_timerfd_gettime((int)a, b);
    case SYS_signalfd: return sys_signalfd((int)a, b, (int)d);
    case SYS_inotify_init: return sys_inotify_init((int)a);
    case SYS_inotify_add_watch: return sys_inotify_add_watch((int)a, b, (u32)d);
    case SYS_inotify_rm_watch: return sys_inotify_rm_watch((int)a, (int)b);
    case SYS_epoll_create: return sys_epoll_create((int)a);
    case SYS_epoll_ctl: return sys_epoll_ctl((int)a, (int)b, (int)d, c->r10);
    case SYS_epoll_wait: return sys_epoll_wait((int)a, b, (int)d, (int)c->r10);
    case SYS_memfd_create: return sys_memfd_create(a, (int)b);
    case SYS_mincore: return sys_mincore(a, b, d);
    case SYS_mremap: return sys_mremap(a, b, d, (int)c->r10);
    case SYS_madvise: return sys_madvise(a, b, (int)d);
    case SYS_flock: return sys_flock((int)a, (int)b);
    case SYS_copy_file_range: return sys_copy_file_range((int)a, b, (int)d, c->r10, c->r8);
    case SYS_prctl: return sys_prctl((int)a, b);
    case SYS_sendmmsg: return sys_sendmmsg(c);
    case SYS_recvmmsg: return sys_recvmmsg(c);
    case SYS_sysinfo: return sys_sysinfo(a);
    case SYS_pidfd_open: return sys_pidfd_open((int)a, (int)b);
    case SYS_pidfd_send_signal: return sys_pidfd_send_signal((int)a, (int)b);
    case SYS_splice: return sys_splice((int)a, (int)b, d);
    case SYS_getaffinity: return sys_getaffinity(a);
    case SYS_setaffinity: return sys_setaffinity(a);
    case SYS_getcpu: return sys_getcpu(a);
    case SYS_setxattr: case SYS_getxattr: case SYS_listxattr: case SYS_removexattr: return xattr_appel(c);
    }
    return -ENOSYS;
}
