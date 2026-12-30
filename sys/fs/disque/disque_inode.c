#define NDISQUE NDISQUE_MAX
#define BLOC_CARTE 1
#define NB_CARTE 2                      /* 65536 blocs : 256 Mo au plus */
#define BLOC_INODES (BLOC_CARTE + NB_CARTE)
#define NB_INODES_BLOCS 4
#define BLOC_DONNEES (BLOC_INODES + NB_INODES_BLOCS)
struct super { char magie[8]; u32 blocs, base, echange; };   /* echange : blocs apres les fichiers */
struct inode_disque { u32 mode, uid, gid, nlink, rdev, indirect; u64 size; time_t atime, mtime, ctime; u32 reserve[2]; };
_Static_assert(sizeof(struct inode_disque) * NDISQUE <= NB_INODES_BLOCS * PAGE, "table des inodes");

static u32 nblocs;
static u8 *carte[NB_CARTE];
static struct inode_disque *table;       /* NB_INODES_BLOCS pages contigues en memoire statique */
static u8 table_mem[NB_INODES_BLOCS * PAGE] __attribute__((aligned(PAGE)));
static u32 *indirects[NDISQUE];

static int lit(u32 b, void *d) { return bloc_lit(b * 8, d, 8); }
static int ecrit(u32 b, const void *s) { return bloc_ecrit(b * 8, s, 8); }
static void marque(u32 b, int pris)
{
    u8 *c = carte[b / 32768];
    if (pris) c[b % 32768 / 8] |= 1 << (b % 8); else c[b % 32768 / 8] &= ~(1 << (b % 8));
    ecrit(BLOC_CARTE + b / 32768, c);
}
static u32 bloc_libre(void)
{
    for (u32 b = BLOC_DONNEES; b < nblocs; b++) if (!(carte[b / 32768][b % 32768 / 8] & (1 << (b % 8)))) { marque(b, 1); return b; }
    return 0;
}
static int numero(struct inode *ip) { return (int)ip->ino - 1 - NRAM; }
static void ecrit_entree(int n) { u32 p = n * sizeof *table / PAGE; ecrit(BLOC_INODES + p, table_mem + p * PAGE); }
/* reporte l'inode memoire sur le disque */
void disque_inode(struct inode *ip)
{
    if (!ip->disque) return;
    int n = numero(ip);
    struct inode_disque *d = &table[n];
    if (!ip->utilise) {
        if (d->indirect) marque(d->indirect, 0);
        if (indirects[n]) page_free(indirects[n]), indirects[n] = NULL;
        memset(d, 0, sizeof *d);
    } else {
        d->mode = ip->mode; d->uid = ip->uid; d->gid = ip->gid; d->nlink = ip->nlink; d->rdev = ip->rdev;
        d->size = ip->size; d->atime = ip->atime; d->mtime = ip->mtime; d->ctime = ip->ctime;
    }
    ecrit_entree(n);
}
