/* copie pour fork : les pages partagees restent communes, les autres sont dupliquees (pas de copie a l'ecriture) */
int vm_copie(u64 *dst, u64 *src)
{
    u64 *spd = ADR(ADR(src[0])[1]);
    for (u64 i = 0; i < 512; i++) if (spd[i] & P) {
        u64 *pt = ADR(spd[i]);
        for (u64 j = 0; j < 512; j++) if (pt[j] & (P | ECHANGEE)) {
            u64 va = USER_BASE + (i << 21) + (j << 12);
            u64 *e = entree(dst, va, 1);
            if (!e) return -ENOMEM;
            if ((pt[j] & P) && (pt[j] & PARTAGE)) { page_ref(ADR(pt[j])); *e = pt[j]; continue; }
            void *p = page_alloc();         /* peut envoyer la page du pere dans l'echange */
            if (!p) return -ENOMEM;
            if (pt[j] & P) memcpy(p, ADR(pt[j]), PAGE);
            else if (bloc_lit(zone + (u32)(pt[j] >> 12) * 8, p, 8)) { page_free(p); return -EIO; }
            *e = (u64)p | P | (pt[j] & (W | U));
            vm_compteurs.copies++;
        }
    }
    return 0;
}
