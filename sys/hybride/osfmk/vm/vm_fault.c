/* Memoire virtuelle sur la MMU x86_64.
 * - pages a la demande (tas et pile) ;
 * - copie a l'ecriture au fork : adapte de l'idee de BSD43-Mecanismes src/memoire.c (compteur de
 *   references par page), ici sur de vraies tables de pages ;
 * - echange sur disque avec l'horloge a deux aiguilles : adapte de src/pagination.c (victime()).
 *   Les bits "reference" et "modifie" sont ceux que pose le processeur. */
#include "mem.h"

#define P 1ull
#define W 2ull
#define U 4ull
#define ACC 0x20ull
#define COW 0x400ull                     /* bits laisses au systeme */
#define ECH 0x200ull                     /* non presente, rangee dans l'echange */
#define ADR 0x000FFFFFFFFFF000ull
#define NCADRES 32768
#define DEBUT_PAGES 0x1000000ull

extern uint64_t pdpt_noyau[512];
/* un cadre par page physique ; esp != 0 : page utilisateur que l'horloge peut reprendre */
static struct cadre { struct espace *esp; uint64_t va; uint16_t refs; } cadres[NCADRES];
static int aiguille, ecartement = 16, limite = NCADRES, residentes;
static uint8_t echange_pris[NECHANGE];
static struct espace *actif;
unsigned long vm_fautes, vm_copies, vm_evictions, vm_retours;

static struct cadre *cadre_de(uint64_t pa) { return &cadres[(pa - DEBUT_PAGES) / PAGE]; }
void vm_limite(int n) { limite = n < 16 ? 16 : n; }
static void invalide(struct espace *e, uint64_t va)
{
    if (e == actif) __asm__ volatile("invlpg (%0)" : : "r"(va) : "memory");
}

static uint64_t *entree(struct espace *e, uint64_t va, int cree)
{
    uint64_t *t = e->pml4;
    for (int niveau = 39; niveau > 12; niveau -= 9) {
        uint64_t *x = &t[va >> niveau & 511];
        if (!(*x & P)) {
            void *n = cree ? page_alloue() : NULL;
            if (!n) return NULL;
            *x = (uint64_t)n | P | W | U;
        }
        t = (uint64_t *)(*x & ADR);
    }
    return &t[va >> 12 & 511];
}

static int reprend_cadre(void)
{
    if (!ata_present()) return -1;
    /* aiguille avant : efface "reference" ; aiguille arriere : reprend ce qui n'a pas resservi */
    for (int pas = 0; pas < 3 * NCADRES; pas++) {
        int arriere = aiguille, avant = (arriere + ecartement) % NCADRES;
        aiguille = (arriere + 1) % NCADRES;
        struct cadre *a = &cadres[avant], *c = &cadres[arriere];
        if (a->esp) {
            uint64_t *x = entree(a->esp, a->va, 0);
            if (x && *x & P) { *x &= ~ACC; invalide(a->esp, a->va); }
        }
        if (!c->esp || c->refs != 1) continue;
        uint64_t pa = DEBUT_PAGES + (uint64_t)arriere * PAGE, *x = entree(c->esp, c->va, 0);
        if (!x || !(*x & P) || (*x & ADR) != pa || *x & ACC) continue;
        int s = 0;
        while (s < NECHANGE && echange_pris[s]) s++;
        if (s == NECHANGE || ata_ecrit(SECT_ECHANGE + s * 8, (void *)pa, 8)) return -1;
        echange_pris[s] = 1;
        *x = (uint64_t)s << 12 | ECH | (*x & (W | U | COW));
        invalide(c->esp, c->va);
        c->esp = NULL; c->refs = 0; residentes--;
        page_libere((void *)pa);
        vm_evictions++;
        return 0;
    }
    return -1;
}

static uint64_t nouvelle_page(void)
{
    while (residentes >= limite) if (reprend_cadre()) break;
    void *p = page_alloue();
    while (!p && !reprend_cadre()) p = page_alloue();
    if (!p) return 0;
    cadre_de((uint64_t)p)->refs = 1;
    residentes++;
    return (uint64_t)p;
}
static void rend_page(struct espace *e, uint64_t pa)
{
    struct cadre *c = cadre_de(pa);
    if (c->esp == e) c->esp = NULL;
    if (!--c->refs) { c->esp = NULL; residentes--; page_libere((void *)pa); }
}
static void confie(struct espace *e, uint64_t va, uint64_t pa)
{
    cadre_de(pa)->esp = e; cadre_de(pa)->va = va & ~(uint64_t)(PAGE - 1);
}

struct espace *esp_cree(void)
{
    struct espace *e = calloc(1, sizeof *e);
    uint64_t *pml4 = page_alloue(), *pdpt = page_alloue();
    if (!e || !pml4 || !pdpt) { free(e); if (pml4) page_libere(pml4); if (pdpt) page_libere(pdpt); return NULL; }
    pdpt[0] = pdpt_noyau[0]; pdpt[3] = pdpt_noyau[3];
    pml4[0] = (uint64_t)pdpt | P | W | U;
    e->pml4 = pml4;
    return e;
}
void esp_active(struct espace *e)
{
    static uint64_t cr3_amorce;
    if (!cr3_amorce) __asm__ volatile("mov %%cr3,%0" : "=r"(cr3_amorce));
    actif = e;
    __asm__ volatile("mov %0,%%cr3" : : "r"(e ? (uint64_t)e->pml4 : cr3_amorce) : "memory");
}

/* parcourt toutes les pages utilisateur : f(espace, va, entree) */
static int parcourt(struct espace *e, int (*f)(struct espace *, uint64_t, uint64_t *, void *), void *ctx)
{
    uint64_t *pdpt = (uint64_t *)(e->pml4[0] & ADR);
    if (!(pdpt[1] & P)) return 0;
    uint64_t *pd = (uint64_t *)(pdpt[1] & ADR);
    for (int i = 0; i < 512; i++) {
        if (!(pd[i] & P)) continue;
        uint64_t *pt = (uint64_t *)(pd[i] & ADR);
        for (int j = 0; j < 512; j++)
            if (pt[j] && f(e, UBASE + ((uint64_t)i << 21) + ((uint64_t)j << 12), &pt[j], ctx)) return -1;
    }
    return 0;
}
static int libere_une(struct espace *e, uint64_t va, uint64_t *x, void *ctx)
{
    (void)va; (void)ctx;
    if (*x & P) rend_page(e, *x & ADR);
    else if (*x & ECH) echange_pris[*x >> 12 & (NECHANGE - 1)] = 0;
    *x = 0;
    return 0;
}
void esp_detruit(struct espace *e)
{
    if (!e) return;
    if (e == actif) esp_active(NULL);
    parcourt(e, libere_une, NULL);
    uint64_t *pdpt = (uint64_t *)(e->pml4[0] & ADR);
    if (pdpt[1] & P) {
        uint64_t *pd = (uint64_t *)(pdpt[1] & ADR);
        for (int i = 0; i < 512; i++) if (pd[i] & P) page_libere((void *)(pd[i] & ADR));
        page_libere(pd);
    }
    page_libere(pdpt); page_libere(e->pml4);
    free(e);
}

static int revient(struct espace *e, uint64_t va, uint64_t *x)
{
    int s = (int)(*x >> 12 & (NECHANGE - 1));
    uint64_t pa = nouvelle_page();
    if (!pa || ata_lit(SECT_ECHANGE + s * 8, (void *)pa, 8)) return -1;
    *x = pa | P | (*x & (W | U | COW));
    echange_pris[s] = 0;
    confie(e, va, pa);
    vm_retours++;
    return 0;
}

static int clone_une(struct espace *e, uint64_t va, uint64_t *x, void *ctx)
{
    struct espace *fils = ctx;
    uint64_t *y = entree(fils, va, 1);
    if (!y || (*x & ECH && revient(e, va, x))) return -1;
    if (*x & W) *x = (*x & ~W) | COW;
    *y = *x;
    cadre_de(*x & ADR)->refs++;
    invalide(e, va);
    return 0;
}
struct espace *esp_clone(struct espace *e)
{
    struct espace *f = esp_cree();
    if (!f) return NULL;
    f->tas0 = e->tas0; f->tas = e->tas;
    memcpy(f->regions, e->regions, sizeof f->regions);
    if (parcourt(e, clone_une, f)) { esp_detruit(f); return NULL; }
    return f;
}

void *esp_mappe(struct espace *e, uint64_t va, int ecrivable)
{
    if (va < UBASE || va >= UFIN) return NULL;
    uint64_t *x = entree(e, va, 1);
    if (!x) return NULL;
    if (*x & ECH && revient(e, va, x)) return NULL;
    if (!(*x & P)) {
        uint64_t pa = nouvelle_page();
        if (!pa) return NULL;
        *x = pa | P | U;
        confie(e, va, pa);
    }
    if (ecrivable) *x |= W;
    invalide(e, va);
    return (void *)(*x & ADR);
}

int esp_faute(struct espace *e, uint64_t va, int ecrit)
{
    if (!e || va < UBASE || va >= UFIN) return -1;
    uint64_t *x = entree(e, va, 0);
    if (x && *x & ECH) {
        if (revient(e, va, x)) return -1;
        if (!ecrit || *x & W) return 0;
    }
    if (x && *x & P) {
        if (!ecrit || *x & W) return 0;
        if (!(*x & COW)) return -1;          /* page en lecture seule */
        uint64_t pa = *x & ADR;
        if (cadre_de(pa)->refs > 1) {        /* refs > 1 : l'horloge n'y touche pas pendant la copie */
            uint64_t n = nouvelle_page();
            if (!n) return -1;
            memcpy((void *)n, (void *)pa, PAGE);
            rend_page(e, pa);
            *x = n | P | W | U;
            confie(e, va, n);
            vm_copies++;
        } else {
            *x = (*x & ~COW) | W;
            confie(e, va, pa);
        }
        invalide(e, va);
        return 0;
    }
    /* page absente : permise seulement dans le tas ou la pile */
    struct region *r = esp_region(e, va);
    if (r ? ecrit && !r->ecrit : !((va >= e->tas0 && va < e->tas) || va >= UFIN - UPILE_TAILLE)) return -1;
    if (!esp_mappe(e, va, r ? r->ecrit : 1)) return -1;
    vm_fautes++;
    return 0;
}

struct region *esp_region(struct espace *e, uint64_t va)
{
    for (int i = 0; i < NREGIONS; i++)
        if (e->regions[i].debut && va >= e->regions[i].debut && va < e->regions[i].fin) return &e->regions[i];
    return NULL;
}
void esp_oublie_pages(struct espace *e, uint64_t va, uint64_t fin)
{
    for (; va < fin; va += PAGE) {
        uint64_t *x = entree(e, va, 0);
        if (x && *x) { libere_une(e, va, x, NULL); invalide(e, va); }
    }
}
int esp_deplace(struct espace *e, uint64_t de, uint64_t vers, uint64_t n)
{
    /* les tables d'abord : apres cela plus rien ne peut echouer */
    for (uint64_t o = 0; o < n; o += PAGE) if (!entree(e, vers + o, 1)) return -1;
    for (uint64_t o = 0; o < n; o += PAGE) {
        uint64_t *x = entree(e, de + o, 0), *y = entree(e, vers + o, 0);
        if (!x || !*x) continue;
        *y = *x; *x = 0;
        if (*y & P && cadre_de(*y & ADR)->esp == e) cadre_de(*y & ADR)->va = vers + o;
        invalide(e, de + o); invalide(e, vers + o);
    }
    return 0;
}
int esp_presente(struct espace *e, uint64_t va)
{
    uint64_t *x = entree(e, va, 0);
    if (!x || !(*x & (P | ECH))) return 0;
    return *x & (W | COW) ? 3 : 1;
}

int esp_verifie(struct espace *e, uint64_t va, size_t n, int ecrit)
{
    if (va < UBASE || va >= UFIN || n > UFIN - va) return -1;
    for (uint64_t p = va & ~(uint64_t)(PAGE - 1); p < va + n; p += PAGE)
        if (esp_faute(e, p, ecrit)) return -1;
    return 0;
}
