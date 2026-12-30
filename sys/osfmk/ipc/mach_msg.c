/* envoi et reception des messages : une page par message en attente */
#include "ipc_port.h"

/* attend un evenement sur le port ; rend 1 si un signal interrompt */
static int attend(struct ipc_port *p, u64 fin)
{
    moi->reveil = fin;                  /* 0 : sans echeance */
    int coupe = dormir(p);
    moi->reveil = 0;
    return coupe;
}

static long envoie(const struct mach_msg_appel *a)
{
    u32 n = a->send_size;
    mach_msg_header_t h;
    if (n < sizeof h) return MACH_SEND_MSG_TOO_SMALL;
    if (n > MACH_MSG_SIZE_MAX) return MACH_SEND_TOO_LARGE;
    if (copyin(&h, (u64)a->msg, sizeof h)) return MACH_SEND_INVALID_DATA;
    mach_port_t dest = h.msgh_remote_port;
    u64 fin = a->option & MACH_SEND_TIMEOUT ? tics + ((u64)a->timeout * HZ + 999) / 1000 : 0;
    struct ipc_port *p;
    for (;;) {
        p = ipc_port_trouve(dest);
        if (!p || (cur->euid && cur->euid != p->uid)) return MACH_SEND_INVALID_DEST;
        if (p->ecrits - p->lus < MACH_PORT_QLIMIT) break;
        if (fin && tics >= fin) return MACH_SEND_TIMED_OUT;
        if (attend(p, fin)) return MACH_SEND_INTERRUPTED;
    }
    char *page = page_alloc();
    if (!page) return MACH_SEND_NO_BUFFER;
    if (copyin(page, (u64)a->msg, n)) { page_free(page); return MACH_SEND_INVALID_DATA; }
    mach_msg_header_t *m = (mach_msg_header_t *)page;
    mach_port_t reponse = m->msgh_local_port;
    m->msgh_size = n;
    m->msgh_remote_port = reponse;
    m->msgh_local_port = dest;
    m->msgh_voucher_port = (u32)cur->pid;
    p->file[p->ecrits % MACH_PORT_QLIMIT] = (struct message){ page, n };
    p->ecrits++;
    reveiller(p);
    return MACH_MSG_SUCCESS;
}

static long recoit(const struct mach_msg_appel *a)
{
    u64 fin = a->option & MACH_RCV_TIMEOUT ? tics + ((u64)a->timeout * HZ + 999) / 1000 : 0;
    struct ipc_port *p = ipc_port_trouve(a->rcv_name);
    if (!p || p->pid != cur->pid) return MACH_RCV_INVALID_NAME;
    while (p->lus == p->ecrits) {
        if (fin && tics >= fin) return MACH_RCV_TIMED_OUT;
        if (attend(p, fin)) return MACH_RCV_INTERRUPTED;
        if (ipc_port_trouve(a->rcv_name) != p) return MACH_RCV_PORT_DIED;
    }
    struct message m = p->file[p->lus % MACH_PORT_QLIMIT];
    if (m.taille > a->rcv_size) return MACH_RCV_TOO_LARGE;
    if (copyout((u64)a->msg, m.page, m.taille)) return MACH_RCV_INVALID_DATA;
    p->lus++;
    page_free(m.page);
    reveiller(p);                       /* une place s'est liberee */
    return MACH_MSG_SUCCESS;
}

long sys_mach_msg(u64 uarg)
{
    struct mach_msg_appel a;
    if (copyin(&a, uarg, sizeof a)) return -EFAULT;
    if (a.option & MACH_SEND_MSG) {
        long r = envoie(&a);
        if (r) return r;
    }
    return a.option & MACH_RCV_MSG ? recoit(&a) : MACH_MSG_SUCCESS;
}
