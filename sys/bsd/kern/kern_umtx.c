/* _umtx_op, a la maniere de BSD. Une attente est designee par le genre d'objet
   et par son adresse : physique entre processus, virtuelle et processus pour les
   operations privees. Il n'y a pas de reprise d'un mutex dont le proprietaire
   a disparu. */
#include "k.h"
#include "sys/umtx.h"

enum { MOT, MUTEX, SEMAPHORE };

static struct attente {
    u64 cle;                            /* 0 : n'attend pas */
    struct proc *p;                     /* NULL : attente partagee */
    u64 rang;                           /* ordre d'arrivee */
    int genre;
} attentes[NFIL];
static u64 arrivees;

struct ou { u64 cle; struct proc *p; int genre; };

/* 0, ou l'erreur ; le mot doit pouvoir etre ecrit (la copie sur ecriture est faite ici) */
static long designe(struct ou *o, u64 u, u64 taille, int partage, int genre)
{
    if (u % taille || !user_ok(u, taille, 1)) return -EFAULT;
    o->genre = genre;
    o->p = partage ? NULL : cur;
    if (partage) vm_epingle(cur->pml4, u);
    o->cle = partage ? vm_phys(cur->pml4, u, 1) : u;
    return 0;
}

static int plus_ancien(const struct ou *o)
{
    int k = -1;
    for (int i = 0; i < NFIL; i++)
        if (attentes[i].cle == o->cle && attentes[i].p == o->p && attentes[i].genre == o->genre
            && fils[i].etat != F_LIBRE && (k < 0 || attentes[i].rang < attentes[k].rang)) k = i;
    return k;
}

/* reveille au plus n attentes, les plus anciennes d'abord */
static void reveille(const struct ou *o, u64 n)
{
    int i;
    while (n-- && (i = plus_ancien(o)) >= 0) {
        attentes[i].cle = 0;
        reveiller(&attentes[i]);
    }
}

/* dort jusqu'au reveil, a l'echeance fin (0 : aucune) ou a un signal */
static long attend(const struct ou *o, u64 fin)
{
    struct attente *w = &attentes[moi - fils];
    w->cle = o->cle;
    w->p = o->p;
    w->genre = o->genre;
    w->rang = ++arrivees;
    long r = 0;
    while (w->cle) {
        if (fin && tics >= fin) { r = -ETIMEDOUT; break; }
        moi->reveil = fin;
        int coupe = dormir(w);
        moi->reveil = 0;
        if (coupe && w->cle) { r = -EINTR; break; }
    }
    w->cle = 0;
    return r;
}

static long echeance(const void *delai, u64 *fin)
{
    struct timespec t;
    *fin = 0;
    if (!delai) return 0;
    if (copyin(&t, (u64)delai, sizeof t)) return -EFAULT;
    if (t.tv_sec < 0 || t.tv_nsec < 0 || t.tv_nsec >= 1000000000) return -EINVAL;
    *fin = tics + t.tv_sec * HZ + (t.tv_nsec + 1000000000 / HZ - 1) / (1000000000 / HZ);
    return 0;
}

/* attendre tant que le mot vaut val ; rend 0 tout de suite s'il vaut autre chose */
static long mot(const struct umtx_appel *a, int taille, int partage)
{
    struct ou o;
    u64 u = (u64)a->obj, fin, lu = 0;
    long r = designe(&o, u, taille, partage, MOT);
    if (r || (r = echeance(a->delai, &fin))) return r;
    if (copyin(&lu, u, taille)) return -EFAULT;
    if (lu != (taille == 4 ? (u32)a->val : a->val)) return 0;
    if (a->delai && tics >= fin) return -ETIMEDOUT;
    return attend(&o, fin);
}

static long mutex(const struct umtx_appel *a)
{
    struct umutex m;
    struct ou o;
    u64 u = (u64)a->obj, fin;
    if (u % 4 || copyin(&m, u, sizeof m)) return -EFAULT;
    long r = designe(&o, u, 4, m.m_flags & USYNC_PROCESS_SHARED, MUTEX);
    if (r || (r = echeance(a->delai, &fin))) return r;
    u32 tid = (u32)moi->tid;
    for (;;) {
        u32 v;
        if (copyin(&v, u, 4)) return -EFAULT;
        u32 qui = v & ~UMUTEX_CONTESTED;
        if (a->op == UMTX_OP_MUTEX_UNLOCK) {
            if (qui != tid) return -EPERM;
            v = plus_ancien(&o) >= 0 ? UMUTEX_CONTESTED : UMUTEX_UNOWNED;
            if (copyout(u, &v, 4)) return -EFAULT;
            reveille(&o, 1);
            return 0;
        }
        if (!qui) {
            v = tid | (v & UMUTEX_CONTESTED);
            return copyout(u, &v, 4) ? -EFAULT : 0;
        }
        if (a->op == UMTX_OP_MUTEX_TRYLOCK) return -EBUSY;
        if (qui == tid) return -EDEADLK;
        if (a->delai && tics >= fin) return -ETIMEDOUT;
        v |= UMUTEX_CONTESTED;
        if (copyout(u, &v, 4)) return -EFAULT;
        if ((r = attend(&o, fin))) return r;
    }
}

static long semaphore(const struct umtx_appel *a)
{
    struct _usem2 s;
    struct ou o;
    u64 u = (u64)a->obj, fin;
    if (u % 4 || copyin(&s, u, sizeof s)) return -EFAULT;
    long r = designe(&o, u, 4, s._flags & USYNC_PROCESS_SHARED, SEMAPHORE);
    if (r || (r = echeance(a->delai, &fin))) return r;
    u32 v = s._count;
    if (a->op == UMTX_OP_SEM2_WAKE) {
        reveille(&o, 1);
        if (plus_ancien(&o) < 0) v &= ~USEM_HAS_WAITERS;
        return copyout(u, &v, 4) ? -EFAULT : 0;
    }
    if (v & USEM_MAX_COUNT) return 0;
    if (a->delai && tics >= fin) return -ETIMEDOUT;
    v |= USEM_HAS_WAITERS;
    if (copyout(u, &v, 4)) return -EFAULT;
    return attend(&o, fin);
}

long sys_umtx_op(u64 uarg)
{
    struct umtx_appel a;
    struct ou o;
    long r;
    if (copyin(&a, uarg, sizeof a)) return -EFAULT;
    switch (a.op) {
    case UMTX_OP_WAIT: return mot(&a, 8, 1);
    case UMTX_OP_WAIT_UINT: return mot(&a, 4, 1);
    case UMTX_OP_WAIT_UINT_PRIVATE: return mot(&a, 4, 0);
    case UMTX_OP_WAKE:
    case UMTX_OP_WAKE_PRIVATE:
        if ((r = designe(&o, (u64)a.obj, 4, a.op == UMTX_OP_WAKE, MOT))) return r;
        reveille(&o, a.val);
        return 0;
    case UMTX_OP_NWAKE_PRIVATE:
        if (a.val > UMTX_NWAKE_MAX) return -EINVAL;
        for (u64 i = 0; i < a.val; i++) {
            u64 adresse;
            if (copyin(&adresse, (u64)a.obj + i * 8, 8)) return -EFAULT;
            if ((r = designe(&o, adresse, 4, 0, MOT))) return r;
            reveille(&o, NFIL);
        }
        return 0;
    case UMTX_OP_MUTEX_TRYLOCK:
    case UMTX_OP_MUTEX_LOCK:
    case UMTX_OP_MUTEX_UNLOCK: return mutex(&a);
    case UMTX_OP_SEM2_WAIT:
    case UMTX_OP_SEM2_WAKE: return semaphore(&a);
    }
    return -EINVAL;
}
