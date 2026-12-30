void vm_droits(u64 *pml4, u64 va, int prot)
{
    u64 *e = entree(pml4, va, 0);
    if (e && (*e & P)) *e = (u64)ADR(*e) | bits(prot, (*e & PARTAGE) != 0) | (*e & EPINGLE);
    else if (e && (*e & ECHANGEE)) *e = (*e & ~(W | U)) | (bits(prot, 0) & (W | U));
}
