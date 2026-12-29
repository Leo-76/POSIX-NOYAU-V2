/* envoi et reception des messages : une page par message en attente */
#include "ipc_port.h"

static long envoie(const struct mach_msg_appel *a)
{
    uint32_t n = a->send_size;
    mach_msg_header_t h;
    if (n < sizeof h) return MACH_SEND_MSG_TOO_SMALL;
    if (n > MACH_MSG_SIZE_MAX) return MACH_SEND_TOO_LARGE;
    if (copie_de(&h, (uint64_t)a->msg, sizeof h)) return MACH_SEND_INVALID_DATA;
    mach_port_t dest = h.msgh_remote_port;
    uint64_t fin = a->option & MACH_SEND_TIMEOUT ? tics + ((uint64_t)a->timeout * HZ + 999) / 1000 : 0;
    struct ipc_port *p;
    for (;;) {
        p = ipc_port_trouve(dest);
        if (!p) return MACH_SEND_INVALID_DEST;
        if (p->ecrits - p->lus < MACH_PORT_QLIMIT) break;
        if (fin && tics >= fin) return MACH_SEND_TIMED_OUT;
        dort_jusqua(p, fin);
    }
    char *page = page_alloue();
    if (!page) return MACH_SEND_NO_BUFFER;
    if (copie_de(page, (uint64_t)a->msg, n)) { page_libere(page); return MACH_SEND_INVALID_DATA; }
    mach_msg_header_t *m = (mach_msg_header_t *)page;
    mach_port_t reponse = m->msgh_local_port;
    m->msgh_size = n;
    m->msgh_remote_port = reponse;
    m->msgh_local_port = dest;
    m->msgh_voucher_port = (uint32_t)pid_courant;
    p->file[p->ecrits % MACH_PORT_QLIMIT] = (struct message_mach){ page, n };
    p->ecrits++;
    reveiller(p);
    return MACH_MSG_SUCCESS;
}

static long recoit(const struct mach_msg_appel *a)
{
    uint64_t fin = a->option & MACH_RCV_TIMEOUT ? tics + ((uint64_t)a->timeout * HZ + 999) / 1000 : 0;
    struct ipc_port *p = ipc_port_trouve(a->rcv_name);
    if (!p || p->pid != pid_courant) return MACH_RCV_INVALID_NAME;
    while (p->lus == p->ecrits) {
        if (fin && tics >= fin) return MACH_RCV_TIMED_OUT;
        dort_jusqua(p, fin);
        if (ipc_port_trouve(a->rcv_name) != p) return MACH_RCV_PORT_DIED;
    }
    struct message_mach m = p->file[p->lus % MACH_PORT_QLIMIT];
    if (m.taille > a->rcv_size) return MACH_RCV_TOO_LARGE;
    if (copie_vers((uint64_t)a->msg, m.page, m.taille)) return MACH_RCV_INVALID_DATA;
    p->lus++;
    page_libere(m.page);
    reveiller(p);                       /* une place s'est liberee */
    return MACH_MSG_SUCCESS;
}

long sys_mach_msg(uint64_t uarg)
{
    struct mach_msg_appel a;
    if (copie_de(&a, uarg, sizeof a)) return -EFAULT;
    if (a.option & MACH_SEND_MSG) {
        long r = envoie(&a);
        if (r) return r;
    }
    return a.option & MACH_RCV_MSG ? recoit(&a) : MACH_MSG_SUCCESS;
}
