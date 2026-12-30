/* IPC System V : files de messages */
#include "sysv.h"

#define NMSG 64                 /* messages par file */

struct message { u8 *page; long type; u64 taille; };
static struct msgq { struct objet o; struct msqid_ds d; struct message m[NMSG]; u64 octets; } files[NIPC];

static void file_retire(struct msgq *q, int k)
{
    q->octets -= q->m[k].taille;
    page_free(q->m[k].page);
    for (; k + 1 < (int)q->d.msg_qnum; k++) q->m[k] = q->m[k + 1];
    q->d.msg_qnum--;
}
long sys_msgget(key_t cle, int drapeaux)
{
    int cree; long r;
    if ((r = ipc_obtient(files, sizeof *files, cle, drapeaux, &cree)) >= 0 && cree) {
        struct msgq *q = &files[r % NIPC];
        memset(&q->d, 0, sizeof q->d); q->octets = 0;
        q->d.msg_qbytes = MSGMNB; q->d.msg_ctime = maintenant();
        q->o.pris = 1;
    }
    return r;
}
long sys_msgctl(int id, int cmd, u64 u)
{
    struct msgq *q;
    if (cmd == IPC_STAT_INDEX) {
        if (id < 0 || id >= NIPC) return -EINVAL;
        q = &files[id];
        if (!q->o.pris) return -ENOENT;
    } else if (!(q = ipc_trouve(files, sizeof *files, id))) return -EINVAL;
    switch (cmd) {
    case IPC_STAT: case IPC_STAT_INDEX: {
        if (cmd == IPC_STAT && ipc_acces(&q->o.perm, 4)) return -EACCES;
        q->d.msg_perm = q->o.perm; q->d.msg_cbytes = q->octets;
        for (int i = 0; cmd == IPC_STAT_INDEX && i < NFIL; i++)
            if (fils[i].etat != F_LIBRE && fils[i].sem == id + 1 && fils[i].sem_zero >= 2)
                q->d.msg_perm.mode |= fils[i].sem_zero == 2 ? IPC_ATTEND_ENVOI : IPC_ATTEND_RECEPTION;
        if (copyout(u, &q->d, sizeof q->d)) return -EFAULT;
        return cmd == IPC_STAT ? 0 : ipc_ident(&q->o.perm, id);
    }
    case IPC_SET: {
        struct msqid_ds n;
        if (ipc_maitre(&q->o.perm)) return -EPERM;
        if (copyin(&n, u, sizeof n)) return -EFAULT;
        if (n.msg_qbytes > MSGMNB && cur->euid) return -EPERM;
        if (ipc_change_perm(&q->o.perm, &n.msg_perm)) return -EINVAL;
        q->d.msg_qbytes = n.msg_qbytes; q->d.msg_ctime = maintenant();
        reveiller(q);
        return 0;
    }
    case IPC_RMID:
        if (ipc_maitre(&q->o.perm)) return -EPERM;
        while (q->d.msg_qnum) file_retire(q, 0);
        ipc_libere(&q->o);
        reveiller(q);
        return 0;
    }
    return -EINVAL;
}
long sys_msgsnd(int id, u64 u, u64 n, int drapeaux)
{
    long type;
    if (n > MSGMAX) return -EINVAL;
    for (;;) {
        struct msgq *q = ipc_trouve(files, sizeof *files, id);
        if (!q) return -EINVAL;
        if (ipc_acces(&q->o.perm, 2)) return -EACCES;
        if (copyin(&type, u, sizeof type)) return -EFAULT;
        if (type < 1) return -EINVAL;
        if (q->d.msg_qnum < NMSG && q->octets + n <= q->d.msg_qbytes) {
            u8 *p = page_alloc();
            if (!p) return -ENOMEM;
            if (n && copyin(p, u + sizeof type, n)) { page_free(p); return -EFAULT; }
            q->m[q->d.msg_qnum++] = (struct message){ p, type, n };
            q->octets += n;
            q->d.msg_lspid = cur->pid; q->d.msg_stime = maintenant();
            reveiller(q);
            return 0;
        }
        if (drapeaux & IPC_NOWAIT) return -EAGAIN;
        moi->sem = id % NIPC + 1; moi->sem_num = -1; moi->sem_zero = 2;
        int coupe = dormir(q);
        moi->sem = 0;
        if (coupe) return -EINTR;
        if (!ipc_trouve(files, sizeof *files, id)) return -EIDRM;
    }
}
long sys_msgrcv(int id, u64 u, u64 n, long voulu, int drapeaux)
{
    if ((long)n < 0) return -EINVAL;
    for (;;) {
        struct msgq *q = ipc_trouve(files, sizeof *files, id);
        if (!q) return -EINVAL;
        if (ipc_acces(&q->o.perm, 4)) return -EACCES;
        int k = -1;
        for (int i = 0; i < (int)q->d.msg_qnum; i++) {
            long t = q->m[i].type;
            if (voulu >= 0) { if (!voulu || t == voulu) { k = i; break; } }
            else if ((u64)t <= -(u64)voulu && (k < 0 || t < q->m[k].type)) k = i;
        }
        if (k >= 0) {
            u64 l = q->m[k].taille;
            if (l > n) { if (!(drapeaux & MSG_NOERROR)) return -E2BIG; l = n; }
            if (copyout(u, &q->m[k].type, sizeof(long)) || (l && copyout(u + sizeof(long), q->m[k].page, l))) return -EFAULT;
            file_retire(q, k);
            q->d.msg_lrpid = cur->pid; q->d.msg_rtime = maintenant();
            reveiller(q);
            return (long)l;
        }
        if (drapeaux & IPC_NOWAIT) return -ENOMSG;
        moi->sem = id % NIPC + 1; moi->sem_num = -1; moi->sem_zero = 3;
        int coupe = dormir(q);
        moi->sem = 0;
        if (coupe) return -EINTR;
        if (!ipc_trouve(files, sizeof *files, id)) return -EIDRM;
    }
}
