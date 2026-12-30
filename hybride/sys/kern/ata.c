/* Disque IDE primaire maitre, LBA28, en attente active (PIO). */
#include "mem.h"
static int etat = -1;
int ata_interdit;

static int attend(int drq)
{
    for (int i = 0; i < 10000000; i++) {
        uint8_t s = inb(0x1F7);
        if (s & 0x80) continue;
        if (s & 0x21) return -1;
        if (!drq || s & 8) return 0;
    }
    return -1;
}
int ata_present(void)
{
    if (ata_interdit) return 0;
    if (etat < 0) {
        outb(0x3F6, 2);                      /* pas d'interruption */
        outb(0x1F6, 0xE0);
        for (int i = 2; i <= 5; i++) outb(0x1F0 + i, 0);
        outb(0x1F7, 0xEC);                   /* IDENTIFY */
        uint8_t s = inb(0x1F7);
        etat = s && s != 0xFF && !attend(1);
        if (etat) for (int i = 0; i < 256; i++) (void)inw(0x1F0);
    }
    return etat;
}
static int commande(uint32_t lba, int n, uint8_t c)
{
    if (!ata_present() || attend(0)) return -1;
    outb(0x1F6, 0xE0 | (lba >> 24 & 15));
    outb(0x1F2, (uint8_t)n);
    outb(0x1F3, (uint8_t)lba); outb(0x1F4, (uint8_t)(lba >> 8)); outb(0x1F5, (uint8_t)(lba >> 16));
    outb(0x1F7, c);
    return 0;
}
int ata_lit(uint32_t lba, void *d, int n)
{
    uint16_t *p = d;
    if (commande(lba, n, 0x20)) return -1;
    while (n--) {
        if (attend(1)) return -1;
        for (int i = 0; i < 256; i++) *p++ = inw(0x1F0);
    }
    return 0;
}
int ata_ecrit(uint32_t lba, const void *s, int n)
{
    const uint16_t *p = s;
    if (commande(lba, n, 0x30)) return -1;
    while (n--) {
        if (attend(1)) return -1;
        for (int i = 0; i < 256; i++) outw(0x1F0, *p++);
    }
    return attend(0);
}
