/* GDT, TSS, IDT, controleurs d'interruption 8259, horloge 8254. */
#include "noyau.h"

struct porte { uint16_t bas, sel; uint8_t ist, type; uint16_t milieu; uint32_t haut, zero; };
struct tss { uint32_t r0; uint64_t rsp0, rsp1, rsp2, r1, ist[7], r2; uint16_t r3, iomap; } __attribute__((packed));
struct desc { uint16_t limite; uint64_t base; } __attribute__((packed));

static struct porte idt[256];
static struct tss tss;
static uint64_t gdt[7];
extern const uint64_t vecteurs[49];
volatile uint64_t tics;
struct wheel roue;

static void porte(int n, uint64_t a, int dpl)
{
    idt[n] = (struct porte){ (uint16_t)a, 0x08, 0, (uint8_t)(0x8E | dpl << 5),
                             (uint16_t)(a >> 16), (uint32_t)(a >> 32), 0 };
}
void trap_pile_noyau(uint64_t sommet) { tss.rsp0 = sommet; }
void trap_irq_active(int irq)
{
    uint16_t p = irq < 8 ? 0x21 : 0xA1;
    outb(p, inb(p) & (uint8_t)~(1 << (irq & 7)));
    if (irq >= 8) outb(0x21, inb(0x21) & (uint8_t)~4);
}
void trap_init(void)
{
    uint64_t b = (uint64_t)&tss;
    gdt[1] = 0x00AF9A000000FFFFull;          /* 0x08 code noyau */
    gdt[2] = 0x00CF92000000FFFFull;          /* 0x10 donnees noyau */
    gdt[3] = 0x00CFF2000000FFFFull;          /* 0x1B donnees utilisateur */
    gdt[4] = 0x00AFFA000000FFFFull;          /* 0x23 code utilisateur */
    gdt[5] = (sizeof tss - 1) | (b & 0xFFFFFF) << 16 | 0x89ull << 40 | (b >> 24 & 0xFF) << 56;
    gdt[6] = b >> 32;
    tss.iomap = sizeof tss;
    struct desc g = { sizeof gdt - 1, (uint64_t)gdt };
    __asm__ volatile("lgdt %0; ltr %w1" : : "m"(g), "r"(0x28));

    for (int i = 0; i < 48; i++) porte(i, vecteurs[i], 0);
    porte(128, vecteurs[48], 3);
    struct desc d = { sizeof idt - 1, (uint64_t)idt };
    __asm__ volatile("lidt %0" : : "m"(d));

    outb(0x20, 0x11); outb(0xA0, 0x11);      /* IRQ 0-15 -> vecteurs 32-47 */
    outb(0x21, 32); outb(0xA1, 40);
    outb(0x21, 4); outb(0xA1, 2);
    outb(0x21, 1); outb(0xA1, 1);
    outb(0x21, 0xFF); outb(0xA1, 0xFF);

    unsigned div = 1193182 / HZ;
    outb(0x43, 0x36); outb(0x40, (uint8_t)div); outb(0x40, (uint8_t)(div >> 8));
    trap_irq_active(0);
    trap_irq_active(4);
    trap_irq_active(1);                      /* clavier */
}
