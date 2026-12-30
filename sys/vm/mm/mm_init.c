extern u64 pd_noyau[], pml4_noyau[];
#define P 1UL
#define W 2UL
#define U 4UL
#define ADR(e) ((u64 *)((e) & 0x000ffffffffff000UL))

static struct buddy pages; static u64 n_libres, n_total;
_Static_assert(BD_PAGES == (1UL << 30) / PAGE, "le buddy couvre 1 Gio");
/* une page peut etre projetee dans plusieurs espaces (memoire partagee) : on les compte */
static u16 refs[(1UL << 30) / PAGE];
static int echange_evince(u32 reserve);
#define RESERVE_ECHANGE 8        /* la meme que RESERVE, dans echange.c */

#define PARTAGE (1UL << 9)      /* bit libre de l'entree : la page reste partagee apres fork */

void mm_ajoute(u64 debut, u64 fin)
{
    static int pret;
    if (!pret) { buddy_init(&pages); pret = 1; }
    debut = (debut + PAGE - 1) & ~(PAGE - 1);
    for (u64 a = fin & ~(PAGE - 1); a >= debut + PAGE; a -= PAGE) { buddy_donne(&pages, (int)((a - PAGE) / PAGE)); n_libres++; }
    n_total = n_libres;          /* a chaque zone, avant toute allocation */
}
