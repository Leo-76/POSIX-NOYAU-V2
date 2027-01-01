/* creation, destruction et annuaire des ports, a la maniere de Mach */
#include "ipc_port.h"

static struct ipc_port ports[NPORT];
static u32 generation;

/* le nom porte la place (octet bas) et un numero qui ne ressert pas aussitot */
struct ipc_port *ipc_port_trouve(mach_port_t nom)
{
    u32 i = nom & 255;
    return nom && i < NPORT && ports[i].nom == nom ? &ports[i] : NULL;
}

struct ipc_port *ipc_port_case(int i) { return &ports[i]; }

static void detruit(struct ipc_port *p)
{
    for (; p->lus != p->ecrits; p->lus++) page_free(p->file[p->lus % MACH_PORT_QLIMIT].page);
    p->nom = 0;
    reveiller(p);                       /* ceux qui attendent verront le port mort */
}

void ipc_port_fin(int pid)
{
    for (int i = 0; i < NPORT; i++)
        if (ports[i].nom && ports[i].pid == pid) detruit(&ports[i]);
}

static long alloue(void)
{
    for (int i = 0; i < NPORT; i++) {
        struct ipc_port *p = &ports[i];
        if (p->nom) continue;
        memset(p, 0, sizeof *p);
        generation = (generation + 1) & 0x3fffff;
        if (!generation) generation = 1;
        p->nom = generation << 8 | (u32)i;
        p->pid = cur->pid;
        p->uid = cur->euid;
        return p->nom;
    }
    return -KERN_NO_SPACE;
}

/* rend un nom de port, 0, ou l'oppose d'un code kern_return_t */
long sys_mach_port(int op, mach_port_t nom, u64 texte)
{
    if (op == MACH_OP_ALLOUE) return alloue();
    if (op == MACH_OP_DETRUIT) {
        struct ipc_port *p = ipc_port_trouve(nom);
        if (!p) return -KERN_INVALID_NAME;
        if (p->pid != cur->pid) return -KERN_INVALID_RIGHT;
        detruit(p);
        return 0;
    }
    if (op != MACH_OP_INSCRIT && op != MACH_OP_CHERCHE) return -KERN_INVALID_ARGUMENT;
    char t[BOOTSTRAP_NAME_MAX];
    if (copyinstr(t, texte, sizeof t) < 0 || !t[0]) return -KERN_INVALID_ARGUMENT;
    struct ipc_port *deja = NULL;
    for (int i = 0; i < NPORT && !deja; i++)
        if (ports[i].nom && !strcmp(ports[i].inscrit, t)) deja = &ports[i];
    if (op == MACH_OP_CHERCHE) return deja ? (long)deja->nom : -KERN_INVALID_NAME;
    struct ipc_port *p = ipc_port_trouve(nom);
    if (!p) return -KERN_INVALID_NAME;
    if (p->pid != cur->pid) return -KERN_INVALID_RIGHT;
    if (deja && deja != p) return -KERN_NAME_EXISTS;
    strlcpy(p->inscrit, t, sizeof p->inscrit);
    return 0;
}
u32 ipc_port_taille(void) { return sizeof ports[0]; }
