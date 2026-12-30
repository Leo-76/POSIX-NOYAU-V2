static u64 bits(int prot, int partage) { return P | (prot ? U : 0) | ((prot & PROT_WRITE) ? W : 0) | (partage ? PARTAGE : 0); }
/* projette la page physique phys, dont l'appelant cede une reference */
int vm_pose(u64 *pml4, u64 va, u64 phys, int prot, int partage)
{
    u64 *e = entree(pml4, va, 1);
    if (!e) return -ENOMEM;
    if (*e & P) page_free(ADR(*e));
    else if (*e & ECHANGEE) case_libere(*e);
    *e = phys | bits(prot, partage);
    return 0;
}
