/* Interface des appels « a la maniere de Linux » (osfmk/linux) et « a la maniere de XNU » (osfmk, bsd), partagee
 * entre le noyau et les programmes. Numeros et structures sont ceux de ce noyau : rien n'est
 * compatible binaire avec Linux ni avec XNU. */
#ifndef COMPAT_H
#define COMPAT_H
#include <stdint.h>

/* erreurs rendues en negatif par ces appels (les autres appels du noyau rendent -1) */
#define EPERM 1
#define ENOENT 2
#define EBADF 9
#define EAGAIN 11
#define ENOMEM 12
#define EFAULT 14
#define EEXIST 17
#define ENFILE 23
#define ENOSPC 28
#ifndef EINVAL
#define EINVAL 22
#endif
#ifndef ERANGE
#define ERANGE 34
#endif
#define ENOSYS 38
#define ENODATA 61
#define ENOTSUP 95

/* ---------- osfmk/linux : arguments dans rdi, rsi, rdx, r10, r8 ---------- */
enum {
    SYS_LINUX = 100,
    SYS_eventfd = SYS_LINUX, SYS_timerfd_create, SYS_timerfd_settime, SYS_timerfd_gettime, SYS_signalfd, SYS_masque,
    SYS_inotify_init, SYS_inotify_add_watch, SYS_inotify_rm_watch, SYS_epoll_create, SYS_epoll_ctl, SYS_epoll_wait,
    SYS_memfd_create, SYS_mmap, SYS_munmap, SYS_mincore, SYS_mremap, SYS_madvise, SYS_flock, SYS_copy_file_range,
    SYS_prctl, SYS_sendmmsg, SYS_recvmmsg, SYS_sysinfo,
    SYS_setxattr, SYS_getxattr, SYS_listxattr, SYS_removexattr, SYS_getrandom,
    SYS_XNU = 200,
    SYS_host_info = SYS_XNU, SYS_mach_clock, SYS_semaphore, SYS_mach_task, SYS_mach_port, SYS_mach_msg,
    SYS_mach_objet, SYS_mib, SYS_kqueue, SYS_kevent,
};
enum { EFD_SEMAPHORE = 1, GL_NONBLOCK = 2 };                 /* eventfd, timerfd, signalfd, inotify */
enum { HORLOGE_REELLE, HORLOGE_MONOTONE, TFD_ABSTIME = 1 };
struct minuteur { long valeur, periode; };                   /* en tics de 10 ms */
struct signal_lu { int signo; };
enum { IN_MODIFY = 0x2, IN_CREATE = 0x100, IN_DELETE = 0x200, IN_DELETE_SELF = 0x400,
       IN_Q_OVERFLOW = 0x4000, IN_IGNORED = 0x8000 };
#define IN_ALL_EVENTS (IN_MODIFY | IN_CREATE | IN_DELETE | IN_DELETE_SELF)
struct inotify_evt { int wd; unsigned masque; char nom[28]; };   /* taille fixe */
enum { EPOLLIN = 1, EPOLLOUT = 4, EPOLLHUP = 16, EPOLLONESHOT = 1 << 30 };
enum { EPOLL_CTL_ADD = 1, EPOLL_CTL_DEL, EPOLL_CTL_MOD };
struct epoll_event { unsigned events; unsigned long data; };
enum { PROT_READ = 1, PROT_WRITE = 2 };
enum { MREMAP_MAYMOVE = 1 };
enum { MADV_NORMAL = 0, MADV_DONTNEED = 4 };
enum { LOCK_SH = 1, LOCK_EX = 2, LOCK_NB = 4, LOCK_UN = 8 };
enum { PR_SET_PDEATHSIG = 1, PR_GET_PDEATHSIG = 2, PR_SET_NAME = 15, PR_GET_NAME = 16 };
struct msg_multi { void *base; unsigned long taille, fait; };
enum { MSG_DONTWAIT = 0x40, MSG_WAITFORONE = 0x10000 };
struct sysinfo { long uptime; unsigned long loads[3], totalram, freeram, procs; };     /* loads : x65536 */
enum { XATTR_CREATE = 1, XATTR_REPLACE = 2 };
#define XATTR_NAME_MAX 63
#define XATTR_SIZE_MAX 256

/* ---------- Mach et XNU ---------- */
typedef unsigned mach_port_t, semaphore_t;
enum { KERN_SUCCESS = 0, KERN_INVALID_ADDRESS = 1, KERN_NO_SPACE = 3, KERN_FAILURE = 5, KERN_INVALID_ARGUMENT = 4,
       KERN_NAME_EXISTS = 13, KERN_INVALID_NAME = 15, KERN_INVALID_RIGHT = 17, KERN_ABORTED = 14,
       KERN_TERMINATED = 37, KERN_OPERATION_TIMED_OUT = 49 };
#define NSEC_PER_SEC 1000000000ul
enum { HOST_BASIC_INFO = 1, HOST_VM_INFO, HOST_LOAD_INFO };
#define LOAD_SCALE 1000
struct host_basic_info { int max_cpus, avail_cpus; unsigned long memory_size; };
struct vm_statistics { unsigned long free_count, active_count, faults, pageins, pageouts, fork_copies; };
struct host_load_info { int avenrun[3]; };                   /* 1, 5 et 15 minutes, x LOAD_SCALE */
enum { SYSTEM_CLOCK = 0, CALENDAR_CLOCK = 1 };
enum { MACH_CLOCK_LIT, MACH_CLOCK_ATTEND };
#define SEMAPHORE_MAX 32
#define SEMA_SANS_DELAI (~0ul)
enum { SEMA_CREE, SEMA_DETRUIT, SEMA_SIGNALE, SEMA_SIGNALE_TOUS, SEMA_ATTEND };
struct semaphore_appel { int op; semaphore_t nom, autre; int valeur; unsigned long delai; semaphore_t *rendu; };
#define MACH_TASK_SOI 1u
#define MACH_TASK_PID 0x80000000u
enum { TACHE_INFO, TACHE_REGION };
struct task_basic_info { unsigned long virtual_size, resident_size, tics; int thread_count, suspend_count; };
enum { VM_GENRE_PROGRAMME, VM_GENRE_TAS, VM_GENRE_PROJECTION, VM_GENRE_PILE };
enum { VM_PROT_READ = 1, VM_PROT_WRITE = 2, VM_PROT_EXECUTE = 4 };
struct region_info { unsigned long adresse, taille, pages_presentes; int protection, genre; };
#define MACH_PORT_QLIMIT 8
#define MACH_MSG_SIZE_MAX 4096
#define BOOTSTRAP_NAME_MAX 48
enum { MACH_OP_ALLOUE, MACH_OP_DETRUIT, MACH_OP_INSCRIT, MACH_OP_CHERCHE };
typedef struct {
    unsigned msgh_bits, msgh_size;
    mach_port_t msgh_remote_port, msgh_local_port;
    unsigned msgh_voucher_port;                              /* a la reception : numero de l'envoyeur */
    int msgh_id;
} mach_msg_header_t;
enum { MACH_SEND_MSG = 1, MACH_RCV_MSG = 2, MACH_SEND_TIMEOUT = 0x10, MACH_RCV_TIMEOUT = 0x100 };
struct mach_msg_appel { mach_msg_header_t *msg; unsigned option, send_size, rcv_size, rcv_name, timeout; };  /* timeout en ms */
enum { MACH_MSG_SUCCESS = 0,
       MACH_SEND_INVALID_DATA = 0x10000002, MACH_SEND_INVALID_DEST = 0x10000003, MACH_SEND_TIMED_OUT = 0x10000004,
       MACH_SEND_MSG_TOO_SMALL = 0x10000008, MACH_SEND_NO_BUFFER = 0x1000000d, MACH_SEND_TOO_LARGE = 0x1000000e,
       MACH_RCV_INVALID_NAME = 0x10004002, MACH_RCV_TIMED_OUT = 0x10004003, MACH_RCV_TOO_LARGE = 0x10004004,
       MACH_RCV_INVALID_DATA = 0x10004008, MACH_RCV_PORT_DIED = 0x10004009 };
enum { OBJET_PORT, OBJET_SEMAPHORE };
struct mach_objet { int genre, pid; unsigned nom; int valeur, attentes; char inscrit[BOOTSTRAP_NAME_MAX]; };
struct sysctl_val { char nom[48], val[64]; };
enum { EVFILT_READ = -1, EVFILT_WRITE = -2 };
enum { EV_ADD = 1, EV_DELETE = 2, EV_EOF = 0x8000 };
struct kevent { unsigned long ident; int filter; unsigned flags; unsigned long udata; };
#endif
