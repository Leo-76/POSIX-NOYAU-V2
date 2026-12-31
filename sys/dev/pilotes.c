/* Table des pilotes : sondage au demarrage, puis aiguillage des appels sur /dev */
#include "pilote.h"

static const struct pilote *const pilotes[] = { &pilote_pci, &pilote_clavier, &pilote_sata, &pilote_reseau, &pilote_son,
    &pilote_usb, &pilote_souris, &pilote_disque,
    &pilote_serie, &pilote_lp, &pilote_nvme };       /* la souris apres le bus, qui la trouve */
#define NB (sizeof pilotes / sizeof *pilotes)
static u8 present[NB];

void pilotes_init(void)
{
    for (u32 i = 0; i < NB; i++) {
        if (pilotes[i]->sonde()) continue;
        present[i] = !fs_cree(pilotes[i]->chemin, S_IFCHR | pilotes[i]->mode, RDEV_PILOTE + i, NULL);
    }
}

/* un noeud cree par mknod pour un materiel absent ne designe rien */
static const struct pilote *pilote_de(u32 rdev)
{
    u32 i = rdev - RDEV_PILOTE;
    return rdev >= RDEV_PILOTE && i < NB && present[i] ? pilotes[i] : NULL;
}

long pilote_lit(struct file *f, u64 buf, u64 n)
{
    const struct pilote *p = pilote_de(f->ip->rdev);
    return !p ? -ENXIO : p->lit ? p->lit(f, (u8 *)buf, n) : -EINVAL;
}
long pilote_ecrit(struct file *f, u64 buf, u64 n)
{
    const struct pilote *p = pilote_de(f->ip->rdev);
    return !p ? -ENXIO : p->ecrit ? p->ecrit(f, (const u8 *)buf, n) : -EINVAL;
}
long pilote_ioctl(u32 rdev, int req, u64 arg)
{
    const struct pilote *p = pilote_de(rdev);
    return !p ? -ENXIO : p->ioctl ? p->ioctl(req, arg) : -ENOTTY;
}
int pilote_positionnable(u32 rdev)
{
    const struct pilote *p = pilote_de(rdev);
    return p && p->positionnable;
}
