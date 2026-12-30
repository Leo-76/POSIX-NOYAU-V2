/* toute adresse passee par un programme est verifiee page par page avant usage */
int user_ok(u64 va, u64 n, int ecriture)
{
    if (va < USER_BASE || va >= USER_TOP || n > USER_TOP - va) return 0;
    for (u64 a = va & ~(PAGE - 1); a < va + n; a += PAGE)
    {
        u64 *e = entree_presente(cur->pml4, a);
        if ((!e || !(*e & P) || (ecriture && !(*e & W))) && faute_page(a, ecriture) == 1) e = entree(cur->pml4, a, 0);
        if (!e || !(*e & P) || !(*e & U) || (ecriture && !(*e & W))) return 0;
    }
    return 1;
}
