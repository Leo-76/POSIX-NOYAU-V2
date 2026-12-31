/* Controleur USB 3 (xHCI) : claviers et souris branches sur un port de la machine, en protocole
   "boot" HID. Sans interruption : l'anneau des evenements est lu a chaque tic d'horloge.
   Limites : pas de concentrateur, et seuls les appareils presents au demarrage sont reconnus. */
#include "pilote.h"

#define NANNEAU 16              /* descripteurs par anneau, dont le lien de retour */
#define NAPPAREILS 8
#define NCONTROLEURS 4

struct trb { u32 p0, p1, statut, commande; };
struct anneau { struct trb *t; u32 i, cycle; };
struct appareil {
    struct controleur *c;
    int slot, port, vitesse, type;          /* type : 1 clavier, 2 souris */
    u16 vendeur, produit;
    int dci;                                /* rang du point d'entree par interruption */
    struct anneau ep0, entree;
    u8 *rapport, *tampon;
    u16 taille;
};

/* un par controleur xHCI : les cartes meres en ont souvent plusieurs */
struct controleur {
    volatile u8 *cap, *op, *run;
    volatile u32 *cloches;
    struct anneau commandes;
    struct trb *evenements;
    u32 ev_i, ev_cycle, contexte, ports;
    u64 *dcbaa;
};
static struct controleur controleurs[NCONTROLEURS], *x;      /* x : celui qu'on fait travailler */
static int ncontroleurs;
static u8 *entree_ctx;
static struct appareil appareils[NAPPAREILS];
static int nb;

static u32 r32(volatile u8 *b, u32 o) { return *(volatile u32 *)(b + o); }
static void w32(volatile u8 *b, u32 o, u32 v) { *(volatile u32 *)(b + o) = v; }
static void w64(volatile u8 *b, u32 o, u64 v) { w32(b, o, (u32)v); w32(b, o + 4, v >> 32); }
static void attente(u32 us) { while (us--) inb(0x80); }              /* environ 1 us par lecture */
static int attend_bits(volatile u8 *b, u32 o, u32 masque, u32 voulu)
{
    for (u32 i = 0; i < 1000000; i++) {
        if ((r32(b, o) & masque) == voulu) return 0;
        attente(1);
    }
    return -1;
}

/* ---------- anneaux ---------- */
static int anneau_neuf(struct anneau *a)
{
    a->t = page_alloc(); a->i = 0; a->cycle = 1;
    return a->t ? 0 : -1;
}
static void pousse(struct anneau *a, u64 p, u32 statut, u32 commande)
{
    struct trb *t = &a->t[a->i];
    t->p0 = (u32)p; t->p1 = p >> 32; t->statut = statut;
    barriere();
    t->commande = (commande & ~1u) | a->cycle;
    if (++a->i == NANNEAU - 1) {                /* lien vers le debut, en inversant le cycle */
        struct trb *l = &a->t[a->i];
        l->p0 = (u32)(u64)a->t; l->p1 = (u64)a->t >> 32; l->statut = 0;
        barriere();
        l->commande = 6u << 10 | 2 | a->cycle;
        a->i = 0; a->cycle ^= 1;
    }
    barriere();
}
static int evenement(struct trb *e)
{
    volatile struct trb *t = &x->evenements[x->ev_i];
    if ((t->commande & 1) != x->ev_cycle) return 0;
    barriere();
    e->p0 = t->p0; e->p1 = t->p1; e->statut = t->statut; e->commande = t->commande;
    if (++x->ev_i == PAGE / sizeof(struct trb)) x->ev_i = 0, x->ev_cycle ^= 1;
    w64(x->run, 0x38, (u64)&x->evenements[x->ev_i] | 8);
    return 1;
}
/* attend l'evenement d'un type (33 : commande finie, 32 : transfert) ; rend son code, ou -1 */
static int attend_evenement(u32 type, struct trb *e)
{
    for (u32 i = 0; i < 500000; i++) {
        while (evenement(e)) if ((e->commande >> 10 & 63) == type) return e->statut >> 24;
        attente(1);
    }
    return -1;
}
static int commande(u64 p, u32 cmd, int *slot)
{
    struct trb e;
    pousse(&x->commandes, p, 0, cmd);
    barriere();
    x->cloches[0] = 0;
    int code = attend_evenement(33, &e);
    if (slot) *slot = e.commande >> 24;
    return code == 1 ? 0 : -1;
}

/* transfert de controle sur le point zero ; les donnees entrent dans d->tampon */
static int controle(struct appareil *d, u8 type, u8 requete, u16 valeur, u16 index, u16 longueur)
{
    u64 demande = type | (u64)requete << 8 | (u64)valeur << 16 | (u64)index << 32 | (u64)longueur << 48;
    int lecture = type & 0x80;
    pousse(&d->ep0, demande, 8, 2u << 10 | 1u << 6 | (longueur ? (lecture ? 3u : 2u) : 0) << 16);
    if (longueur) pousse(&d->ep0, (u64)d->tampon, longueur, 3u << 10 | (lecture ? 1u << 16 : 0));
    pousse(&d->ep0, 0, 0, 4u << 10 | 1u << 5 | (longueur && lecture ? 0 : 1u << 16));
    x->cloches[d->slot] = 1;
    struct trb e;
    for (;;) {
        int code = attend_evenement(32, &e);
        if (code != 1 && code != 13) return -1;          /* 13 : paquet court, admis */
        if (code == 1) return 0;
    }
}

/* contexte d'entree : rang 0 controle, 1 emplacement, 1 + dci point d'entree */
static u32 *ctx(u8 *base, int rang) { return (u32 *)(base + rang * x->contexte); }
static void point_ctx(u32 *c, u32 type, u32 paquet, u32 intervalle, const struct anneau *a)
{
    c[0] = intervalle << 16;
    c[1] = paquet << 16 | type << 3 | 3 << 1;            /* trois essais */
    c[2] = (u32)(u64)a->t | 1; c[3] = (u64)a->t >> 32;
    c[4] = paquet;
}

static int prepare(struct appareil *d)
{
    u8 *sortie = page_alloc();
    d->tampon = page_alloc(); d->rapport = page_alloc();
    if (!sortie || !d->tampon || !d->rapport || anneau_neuf(&d->ep0) || anneau_neuf(&d->entree)) return -1;
    if (commande(0, 9u << 10, &d->slot) || d->slot < 1 || d->slot > NAPPAREILS * 2) return -1;
    x->dcbaa[d->slot] = (u64)sortie;

    u32 paquet = d->vitesse >= 4 ? 512 : d->vitesse == 3 ? 64 : 8;
    memset(entree_ctx, 0, PAGE);
    ctx(entree_ctx, 0)[1] = 3;                            /* emplacement et point zero */
    ctx(entree_ctx, 1)[0] = 1u << 27 | (u32)d->vitesse << 20;
    ctx(entree_ctx, 1)[1] = (u32)d->port << 16;
    point_ctx(ctx(entree_ctx, 2), 4, paquet, 0, &d->ep0);
    if (commande((u64)entree_ctx, 11u << 10 | (u32)d->slot << 24, NULL)) return -1;
    attente(2000);

    if (controle(d, 0x80, 6, 0x0100, 0, 8)) return -1;    /* descripteur d'appareil */
    if (d->vitesse == 1 && d->tampon[7] != paquet) {      /* pleine vitesse : taille de paquet annoncee */
        memset(entree_ctx, 0, PAGE);
        ctx(entree_ctx, 0)[1] = 2;                        /* seulement le point zero */
        point_ctx(ctx(entree_ctx, 2), 4, d->tampon[7], 0, &d->ep0);
        if (commande((u64)entree_ctx, 13u << 10 | (u32)d->slot << 24, NULL)) return -1;
    }
    if (controle(d, 0x80, 6, 0x0100, 0, 18)) return -1;
    d->vendeur = d->tampon[8] | d->tampon[9] << 8;
    d->produit = d->tampon[10] | d->tampon[11] << 8;

    if (controle(d, 0x80, 6, 0x0200, 0, 9)) return -1;    /* configuration, puis tout son contenu */
    u32 total = d->tampon[2] | d->tampon[3] << 8;
    if (total > 1024) total = 1024;
    if (controle(d, 0x80, 6, 0x0200, 0, total)) return -1;
    u8 config = d->tampon[5], interface = 0, intervalle = 0, adresse = 0;
    for (u32 i = 0; i + 2 <= total && d->tampon[i] >= 2 && i + d->tampon[i] <= total; i += d->tampon[i]) {
        u8 *x = d->tampon + i;
        if (x[1] == 4 && x[0] >= 9 && !adresse) {         /* interface HID, protocole boot */
            d->type = x[5] == 3 && x[6] == 1 && (x[7] == 1 || x[7] == 2) ? x[7] : 0;
            interface = x[2];
        } else if (x[1] == 5 && x[0] >= 7 && d->type && !adresse && x[2] & 0x80 && (x[3] & 3) == 3) {
            adresse = x[2]; d->taille = (x[4] | x[5] << 8) & 0x7FF; intervalle = x[6];
        }
    }
    if (!adresse || !d->taille || d->taille > 64) return -1;
    d->dci = (adresse & 15) * 2 + 1;

    u32 exposant = 3;                                     /* intervalle en unites de 125 us, puissance de 2 */
    if (d->vitesse >= 3) exposant = intervalle > 16 ? 15 : intervalle ? intervalle - 1 : 0;
    else while (exposant < 10 && 1u << (exposant + 1) <= intervalle * 8u) exposant++;
    if (controle(d, 0x00, 9, config, 0, 0)) return -1;            /* SET_CONFIGURATION */
    controle(d, 0x21, 11, 0, interface, 0);                       /* SET_PROTOCOL : boot */
    if (d->type == 1) controle(d, 0x21, 10, 0, interface, 0);     /* SET_IDLE : seulement les changements */

    memset(entree_ctx, 0, PAGE);
    ctx(entree_ctx, 0)[1] = 1 | 1u << d->dci;
    ctx(entree_ctx, 1)[0] = (u32)d->dci << 27 | (u32)d->vitesse << 20;
    ctx(entree_ctx, 1)[1] = (u32)d->port << 16;
    point_ctx(ctx(entree_ctx, d->dci + 1), 7, d->taille, exposant, &d->entree);
    return commande((u64)entree_ctx, 12u << 10 | (u32)d->slot << 24, NULL);
}

static void demande_rapport(struct appareil *d)
{
    x = d->c;
    pousse(&d->entree, (u64)d->rapport, d->taille, 1u << 10 | 1u << 5);
    x->cloches[d->slot] = d->dci;
}

/* ---------- clavier : usages HID vers les codes du clavier PS/2 ---------- */
static const u8 codes[0x66] = {
    [0x04] = 0x1E, 0x30, 0x2E, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32,   /* a a m */
    0x31, 0x18, 0x19, 0x10, 0x13, 0x1F, 0x14, 0x16, 0x2F, 0x11, 0x2D, 0x15, 0x2C,          /* n a z */
    0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B,                            /* 1 a 0 */
    0x1C, 0x01, 0x0E, 0x0F, 0x39, 0x0C, 0x0D, 0x1A, 0x1B, 0x2B, 0x2B, 0x27, 0x28, 0x29,
    0x33, 0x34, 0x35, 0x3A,
    0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x43, 0x44, 0x57, 0x58,                /* F1 a F12 */
    [0x49] = 0x52, 0x47, 0x49, 0x53, 0x4F, 0x51, 0x4D, 0x4B, 0x50, 0x48,                   /* etendues */
    [0x54] = 0x35, 0x37, 0x4A, 0x4E, 0x1C, 0x4F, 0x50, 0x51, 0x4B, 0x4C, 0x4D, 0x47, 0x48, 0x49, 0x52, 0x53,
    [0x64] = 0x56
};
static u8 avant[8], repetee;
static u64 prochaine;

static void frappe(u8 usage, int relache)
{
    if (usage >= sizeof codes || !codes[usage]) return;
    if ((usage >= 0x49 && usage <= 0x52) || usage == 0x54 || usage == 0x58) clavier_code(0xE0);
    clavier_code(codes[usage] | (relache ? 0x80 : 0));
}
static int presente(const u8 *r, u8 usage)
{
    for (int i = 2; i < 8; i++) if (r[i] == usage) return 1;
    return 0;
}
static void clavier_rapport(const u8 *r)
{
    if (r[2] == 1) return;                                /* trop de touches a la fois */
    /* Ctrl, Maj, Alt : bits 0 a 7 du premier octet, gauche puis droite */
    static const u8 mod[8] = { 0x1D, 0x2A, 0, 0x38, 0x1D, 0x36, 0, 0x38 };
    for (int b = 0; b < 8; b++) {
        if (!mod[b] || !((r[0] ^ avant[0]) & 1 << b)) continue;
        if (b >= 4) clavier_code(0xE0);
        clavier_code(mod[b] | (r[0] & 1 << b ? 0 : 0x80));
    }
    for (int i = 2; i < 8; i++)
        if (avant[i] && !presente(r, avant[i])) {
            frappe(avant[i], 1);
            if (avant[i] == repetee) repetee = 0;
        }
    for (int i = 2; i < 8; i++)
        if (r[i] && !presente(avant, r[i])) {
            frappe(r[i], 0);
            repetee = r[i]; prochaine = tics + HZ / 2;    /* la repetition est a la charge du pilote */
        }
    memcpy(avant, r, 8);
}

/* ---------- souris : /dev/souris rend des lignes "dx dy boutons" ---------- */
#define FILE_SOURIS 64
static struct { int dx, dy, boutons; } mouvements[FILE_SOURIS];
static u32 lus, ecrits;

static void souris_rapport(const u8 *r, u32 n)
{
    if (n < 3 || ecrits - lus == FILE_SOURIS) return;
    mouvements[ecrits % FILE_SOURIS].boutons = r[0] & 7;
    mouvements[ecrits % FILE_SOURIS].dx = (signed char)r[1];
    mouvements[ecrits % FILE_SOURIS].dy = (signed char)r[2];
    ecrits++;
    reveiller(mouvements);
}

void usb_minuteur(void)
{
    struct trb e;
    if (!nb) return;
    for (int k = 0; k < ncontroleurs; k++) {
        x = &controleurs[k];
        while (evenement(&e)) {
            if ((e.commande >> 10 & 63) != 32) continue;
            for (int i = 0; i < nb; i++) {
                struct appareil *d = &appareils[i];
                if (d->c != x || d->slot != (int)(e.commande >> 24) || d->dci != (int)(e.commande >> 16 & 31)) continue;
                u32 code = e.statut >> 24, recu = d->taille - (e.statut & 0xFFFFFF);
                if (code != 1 && code != 13) break;       /* erreur ou debranche : on n'insiste pas */
                if (d->type == 1 && recu >= 8) clavier_rapport(d->rapport);
                else if (d->type == 2) souris_rapport(d->rapport, recu);
                demande_rapport(d);
            }
        }
    }
    if (repetee && tics >= prochaine) {
        frappe(repetee, 0);
        prochaine = tics + HZ / 25;
    }
}

/* ---------- mise en route ---------- */
static int a_passer;                    /* controleurs deja pris */
static int choix(const struct pci *p) { return p->classe == 0x0C0330 && !a_passer--; }

/* le micrologiciel garde le controleur (clavier USB vu comme PS/2) tant qu'on ne le reclame pas */
static void reprend_au_micrologiciel(u32 hcc)
{
    for (u32 o = (hcc >> 16) * 4, i = 0; o && i < 64; i++) {
        u32 v = r32(x->cap, o);
        if ((v & 0xFF) == 1) {
            w32(x->cap, o, v | 1u << 24);
            attend_bits(x->cap, o, 1u << 16, 0);
            w32(x->cap, o + 4, r32(x->cap, o + 4) & ~0x1FFFu);  /* plus d'interruption pour lui */
        }
        o = v >> 8 & 0xFF ? o + (v >> 8 & 0xFF) * 4 : 0;
    }
}

static void port(int n)
{
    u32 reg = 0x400 + 0x10 * (n - 1), v = r32(x->op, reg);
    if (!(v & 1) || nb == NAPPAREILS) return;
    if (!(v & 2)) {                                       /* USB 2 : il faut remettre le port a zero */
        w32(x->op, reg, (v & 0x0E00C3E0) | 1u << 4);
        if (attend_bits(x->op, reg, 1u << 21, 1u << 21)) return;
        w32(x->op, reg, (r32(x->op, reg) & 0x0E00C3E0) | 1u << 21);
        attente(10000);
        v = r32(x->op, reg);
        if (!(v & 2)) return;
    }
    struct appareil *d = &appareils[nb];
    memset(d, 0, sizeof *d);
    d->c = x; d->port = n; d->vitesse = v >> 10 & 15;
    if (!prepare(d)) nb++;
}

static int demarre(const struct pci *pp)
{
    struct pci p = *pp;
    pci_active(&p);
    u64 base = pci_lit(&p, 0x10) & ~0xFu;
    if ((pci_lit(&p, 0x10) & 6) == 4) base |= (u64)pci_lit(&p, 0x14) << 32;
    x->cap = mmio(base, 0x10000);
    if (!x->cap) return -ENODEV;
    x->op = x->cap + (r32(x->cap, 0) & 0xFF);
    x->run = x->cap + (r32(x->cap, 0x18) & ~0x1Fu);
    x->cloches = (volatile u32 *)(x->cap + (r32(x->cap, 0x14) & ~3u));
    u32 hcs1 = r32(x->cap, 4), hcs2 = r32(x->cap, 8), hcc = r32(x->cap, 0x10);
    x->contexte = hcc & 4 ? 64 : 32;
    x->ports = hcs1 >> 24;
    x->ev_cycle = 1;
    reprend_au_micrologiciel(hcc);

    w32(x->op, 0, r32(x->op, 0) & ~1u);                         /* arret */
    if (attend_bits(x->op, 4, 1, 1)) return -ENODEV;
    w32(x->op, 0, 2);                                        /* remise a zero */
    if (attend_bits(x->op, 0, 2, 0) || attend_bits(x->op, 4, 1u << 11, 0)) return -ENODEV;

    x->dcbaa = page_alloc(); x->evenements = page_alloc();
    if (!entree_ctx) entree_ctx = page_alloc();
    u64 *table = page_alloc();
    if (!x->dcbaa || !entree_ctx || !x->evenements || !table || anneau_neuf(&x->commandes)) return -ENOMEM;
    w32(x->op, 0x38, NAPPAREILS * 2);                        /* emplacements utilises */
    u32 brouillons = (hcs2 >> 27 & 31) | (hcs2 >> 21 & 31) << 5;
    if (brouillons) {                                     /* pages de travail reclamees par la puce */
        u64 *liste = page_alloc();
        if (!liste || brouillons > PAGE / 8) return -ENOMEM;
        for (u32 i = 0; i < brouillons; i++) if (!(liste[i] = (u64)page_alloc())) return -ENOMEM;
        x->dcbaa[0] = (u64)liste;
    }
    w64(x->op, 0x30, (u64)x->dcbaa);
    w64(x->op, 0x18, (u64)x->commandes.t | 1);
    table[0] = (u64)x->evenements;
    table[1] = PAGE / sizeof(struct trb);
    w32(x->run, 0x28, 1);
    w64(x->run, 0x38, (u64)x->evenements);
    w64(x->run, 0x30, (u64)table);
    w32(x->op, 0, 1);
    if (attend_bits(x->op, 4, 1, 0)) return -ENODEV;
    attente(100000);                                      /* le temps que les ports voient les appareils */

    int premier = nb;
    for (u32 i = 1; i <= x->ports; i++) port(i);
    for (int i = premier; i < nb; i++) demande_rapport(&appareils[i]);
    return 0;
}

/* ---------- /dev/usb et /dev/souris ---------- */
static char liste[256];
static u32 taille;

static void texte(const char *s) { while (*s && taille < sizeof liste) liste[taille++] = *s++; }
static void hexa(u32 v) { for (int i = 3; i >= 0; i--) { char c[2] = { "0123456789abcdef"[v >> (4 * i) & 15], 0 }; texte(c); } }

static int sonde(void)
{
    for (int rang = 0; ncontroleurs < NCONTROLEURS; rang++) {
        struct pci p;
        a_passer = rang;
        if (pci_trouve(choix, &p)) break;
        x = &controleurs[ncontroleurs];
        if (!demarre(&p)) ncontroleurs++;       /* un controleur en panne n'arrete pas les autres */
    }
    if (!ncontroleurs) return -ENODEV;
    for (int i = 0; i < nb; i++) {
        texte("port "); char n[3] = { '0' + appareils[i].port / 10, '0' + appareils[i].port % 10, 0 }; texte(n);
        texte(" "); hexa(appareils[i].vendeur); texte(":"); hexa(appareils[i].produit);
        texte(appareils[i].type == 1 ? " clavier\n" : " souris\n");
    }
    return 0;
}
static long lit(struct file *f, u8 *u, u64 n)
{
    if (f->off >= taille) return 0;
    if (n > taille - f->off) n = taille - f->off;
    memcpy(u, liste + f->off, n);
    f->off += n;
    return (long)n;
}
const struct pilote pilote_usb = { "/dev/usb", 0444, sonde, lit, NULL, NULL, 0 };

static int sonde_souris(void)
{
    for (int i = 0; i < nb; i++) if (appareils[i].type == 2) return 0;
    return -ENODEV;
}
static u32 nombre(char *s, int v)
{
    char t[12];
    u32 n = 0, i = 0, u = v < 0 ? -v : v;
    do t[i++] = '0' + u % 10; while (u /= 10);
    if (v < 0) s[n++] = '-';
    while (i) s[n++] = t[--i];
    return n;
}
/* une ligne par mouvement ; attend le premier */
static long lit_souris(struct file *f, u8 *u, u64 n)
{
    if (n < 16) return -EINVAL;
    while (lus == ecrits) {
        if (f->flags & O_NONBLOCK) return -EAGAIN;
        if (dormir(mouvements)) return -EINTR;
    }
    u64 fait = 0;
    while (lus != ecrits && fait + 16 <= n) {
        char l[16];
        u32 k = nombre(l, mouvements[lus % FILE_SOURIS].dx);
        l[k++] = ' '; k += nombre(l + k, mouvements[lus % FILE_SOURIS].dy);
        l[k++] = ' '; k += nombre(l + k, mouvements[lus % FILE_SOURIS].boutons);
        l[k++] = '\n';
        memcpy(u + fait, l, k);
        fait += k; lus++;
    }
    return (long)fait;
}
const struct pilote pilote_souris = { "/dev/souris", 0444, sonde_souris, lit_souris, NULL, NULL, 0 };
