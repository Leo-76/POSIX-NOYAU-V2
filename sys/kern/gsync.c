/* gsync, a la maniere de GNU Mach : une attente sur l'adresse d'un mot.
   La cle est l'adresse physique pour la memoire partagee, l'adresse et le
   processus sinon. */
#include "k.h"
#include "mach/gsync.h"

static struct attente {
    u64 cle;                            /* 0 : n'attend pas */
    struct proc *p;                     /* NULL : attente partagee */
    u64 rang;                           /* ordre d'arrivee */
} attentes[NFIL];
static u64 arrivees;

/* la cle d'un mot (ou de deux) a l'adresse u ; 0 si elle ne convient pas */
static u64 cle_de(u64 u, int drapeaux, struct proc **p)
{
    u64 n = drapeaux & GSYNC_QUAD ? 8 : 4;
    if (u & (n - 1) || !user_ok(u, n, drapeaux & GSYNC_MUTATE ? 1 : 0)) return 0;
    if (!(drapeaux & GSYNC_SHARED)) { *p = cur; return u; }
    *p = NULL;
    u32 lu;
    if (copyin(&lu, u, 4)) return 0;    /* la page est presente apres la lecture */
    vm_epingle(cur->pml4, u);
    return vm_phys(cur->pml4, u, 0);
}

static int choisit(u64 cle, struct proc *p)
{
    int k = -1;
    for (int i = 0; i < NFIL; i++)
        if (attentes[i].cle == cle && attentes[i].p == p && fils[i].etat != F_LIBRE
            && (k < 0 || attentes[i].rang < attentes[k].rang)) k = i;
    return k;
}

static void reveille(int i)
{
    attentes[i].cle = 0;
    reveiller(&attentes[i]);
}

static long attend(const struct gsync_appel *a)
{
    struct proc *p;
    u64 u = (u64)a->adresse, cle = cle_de(u, a->flags, &p);
    if (!cle) return KERN_INVALID_ADDRESS;
    u32 v[2] = { 0, 0 };
    if (copyin(v, u, a->flags & GSYNC_QUAD ? 8 : 4)) return KERN_INVALID_ADDRESS;
    /* le noyau n'est pas preemptible : rien ne change d'ici a la mise en sommeil */
    if (v[0] != a->val1 || (a->flags & GSYNC_QUAD && v[1] != a->val2)) return KERN_INVALID_ARGUMENT;
    u64 fin = a->flags & GSYNC_TIMED ? tics + ((u64)a->msec * HZ + 999) / 1000 : 0;
    if (a->flags & GSYNC_TIMED && tics >= fin) return KERN_TIMEDOUT;
    struct attente *w = &attentes[moi - fils];
    w->cle = cle;
    w->p = p;
    w->rang = ++arrivees;
    long r = KERN_SUCCESS;
    while (w->cle) {
        if (fin && tics >= fin) { r = KERN_TIMEDOUT; break; }
        moi->reveil = fin;
        int coupe = dormir(w);
        moi->reveil = 0;
        if (coupe && w->cle) { r = KERN_INTERRUPTED; break; }
    }
    w->cle = 0;
    return r;
}

static long reveil(const struct gsync_appel *a)
{
    struct proc *p;
    u64 u = (u64)a->adresse, cle = cle_de(u, a->flags, &p);
    if (!cle) return KERN_INVALID_ADDRESS;
    if (a->flags & GSYNC_MUTATE) {
        u32 v[2] = { a->val1, a->val2 };
        if (copyout(u, v, a->flags & GSYNC_QUAD ? 8 : 4)) return KERN_INVALID_ADDRESS;
    }
    int n = 0, i;
    while ((i = choisit(cle, p)) >= 0) {
        reveille(i);
        n++;
        if (!(a->flags & GSYNC_BROADCAST)) break;
    }
    return n ? KERN_SUCCESS : KERN_INVALID_ARGUMENT;
}

/* les attentes de la premiere adresse passent a la seconde, sans reveil ;
   val1 non nul : la plus ancienne est reveillee */
static long deplace(const struct gsync_appel *a)
{
    struct proc *p, *q;
    u64 de = cle_de((u64)a->adresse, a->flags, &p), vers = cle_de((u64)a->autre, a->flags, &q);
    if (!de || !vers) return KERN_INVALID_ADDRESS;
    int i = choisit(de, p);
    if (i < 0) return KERN_INVALID_ARGUMENT;
    if (a->val1) reveille(i);
    if (de == vers && p == q) return KERN_SUCCESS;
    while ((i = choisit(de, p)) >= 0) {
        attentes[i].cle = vers;
        attentes[i].p = q;
    }
    return KERN_SUCCESS;
}

/* rend un code KERN_ */
long sys_gsync(u64 uarg)
{
    struct gsync_appel a;
    if (copyin(&a, uarg, sizeof a)) return -EFAULT;
    if (a.op == GSYNC_OP_ATTEND) return attend(&a);
    if (a.op == GSYNC_OP_REVEIL) return reveil(&a);
    if (a.op == GSYNC_OP_DEPLACE) return deplace(&a);
    return KERN_INVALID_ARGUMENT;
}
