/* pidfd_open et pidfd_send_signal : un descripteur qui designe un processus, lisible quand il a fini */
#include "linux.h"

/* le processus vise ; le tic de creation ecarte un numero repris par un autre */
static struct proc *vise(struct gnufd *g)
{
    for (int i = 0; i < NPROC; i++)
        if (procs[i].etat != LIBRE && procs[i].pid == g->u.pf.pid && procs[i].debut == g->u.pf.debut) return &procs[i];
    return NULL;
}

int pidfd_fini(struct gnufd *g)
{
    struct proc *p = vise(g);
    return !p || p->etat == ZOMBIE;
}

long sys_pidfd_open(int pid, int drapeaux)
{
    if (drapeaux & ~O_NONBLOCK) return -EINVAL;
    struct proc *p = NULL;
    for (int i = 0; i < NPROC; i++) if (procs[i].etat != LIBRE && procs[i].pid == pid) p = &procs[i];
    if (pid <= 0 || !p) return -ESRCH;
    struct gnufd *g;
    long fd = gl_nouveau(GL_PIDFD, drapeaux | O_CLOEXEC, &g);
    if (fd < 0) return fd;
    g->u.pf.pid = pid;
    g->u.pf.debut = p->debut;
    return fd;
}

/* comme kill (memes droits), mais sans risque d'atteindre un processus qui a repris le numero */
long sys_pidfd_send_signal(int fd, int sig)
{
    struct gnufd *g = gl_de(fd, GL_PIDFD);
    if (!g) return -EBADF;
    if (!vise(g)) return -ESRCH;
    return sys_kill(g->u.pf.pid, sig);
}
