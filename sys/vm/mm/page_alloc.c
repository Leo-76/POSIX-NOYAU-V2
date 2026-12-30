void *page_alloc(void)
{
    int n = buddy_alloc(&pages, 0);
    if (n < 0 && !echange_evince(RESERVE_ECHANGE)) n = buddy_alloc(&pages, 0);
    if (n < 0) return NULL;
    void *p = (void *)((u64)n * PAGE);
    n_libres--;
    memset(p, 0, PAGE);
    refs[(u64)p / PAGE] = 1;
    vm_compteurs.donnees++;
    return p;
}
