/* Echange sur disque : quand les pages manquent, une page privee d'un programme part dans la zone
   d'echange du disque et revient a la premiere faute. Repris du noyau hybride (horloge sur le bit
   « reference » que pose le processeur), sur les tables de pages de ce noyau.
   Ne partent jamais : la memoire partagee, les pages qui servent de cle a un verrou (leur adresse
   physique ne doit pas changer) et celles verrouillees par mlock. Sans zone d'echange, rien ne change. */
#define ACC (1UL << 5)
#define ECHANGEE (1UL << 10)      /* entree non presente : le reste de l'adresse est la case d'echange */
#define EPINGLE (1UL << 11)
#define CASES_MAX 16384           /* 64 Mo */

static u32 zone, ncases, cases_prises;
static u8 prise[CASES_MAX];
static u64 sorties, retours;

void echange_init(u32 lba, u32 n)
{
    if (ncases) return;           /* un nouveau montage : des pages y sont peut-etre encore */
    zone = lba;
    ncases = n > CASES_MAX ? CASES_MAX : n;
}
void echange_etat(u64 *total, u64 *libres, u64 *parties, u64 *revenues)
{
    *total = ncases; *libres = ncases - cases_prises; *parties = sorties; *revenues = retours;
}
u64 pages_disponibles(void) { u64 c = ncases - cases_prises; return n_libres + (c > RESERVE_ECHANGE ? c - RESERVE_ECHANGE : 0); }
static void case_libere(u64 e) { prise[e >> 12] = 0; cases_prises--; }

/* une page sort : la premiere qui n'a pas servi depuis le passage precedent de l'aiguille */
static int echange_evince(u32 reserve)
{
    static int aiguille;
    static u32 rang;
    if (cases_prises + reserve >= ncases) return -1;
    for (int k = 0; k <= 2 * NPROC; k++) {
        struct proc *p = &procs[aiguille];
        if (p->etat != LIBRE && p->pml4) {
            u64 *pd = ADR(ADR(p->pml4[0])[1]);
            while (rang < 512 * 512) {
                if (!(pd[rang >> 9] & P)) { rang = (rang | 511) + 1; continue; }
                u64 *e = ADR(pd[rang >> 9]) + (rang & 511), va = USER_BASE + ((u64)rang << 12);
                rang++;
                if ((*e & (P | U)) != (P | U) || (*e & (PARTAGE | EPINGLE)) || refs[(u64)ADR(*e) / PAGE] != 1) continue;
                if (*e & ACC) {
                    *e &= ~ACC;
                    __asm__ volatile("invlpg (%0)" :: "r"(va) : "memory");
                    continue;
                }
                u32 c = 0;
                while (prise[c]) c++;
                void *page = ADR(*e);
                if (bloc_ecrit(zone + c * 8, page, 8)) return -1;
                prise[c] = 1; cases_prises++; sorties++;
                *e = (u64)c << 12 | ECHANGEE | (*e & (W | U));
                __asm__ volatile("invlpg (%0)" :: "r"(va) : "memory");
                page_free(page);
                return 0;
            }
        }
        rang = 0;
        aiguille = (aiguille + 1) % NPROC;
    }
    return -1;
}
/* fait revenir la page d'une entree echangee */
static int echange_retour(u64 *e)
{
    int n = buddy_alloc(&pages, 0);
    if (n < 0 && !echange_evince(0)) n = buddy_alloc(&pages, 0);
    if (n < 0) return -ENOMEM;
    u64 p = (u64)n * PAGE;
    n_libres--;
    refs[n] = 1;
    if (bloc_lit(zone + (u32)(*e >> 12) * 8, (void *)p, 8)) { page_free((void *)p); return -EIO; }
    case_libere(*e);
    *e = p | P | ACC | (*e & (W | U));
    retours++;
    return 0;
}
/* l'entree de va, sa page ramenee s'il le faut ; NULL : hors de l'espace, ou retour impossible */
static u64 *entree_presente(u64 *pml4, u64 va)
{
    u64 *e = entree(pml4, va, 0);
    if (e && !(*e & P) && (*e & ECHANGEE) && echange_retour(e)) return NULL;
    return e;
}
/* faute sur une page absente, en mode programme ou noyau : 1 si elle etait dans l'echange */
int vm_echange_faute(u64 *pml4, u64 va)
{
    u64 *e = entree(pml4, va, 0);
    return e && !(*e & P) && (*e & ECHANGEE) && !echange_retour(e);
}
/* la page de va ne partira plus */
void vm_epingle(u64 *pml4, u64 va)
{
    u64 *e = entree_presente(pml4, va);
    if (e && (*e & P)) *e |= EPINGLE;
}
