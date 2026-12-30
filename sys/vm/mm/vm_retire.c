void vm_retire(u64 *pml4, u64 va)
{
    u64 *e = entree(pml4, va, 0);
    if (e && (*e & P)) { page_free(ADR(*e)); *e = 0; }
    else if (e && (*e & ECHANGEE)) { case_libere(*e); *e = 0; }
}
