/* uname, reboot et arret de la machine */
#include "k.h"

long xxx_appel(struct cadre *c)
{
    u64 a = c->rdi, b = c->rsi, d = c->rdx;
    switch (c->rax) {
    case SYS_uname: {
        struct utsname u = { "POSIX-NOYAU", "", "0.1", "pedagogique", "x86_64" };
        strlcpy(u.nodename, nom_machine, sizeof u.nodename);
        return copyout(a, &u, sizeof u);
    }
    case SYS_reboot: {
        if (cur->euid) return -EPERM;
        if (a != REBOOT_MAGIE || b != REBOOT_MAGIE2) return -EINVAL;
        if (d != REBOOT_RELANCE && d != REBOOT_ARRET && d != REBOOT_ETEINT) return -EINVAL;
        disque_sync();
        kprintf("[noyau] %s\n", d == REBOOT_RELANCE ? "redemarrage" : "arret");
        __asm__ volatile("cli");
        if (d == REBOOT_RELANCE) {
            outb(0x64, 0xFE);                  /* le controleur du clavier relance la machine */
            static const struct { u16 n; u64 b; } __attribute__((packed)) vide = { 0, 0 };
            for (volatile int i = 0; i < 1000000; i++) { }
            __asm__ volatile("lidt %0; int3" :: "m"(vide));   /* sinon : faute triple */
        }
        if (d == REBOOT_ETEINT) outw(0x604, 0x2000);
        for (;;) __asm__ volatile("hlt");
    }
    case SYS_arret:
        if (cur->euid) return -EPERM;
        disque_sync();
        kprintf("[noyau] arret\n");
        outw(0x604, 0x2000);            /* extinction ACPI de QEMU */
        for (;;) __asm__ volatile("cli; hlt");
    }
    return -ENOSYS;
}
