static u64 *entree(u64 *pml4, u64 va, int cree)
{
    if (va < USER_BASE || va >= USER_TOP) return NULL;
    u64 *pdpt = ADR(pml4[0]), *pd = ADR(pdpt[1]);
    u64 i = (va >> 21) & 511;
    if (!(pd[i] & P)) {
        if (!cree) return NULL;
        u64 *pt = page_alloc();
        if (!pt) return NULL;
        pd[i] = (u64)pt | P | W | U;
    }
    return ADR(pd[i]) + ((va >> 12) & 511);
}
static u64 *entree_presente(u64 *pml4, u64 va);
/* garantit une page utilisateur a l'adresse va ; ne retire jamais un droit d'ecriture */
int vm_map(u64 *pml4, u64 va, int ecriture)
{
    u64 *e = entree(pml4, va, 1);
    if (!e) return -ENOMEM;
    if (!(*e & P) && (*e & (1UL << 10)) && !entree_presente(pml4, va)) return -ENOMEM;
    if (!(*e & P)) {
        void *p = page_alloc();
        if (!p) return -ENOMEM;
        *e = (u64)p | P | U;
    }
    if (ecriture) *e |= W;
    return 0;
}
