/* Port serie COM1 (console) et printf du noyau. */
#include "noyau.h"
#include "ecran.h"
#include <format.h>
#define COM 0x3F8
int errno;                                   /* demande par les fonctions px_ */

void console_init(void)
{
    outb(COM + 1, 0); outb(COM + 3, 0x80); outb(COM, 1); outb(COM + 1, 0);
    outb(COM + 3, 3); outb(COM + 2, 0xC7); outb(COM + 4, 0x0B);
    outb(COM + 1, 1);                        /* interruption a la reception */
}
void serie_car(char c) { while (!(inb(COM + 5) & 0x20)) ; outb(COM, (uint8_t)c); ecran_car(c); }
void serie_ecrit(const char *s, size_t n) { while (n--) serie_car(*s++); }
int serie_lit(void) { return inb(COM + 5) & 1 ? inb(COM) : clavier_lit(); }

struct tampon_sortie { char *d; size_t max, n; };
static void met(void *ctx, char c)
{
    struct tampon_sortie *t = ctx;
    if (!t->d) { if (c == '\n') serie_car('\r'); serie_car(c); }
    else if (t->n + 1 < t->max) t->d[t->n] = c;
    t->n++;
}
void kprintf(const char *f, ...)
{
    struct tampon_sortie t = {0, 0, 0}; va_list ap;
    va_start(ap, f); formate(met, &t, f, ap); va_end(ap);
}
int ksnprintf(char *d, size_t max, const char *f, ...)
{
    struct tampon_sortie t = {d, max, 0}; va_list ap;
    va_start(ap, f); formate(met, &t, f, ap); va_end(ap);
    if (max) d[t.n < max ? t.n : max - 1] = 0;
    return (int)t.n;
}
_Noreturn void eteindre(int code)
{
    outb(0xF4, (uint8_t)code);              /* isa-debug-exit, s'il est present */
    outw(0x604, 0x2000);                    /* arret ACPI de la machine "pc" de QEMU */
    for (;;) __asm__ volatile("cli; hlt");
}
_Noreturn void panique(const char *f, ...)
{
    struct tampon_sortie t = {0, 0, 0}; va_list ap;
    __asm__ volatile("cli");
    kprintf("\nPANIQUE : ");
    va_start(ap, f); formate(met, &t, f, ap); va_end(ap);
    kprintf("\n");
    eteindre(1);
}
