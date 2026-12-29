/* commun aux fichiers de linux/ */
#ifndef LINUX_H
#define LINUX_H
#include "../kern/compat.h"

#define NGNUFD 16       /* eventfd, timerfd, signalfd, inotify et epoll ouverts */
#define NSURV 8         /* surveillances par inotify */
#define NEVT 16         /* evenements inotify en attente */
#define NSUIVI 16       /* descripteurs suivis par un epoll */

enum { GL_LIBRE, GL_EVENTFD, GL_TIMERFD, GL_SIGNALFD, GL_INOTIFY, GL_EPOLL };
struct gnufd {
    int genre;
    struct vnode v;                                             /* ce que designe le descripteur */
    union {
        struct { uint64_t compte; int semaphore; } ev;
        struct { int horloge; uint64_t fin, periode; } tm;      /* en tics ; fin nulle : desarme */
        unsigned masque;                                        /* signalfd */
        struct {
            struct vnode *surv[NSURV];                          /* wd = place + 1 */
            unsigned masque[NSURV];
            struct inotify_evt evt[NEVT];
            unsigned tete, nombre;
        } in;
        struct { struct { struct fichier *f; int fd, eteint; struct epoll_event e; } s[NSUIVI]; } ep;
    } u;
};
extern struct gnufd gnufds[NGNUFD];

/* nouveau descripteur de ce genre : rend fd ou une erreur ; *g le recoit */
long gl_nouveau(int genre, int drapeaux, struct gnufd **g);
struct gnufd *gl_de(int fd, int genre);

long linux_appel(struct cadre_trap *c);
void linux_horloge(void);
void linux_oubli(struct fichier *f);
void linux_cree(const char *chemin);
void linux_supprime(const char *chemin, struct vnode *v);
void inotify_note(struct vnode *v, unsigned masque, const char *nom);

long sys_eventfd(uint64_t, int), sys_timerfd_create(int, int), sys_timerfd_settime(int, int, uint64_t, uint64_t),
     sys_timerfd_gettime(int, uint64_t), sys_signalfd(int, unsigned, int), sys_masque(unsigned),
     sys_inotify_init(int), sys_inotify_add_watch(int, uint64_t, unsigned), sys_inotify_rm_watch(int, int);
long sys_epoll_create(int), sys_epoll_ctl(int, int, int, uint64_t), sys_epoll_wait(int, uint64_t, int, int);
void epoll_oublie(struct fichier *);
long sys_memfd_create(uint64_t, int), sys_mmap(uint64_t, int), sys_munmap(uint64_t, uint64_t),
     sys_mincore(uint64_t, uint64_t, uint64_t), sys_mremap(uint64_t, uint64_t, uint64_t, int),
     sys_madvise(uint64_t, uint64_t, int);
void memfd_oublie(struct vnode *);
long sys_flock(int, int), sys_copy_file_range(int, uint64_t, int, uint64_t, uint64_t);
void flock_oublie(struct fichier *);
long sys_prctl(int, uint64_t), sys_sendmmsg(int, uint64_t, unsigned, int), sys_recvmmsg(int, uint64_t, unsigned, int),
     sys_sysinfo(uint64_t);
long xattr_appel(struct cadre_trap *);
void xattr_oublie(const struct vnode *);
#endif
