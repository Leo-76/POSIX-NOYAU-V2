/* execve et fexecve ; le chargement de l'executable est dans sys/kern/exec */
#include "k.h"
#include "../../kern/exec/exec.h"
#include "../vfs/vfs.h"

long sys_execve(const char *chemin, u64 argv, u64 envp)
{
    exec_args.n = exec_args.argc = exec_args.envc = 0;
    int r = exec_ajoute_user(argv, &exec_args.argc);
    if (!r) r = exec_ajoute_user(envp, &exec_args.envc);
    return r ? r : exec_execute(chemin, NULL);
}

long sys_fexecve(int fd, u64 argv, u64 envp)
{
    struct file *f = fd_get(fd);
    if (!f) return -EBADF;
    if (!f->ip) return -EACCES;
    exec_args.n = exec_args.argc = exec_args.envc = 0;
    int r = exec_ajoute_user(argv, &exec_args.argc);
    if (!r) r = exec_ajoute_user(envp, &exec_args.envc);
    if (r) return r;
    struct inode *ip = iget(f->ip);         /* le descripteur peut etre ferme par exec (FD_CLOEXEC) */
    r = (int)exec_execute("fexecve", ip);
    iput(ip);
    return r;
}

long exec_appel(struct cadre *c)
{
    u64 a = c->rdi, b = c->rsi, d = c->rdx;
    long r;
    switch (c->rax) {
    case SYS_execve: { CHEMIN(p, a); return sys_execve(p, b, d); }
    case SYS_execveat: {
        char vide;
        if (c->r8 != AT_EMPTY_PATH) return -ENOSYS;
        if (copyin(&vide, b, 1)) return -EFAULT;
        return vide ? -EINVAL : sys_fexecve((int)a, d, c->r10);
    }
    }
    return -ENOSYS;
}
