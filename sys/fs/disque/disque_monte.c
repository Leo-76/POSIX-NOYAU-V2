static int formate(u32 blocs)
{
    u8 *z = page_alloc();
    if (!z) return -ENOMEM;
    u32 echange = blocs >= 4096 ? blocs / 4 : 0;       /* a partir de 16 Mo : le quart, 64 Mo au plus */
    if (echange > 16384) echange = 16384;
    blocs -= echange;
    for (u32 b = 0; b < BLOC_DONNEES; b++) if (ecrit(b, z)) return -EIO;
    for (u32 b = 0; b < BLOC_DONNEES; b++) carte[0][b / 8] |= 1 << (b % 8);
    ecrit(BLOC_CARTE, carte[0]);
    nblocs = blocs;
    /* racine : . et .. ; le .. reel est traite au montage */
    struct inode *r = inode_numero(NRAM + 1);
    r->utilise = 1; r->disque = 1; r->ino = NRAM + 1; r->mode = S_IFDIR | 0755;
    r->atime = r->mtime = r->ctime = maintenant();
    disque_inode(r);
    if (dir_ajoute(r, ".", r) || dir_ajoute(r, "..", r)) return -EIO;
    struct super *s = (struct super *)z;
    memcpy(s->magie, "OSPFS01", 8); s->blocs = blocs; s->base = NRAM; s->echange = echange;
    int e = ecrit(0, z);
    bloc_vide_cache();
    page_free(z);
    if (!e && echange) echange_init(blocs * 8, echange);
    return e;
}
/* rend la racine du disque, ou NULL (pas de disque, ou contenu etranger laisse intact) */
struct inode *disque_monte(void)
{
    u32 secteurs = bloc_init();
    if (!secteurs) return NULL;
    u32 blocs = secteurs / 8;
    if (blocs > NB_CARTE * 32768) blocs = NB_CARTE * 32768;
    if (blocs < BLOC_DONNEES + 8) return NULL;
    u8 *b0 = page_alloc();
    table = (struct inode_disque *)table_mem;
    for (int i = 0; i < NB_CARTE; i++) if (!carte[i]) carte[i] = page_alloc();
    if (!b0 || !carte[1] || lit(0, b0)) return NULL;
    struct super *s = (struct super *)b0;
    if (memcmp(s->magie, "OSPFS01", 8)) {
        /* vierge : tout le premier Mo est nul (certains systemes de fichiers laissent libre le premier bloc) */
        for (u32 b = 0; b < 256; b++) {
            if (b && lit(b, b0)) return NULL;
            for (u64 i = 0; i < PAGE; i++) if (b0[i]) { kprintf("[noyau] disque : contenu inconnu, laisse intact\n"); return NULL; }
        }
        if (formate(blocs)) { nblocs = 0; return NULL; }
        kprintf("[noyau] disque vierge formate (%u Mo), monte sur /disque\n", blocs / 256);
        return inode_numero(NRAM + 1);
    }
    if (s->base != NRAM || s->blocs > blocs) { kprintf("[noyau] disque : format incompatible, laisse intact\n"); return NULL; }
    nblocs = s->blocs;
    if (s->echange && s->echange <= secteurs / 8 - s->blocs) echange_init(s->blocs * 8, s->echange);
    for (int i = 0; i < NB_CARTE; i++) lit(BLOC_CARTE + i, carte[i]);
    for (int i = 0; i < NB_INODES_BLOCS; i++) lit(BLOC_INODES + i, table_mem + i * PAGE);
    for (int n = 0; n < NDISQUE; n++) {
        struct inode_disque *d = &table[n];
        if (!d->mode) continue;
        if (d->indirect && d->indirect < nblocs && (indirects[n] = page_alloc())) lit(d->indirect, indirects[n]);
        struct inode *ip = inode_numero(NRAM + n + 1);
        ip->utilise = 1; ip->disque = 1; ip->ino = NRAM + n + 1; ip->mode = d->mode; ip->uid = d->uid; ip->gid = d->gid;
        ip->nlink = d->nlink; ip->rdev = d->rdev; ip->size = d->size; ip->atime = d->atime; ip->mtime = d->mtime; ip->ctime = d->ctime;
        if (!ip->nlink) { inode_tronque(ip, 0); ip->utilise = 0; disque_inode(ip); }   /* supprime mais encore ouvert a la coupure */
    }
    kprintf("[noyau] disque monte sur /disque (%u Mo)\n", nblocs / 256);
    return inode_numero(NRAM + 1);
}

/* oublie le disque : tout est deja ecrit, il ne reste qu'a rendre la memoire */
void disque_demonte(void)
{
    disque_sync();
    for (int n = 0; n < NDISQUE; n++) {
        struct inode *ip = inode_numero(NRAM + n + 1);
        if (ip->pages) {
            for (int p = 0; p < 512; p++) if (ip->pages[p]) page_free((void *)ip->pages[p]);
            page_free(ip->pages);
        }
        if (indirects[n]) page_free(indirects[n]), indirects[n] = NULL;
        memset(ip, 0, sizeof *ip);
    }
    nblocs = 0;
}
