/* les ports du noyau, partages entre ipc_port.c et mach_msg.c */
#include "k.h"
#include "mach/message.h"

#define NPORT 32

struct message { char *page; u32 taille; };
struct ipc_port {
    mach_port_t nom;                    /* 0 : place libre */
    int pid;                            /* detenteur du droit de reception */
    u32 uid;
    char inscrit[BOOTSTRAP_NAME_MAX];   /* nom dans l'annuaire, ou vide */
    struct message file[MACH_PORT_QLIMIT];
    u32 lus, ecrits;
};
struct ipc_port *ipc_port_trouve(mach_port_t);
struct ipc_port *ipc_port_case(int);    /* la place i, 0 a NPORT-1 */
