void panique(const char *m)
{
    __asm__ volatile("cli");
    console_muette = 0;
    kprintf("\n*** PANIQUE du noyau : %s ***\n", m);
    for (;;) __asm__ volatile("hlt");
}
