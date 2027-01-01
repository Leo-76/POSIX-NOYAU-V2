/* commun aux fichiers de sys/kern (appels Linux) */
#ifndef LINUX_H
#define LINUX_H
#include "k.h"
#include "gnu_linux.h"

#define NGNUFD 32       /* descripteurs eventfd, timerfd, signalfd, inotify et epoll ouverts */
#define NSURV 16        /* surveillances par inotify */
#define NEVT 32         /* evenements inotify en attente */
#define NSUIVI 32       /* descripteurs suivis par un epoll */

enum { GL_LIBRE, GL_EVENTFD, GL_TIMERFD, GL_SIGNALFD, GL_INOTIFY, GL_EPOLL, GL_PIDFD };
struct gnufd {
    int genre;
    union {
        struct { u64 compte; int semaphore; } ev;
        struct { int horloge; u64 fin, periode; } tm;      /* en tics ; fin nulle : desarme */
        u64 masque;                                         /* signalfd */
        struct { int pid; u64 debut; } pf;                  /* pidfd */
        struct {
            struct { struct inode *ip; u32 ino, masque; } surv[NSURV];     /* wd = place + 1 */
            struct { int wd; u32 masque; char nom[NAME_MAX + 1]; } evt[NEVT];
            u32 tete, nombre;
        } in;
        struct { struct { struct file *f; int fd, eteint; struct epoll_event e; } s[NSUIVI]; } ep;
    } u;
};
extern struct gnufd gnufds[NGNUFD];

/* nouveau descripteur de ce genre : rend fd ou une erreur ; *g le recoit */
long gl_nouveau(int genre, int drapeaux, struct gnufd **g);
struct gnufd *gl_de(int fd, int genre);
/* dort jusqu'au tic suivant ; non nul si un signal interrompt */
int gl_patiente(void);

long sys_eventfd(u64, int), sys_timerfd_create(int, int), sys_timerfd_settime(int, int, u64, u64),
     sys_timerfd_gettime(int, u64), sys_signalfd(int, u64, int), sys_inotify_init(int),
     sys_inotify_add_watch(int, u64, u32), sys_inotify_rm_watch(int, int);
long sys_epoll_create(int), sys_epoll_ctl(int, int, int, u64), sys_epoll_wait(int, u64, int, int);
void epoll_oublie(struct file *);
long sys_memfd_create(u64, int), sys_mincore(u64, u64, u64), sys_mremap(u64, u64, u64, int), sys_madvise(u64, u64, int);
long sys_flock(int, int), sys_copy_file_range(int, u64, int, u64, u64);
void flock_oublie(struct file *);
long sys_prctl(int, u64), sys_sendmmsg(struct cadre *), sys_recvmmsg(struct cadre *), sys_sysinfo(u64);
long xattr_appel(struct cadre *);
int pidfd_fini(struct gnufd *);
long sys_pidfd_open(int, int), sys_pidfd_send_signal(int, int), sys_splice(int, int, u64);
long sys_getaffinity(u64), sys_setaffinity(u64), sys_getcpu(u64), sys_kill(int, int);
#endif
