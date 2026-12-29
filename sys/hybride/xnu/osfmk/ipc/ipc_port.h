/* les ports du noyau, partages entre ipc_port.c, mach_msg.c et ipc_info.c */
#include "../../xnu.h"

#define NPORT 32

struct message_mach { char *page; uint32_t taille; };
struct ipc_port {
    mach_port_t nom;                    /* 0 : place libre */
    int pid;                            /* detenteur du droit de reception */
    char inscrit[BOOTSTRAP_NAME_MAX];   /* nom dans l'annuaire, ou vide */
    struct message_mach file[MACH_PORT_QLIMIT];
    uint32_t lus, ecrits;
};
struct ipc_port *ipc_port_trouve(mach_port_t);
struct ipc_port *ipc_port_case(int);    /* la place i, 0 a NPORT-1 */
