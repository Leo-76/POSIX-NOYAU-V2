void vm_detruit(u64 *pml4)
{
    u64 *pdpt = ADR(pml4[0]), *pd = ADR(pdpt[1]);
    for (int i = 0; i < 512; i++) if (pd[i] & P) {
        u64 *pt = ADR(pd[i]);
        for (int j = 0; j < 512; j++) {
            if (pt[j] & P) page_free(ADR(pt[j]));
            else if (pt[j] & ECHANGEE) case_libere(pt[j]);
        }
        page_free(pt);
    }
    page_free(pd); page_free(pdpt); page_free(pml4);
}
