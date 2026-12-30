/* Port serie absent (pas de COM1 : Parallels, VirtualBox, PC) : toute lecture rend 0xFF, "octet recu" compris */
static int serie;
static void serie_putc(u8 c)
{
    if (!serie) return;
    for (int i = 0; i < 100000 && !(inb(COM + 5) & 0x20); i++) { }
    outb(COM, c);
}
/* sans traduction : la sortie des programmes, traitee selon c_oflag (voir emet) */
static void console_brut(u8 c) { serie_putc(c); vga_putc(c); }
/* les messages du noyau : toujours sur le port serie (et dans dmesg), a l'ecran sauf si console_muette */
int console_muette;
void console_putc(char c)
{
    if (c == '\n') { serie_putc('\r'); if (!console_muette) vga_putc('\r'); }
    serie_putc(c);
    if (!console_muette) vga_putc(c);
}
