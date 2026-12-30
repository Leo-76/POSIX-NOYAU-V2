/* reecrit tout ce qui est en memoire : les projections partagees ecrivent sans passer par write */
void disque_sync(void)
{
    if (!nblocs) return;
    for (int n = 0; n < NDISQUE; n++) {
        struct inode *ip = inode_numero(NRAM + n + 1);
        if (!ip->utilise || !ip->disque) continue;
        if (ip->pages && S_ISREG(ip->mode)) for (u64 p = 0; p < 512 && p * PAGE < ip->size; p++) if (ip->pages[0] && ((u64 *)ip->pages[0])[p]) disque_ecrit(ip, p, (void *)((u64 *)ip->pages[0])[p]);
        disque_inode(ip);
    }
    bloc_vide_cache();
}
