/* Ecran texte VGA (80x25) et clavier PS/2, en plus du port serie : de quoi servir depuis un CD.
 * Clavier AZERTY de PC ; les lettres accentuees rendent la lettre sans accent. */
#include "ecran.h"

#define COL 80
#define LIG 25
static volatile uint16_t *const vga = (uint16_t *)0xB8000;
static int x, y, pret;
int clavier_qwerty;

static void curseur(void)
{
    int p = y * COL + x;
    outb(0x3D4, 14); outb(0x3D5, (uint8_t)(p >> 8));
    outb(0x3D4, 15); outb(0x3D5, (uint8_t)p);
}
static void descend(void)
{
    if (++y < LIG) return;
    y = LIG - 1;
    for (int i = 0; i < (LIG - 1) * COL; i++) vga[i] = vga[i + COL];
    for (int i = 0; i < COL; i++) vga[(LIG - 1) * COL + i] = 0x0700 | ' ';
}
void ecran_car(char c)
{
    if (!pret) {                             /* efface ce que le chargeur a laisse */
        for (int i = 0; i < LIG * COL; i++) vga[i] = 0x0700 | ' ';
        pret = 1;
    }
    if (c == '\n') descend();
    else if (c == '\r') x = 0;
    else if (c == '\b') { if (x) x--; }
    else {
        if (x == COL) { x = 0; descend(); }
        vga[y * COL + x++] = (uint16_t)(0x0700 | (uint8_t)(c == '\t' ? ' ' : c));
    }
    curseur();
}

/* codes de touche « jeu 1 », de 0x00 a 0x39 ; 0 : rien */
static const char az_bas[58]  = "\0\033&e\"'(-e_ca)=\b\tazertyuiop^$\n\0qsdfghjklmu\0\0*wxcvbn,;:!\0*\0 ";
static const char az_haut[58] = "\0\0331234567890\0+\b\tAZERTYUIOP\0\0\n\0QSDFGHJKLM%\0\0\0WXCVBN?./\0\0*\0 ";
static const char us_bas[58]  = "\0\0331234567890-=\b\tqwertyuiop[]\n\0asdfghjkl;'`\0\\zxcvbnm,./\0*\0 ";
static const char us_haut[58] = "\0\033!@#$%^&*()_+\b\tQWERTYUIOP{}\n\0ASDFGHJKL:\"~\0|ZXCVBNM<>?\0*\0 ";

static char alt_gr(int code)
{
    switch (code) {
    case 0x03: return '~';  case 0x04: return '#';  case 0x05: return '{';  case 0x06: return '[';
    case 0x07: return '|';  case 0x08: return '`';  case 0x09: return '\\'; case 0x0A: return '^';
    case 0x0B: return '@';  case 0x0C: return ']';  case 0x0D: return '}';
    }
    return 0;
}

int clavier_lit(void)
{
    static int maj, ctrl, altgr, etendu;
    for (;;) {
        uint8_t etat = inb(0x64);
        if (etat == 0xFF || !(etat & 1) || etat & 0x20) return -1;     /* rien, ou la souris */
        int code = inb(0x60), lache = code & 0x80, e = etendu;
        if (code == 0xE0) { etendu = 1; continue; }
        etendu = 0;
        code &= 0x7F;
        if (code == 0x2A || code == 0x36) { if (!e) maj = !lache; continue; }
        if (code == 0x1D) { ctrl = !lache; continue; }
        if (code == 0x38) { if (e) altgr = !lache; continue; }
        if (lache) continue;
        char c = 0;
        if (code == 0x56) c = maj ? '>' : '<';
        else if (e) c = code == 0x35 ? '/' : code == 0x1C ? '\n' : 0;
        else if (altgr && !clavier_qwerty) c = alt_gr(code);
        else if (code < 58) c = (clavier_qwerty ? (maj ? us_haut : us_bas) : (maj ? az_haut : az_bas))[code];
        if (!c) continue;
        if (ctrl) c &= 31;
        return (unsigned char)c;
    }
}
