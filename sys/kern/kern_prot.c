/* issetugid, a la maniere de BSD : le programme doit-il se mefier de son
   environnement ? Vrai apres l'execution d'un fichier set-uid ou set-gid, ou
   apres un changement d'identite sans nouvel execve. */
#include "k.h"

long sys_issetugid(void) { return cur->sugid; }

/* les nouveaux identifiants non privilegies doivent etre parmi les trois actuels ; -1 : inchange */
static int permis(u32 v, u32 reel, u32 eff, u32 sauve) { return v == ~0u || v == reel || v == eff || v == sauve; }
static long change_ids(u32 *reel, u32 *eff, u32 *sauve, u32 r, u32 e, u32 s)
{
    if (cur->euid && !(permis(r, *reel, *eff, *sauve) && permis(e, *reel, *eff, *sauve) && permis(s, *reel, *eff, *sauve))) return -EPERM;
    if (r != ~0u) *reel = r;
    if (e != ~0u) *eff = e;
    if (s != ~0u) *sauve = s;
    return 0;
}
/* setreuid et setregid : l'identifiant sauvegarde suit l'effectif quand le reel est pose ou l'effectif change */
static long change_deux(u32 *reel, u32 *eff, u32 *sauve, u32 r, u32 e)
{
    if (cur->euid && !(permis(r, *reel, *eff, *reel) && permis(e, *reel, *eff, *sauve))) return -EPERM;
    u32 ancien = *reel;
    if (r != ~0u) *reel = r;
    if (e != ~0u) *eff = e;
    if (r != ~0u || (e != ~0u && e != ancien)) *sauve = *eff;
    return 0;
}
/* un processus qui n'est plus root reperd l'ecriture sur ses projections de fichiers set-uid */
static long ids_changes(long r)
{
    if (!r) cur->sugid = 1;
    if (!r && cur->euid) mmap_protege(NULL);
    return r;
}

long prot_appel(struct cadre *c)
{
    u64 a = c->rdi, b = c->rsi, d = c->rdx;
    long r;
    switch (c->rax) {
    case SYS_getpid: return cur->pid;
    case SYS_getppid: return cur->ppid;
    case SYS_getuid: return cur->uid;
    case SYS_geteuid: return cur->euid;
    case SYS_getgid: return cur->gid;
    case SYS_getegid: return cur->egid;
    case SYS_getgroups:
        if (!a) return cur->ngroupes;
        if ((int)a < cur->ngroupes) return -EINVAL;
        if (cur->ngroupes && copyout(b, cur->groupes, cur->ngroupes * 4)) return -EFAULT;
        return cur->ngroupes;
    case SYS_setgroups:
        if (cur->euid) return -EPERM;
        if (a > NGROUPS_MAX) return -EINVAL;
        if (a && copyin(cur->groupes, b, a * 4)) return -EFAULT;
        cur->ngroupes = (int)a;
        return 0;
    case SYS_setreuid: return ids_changes(change_deux(&cur->uid, &cur->euid, &cur->suid, (u32)a, (u32)b));
    case SYS_setregid: return change_deux(&cur->gid, &cur->egid, &cur->sgid, (u32)a, (u32)b);
    case SYS_setresuid: return ids_changes(change_ids(&cur->uid, &cur->euid, &cur->suid, (u32)a, (u32)b, (u32)d));
    case SYS_setresgid: return change_ids(&cur->gid, &cur->egid, &cur->sgid, (u32)a, (u32)b, (u32)d);
    case SYS_getresuid: case SYS_getresgid: {
        int g = c->rax == SYS_getresgid;
        if (copyout(a, g ? &cur->gid : &cur->uid, 4) || copyout(b, g ? &cur->egid : &cur->euid, 4) || copyout(d, g ? &cur->sgid : &cur->suid, 4)) return -EFAULT;
        return 0;
    }
    case SYS_setreuid_effectif: {           /* seteuid (b = 0) et setegid (b = 1) */
        u32 v = (u32)a;
        if (cur->euid && v != (b ? cur->gid : cur->uid) && v != (b ? cur->sgid : cur->suid)) return -EPERM;
        if (b) cur->egid = v; else cur->euid = v;
        return ids_changes(0);
    }
    case SYS_setuid:
        if (cur->euid == 0) cur->uid = cur->euid = cur->suid = (u32)a;
        else if (a == cur->uid || a == cur->suid) cur->euid = (u32)a;
        else return -EPERM;
        return ids_changes(0);
    case SYS_setgid:
        if (cur->euid == 0) cur->gid = cur->egid = cur->sgid = (u32)a;
        else if (a == cur->gid || a == cur->sgid) cur->egid = (u32)a;
        else return -EPERM;
        cur->sugid = 1;
        return 0;
    case SYS_setpgid: {
        int pid = a ? (int)a : cur->pid, g = b ? (int)b : pid;
        if (g < 0) return -EINVAL;
        struct proc *p = NULL; int groupe_ok = g == pid;
        for (int i = 0; i < NPROC; i++) if (procs[i].etat != LIBRE) {
            if (procs[i].pid == pid) p = &procs[i];
            if (procs[i].pgid == g && procs[i].sid == cur->sid) groupe_ok = 1;
        }
        if (!p || (p != cur && p->ppid != cur->pid)) return -ESRCH;
        if (p != cur && p->a_exec && !cur->a_exec) return -EACCES;
        if (p->sid != cur->sid || p->sid == p->pid || !groupe_ok) return -EPERM;
        p->pgid = g;
        return 0;
    }
    case SYS_getpgrp: return cur->pgid;
    case SYS_getpgid: case SYS_getsid: {
        for (int i = 0; i < NPROC; i++)
            if (procs[i].etat != LIBRE && procs[i].pid == (a ? (int)a : cur->pid))
                return c->rax == SYS_getsid ? procs[i].sid : procs[i].pgid;
        return -ESRCH;
    }
    case SYS_setsid:
        for (int i = 0; i < NPROC; i++) if (procs[i].etat != LIBRE && procs[i].pgid == cur->pid) return -EPERM;
        cur->sid = cur->pgid = cur->pid;
        return cur->pid;
    case SYS_getlogin: {
        u64 n = strlen(cur->login) + 1;
        if (n == 1) return -ENXIO;
        if (n > b) return -ERANGE;
        return copyout(a, cur->login, n) ? -EFAULT : 0;
    }
    case SYS_setlogin: {                    /* root ; menee par le chef de session : toute la session */
        char nom[LOGIN_NAME_MAX];
        if (cur->euid) return -EPERM;
        if ((r = copyinstr(nom, a, sizeof nom)) < 0) return r == -ENAMETOOLONG ? -EINVAL : r;
        for (int i = 0; i < NPROC; i++)
            if (&procs[i] == cur || (cur->sid == cur->pid && procs[i].etat != LIBRE && procs[i].sid == cur->sid))
                strlcpy(procs[i].login, nom, sizeof procs[i].login);
        return 0;
    }
    case SYS_issetugid: return sys_issetugid();
    }
    return -ENOSYS;
}
