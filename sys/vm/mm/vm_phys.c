u64 vm_phys(u64 *pml4, u64 va, int ecriture)
{
    u64 *e = entree_presente(pml4, va);
    if (!e || !(*e & P) || (ecriture && !(*e & W))) return 0;
    return (u64)ADR(*e) | (va & (PAGE - 1));
}
/* pour ptrace : l'adresse physique d'un octet ; en ecriture, une page partagee en lecture seule est refusee */
u64 vm_debogue(u64 *pml4, u64 va, int ecriture)
{
    u64 *e = entree_presente(pml4, va);
    if (!e || !(*e & P) || !(*e & U) || (ecriture && (*e & PARTAGE) && !(*e & W))) return 0;
    return (u64)ADR(*e) | (va & (PAGE - 1));
}
