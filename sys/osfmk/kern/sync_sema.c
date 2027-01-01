/* semaphores a la maniere de Mach : un compte, et une file d'attente par ordre d'arrivee */
#include "k.h"
#include "mach/port_info.h"

static struct semaphore { semaphore_t nom; int pid; u32 uid; int valeur; } semaphores[SEMAPHORE_MAX];
static struct attente { semaphore_t nom; u64 rang; int resultat; } attentes[NFIL];   /* nom 0 : n'attend pas */
static u64 arrivees;
static u32 generation;

static struct semaphore *trouve(semaphore_t nom)
{
    u32 i = nom & 255;
    return nom && i < SEMAPHORE_MAX && semaphores[i].nom == nom ? &semaphores[i] : NULL;
}
int semaphore_pris(void)
{
    int n = 0;
    for (int i = 0; i < SEMAPHORE_MAX; i++) n += semaphores[i].nom != 0;
    return n;
}
static int permis(u32 uid) { return !cur->euid || cur->euid == uid; }

/* le fil i dort-il encore sur ce semaphore ? (un fil tue laisse une entree perimee) */
static int attend_toujours(int i, semaphore_t nom)
{
    return attentes[i].nom == nom && fils[i].etat == F_DORT && fils[i].canal == &attentes[i];
}
static int plus_ancien(semaphore_t nom)
{
    int k = -1;
    for (int i = 0; i < NFIL; i++)
        if (attend_toujours(i, nom) && (k < 0 || attentes[i].rang < attentes[k].rang)) k = i;
    return k;
}
static void libere(int i, int resultat)
{
    attentes[i].nom = 0;
    attentes[i].resultat = resultat;
    reveiller(&attentes[i]);
}
static void signale(struct semaphore *s)
{
    int i = plus_ancien(s->nom);
    if (i >= 0) libere(i, KERN_SUCCESS);
    else if (s->valeur < 0x7fffffff) s->valeur++;
}
static void detruit(struct semaphore *s)
{
    int i;
    while ((i = plus_ancien(s->nom)) >= 0) libere(i, KERN_TERMINATED);
    s->nom = 0;
}
void semaphore_fin(int pid)
{
    for (int i = 0; i < SEMAPHORE_MAX; i++)
        if (semaphores[i].nom && semaphores[i].pid == pid) detruit(&semaphores[i]);
}

static long attend(struct semaphore *s, u64 ns)
{
    if (s->valeur > 0) { s->valeur--; return KERN_SUCCESS; }
    if (!ns) return KERN_OPERATION_TIMED_OUT;
    u64 fin = 0;
    if (ns != SEMA_SANS_DELAI) fin = tics + ns / (NSEC_PER_SEC / HZ) + (ns % (NSEC_PER_SEC / HZ) != 0);
    int n = moi - fils;
    struct attente *a = &attentes[n];
    a->nom = s->nom;
    a->rang = ++arrivees;
    long r = -1;
    while (a->nom) {
        if (fin && tics >= fin) { r = KERN_OPERATION_TIMED_OUT; break; }
        moi->reveil = fin;
        int coupe = dormir(a);
        moi->reveil = 0;
        if (coupe && a->nom) { r = KERN_ABORTED; break; }
    }
    a->nom = 0;
    return r >= 0 ? r : a->resultat;
}

static long cree(const struct semaphore_appel *a)
{
    if (a->valeur < 0) return KERN_INVALID_ARGUMENT;
    for (int i = 0; i < SEMAPHORE_MAX; i++) {
        struct semaphore *s = &semaphores[i];
        if (s->nom) continue;
        generation = (generation + 1) & 0x3fffff;
        if (!generation) generation = 1;
        semaphore_t nom = generation << 8 | (u32)i;
        if (copyout((u64)a->rendu, &nom, sizeof nom)) return -EFAULT;
        *s = (struct semaphore){ nom, cur->pid, cur->euid, a->valeur };
        return KERN_SUCCESS;
    }
    return KERN_NO_SPACE;
}

/* rend un code KERN_ */
long sys_semaphore(u64 uarg)
{
    struct semaphore_appel a;
    if (copyin(&a, uarg, sizeof a)) return -EFAULT;
    if (a.op == SEMA_CREE) return cree(&a);
    struct semaphore *s = trouve(a.nom), *autre = a.autre ? trouve(a.autre) : NULL;
    if (!s || (a.autre && !autre)) return KERN_INVALID_ARGUMENT;
    if (!permis(s->uid) || (autre && !permis(autre->uid))) return KERN_INVALID_RIGHT;
    switch (a.op) {
    case SEMA_DETRUIT:
        if (s->pid != cur->pid && cur->euid) return KERN_INVALID_RIGHT;
        detruit(s);
        return KERN_SUCCESS;
    case SEMA_SIGNALE: signale(s); return KERN_SUCCESS;
    case SEMA_SIGNALE_TOUS: {
        int i;
        while ((i = plus_ancien(s->nom)) >= 0) libere(i, KERN_SUCCESS);
        return KERN_SUCCESS;
    }
    case SEMA_ATTEND:
        /* le noyau n'est pas preemptible : signaler puis attendre se fait d'un seul tenant */
        if (autre) signale(autre);
        return attend(s, a.delai);
    }
    return KERN_INVALID_ARGUMENT;
}

/* le semaphore de la place i, s'il est visible du processus courant */
int semaphore_objet(int i, struct mach_objet *o)
{
    struct semaphore *s = &semaphores[i];
    if (!s->nom || !permis(s->uid)) return 0;
    o->genre = OBJET_SEMAPHORE; o->pid = s->pid; o->uid = s->uid; o->nom = s->nom; o->valeur = s->valeur;
    for (int k = 0; k < NFIL; k++) o->attentes += attend_toujours(k, s->nom);
    return 1;
}
