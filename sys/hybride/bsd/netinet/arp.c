/* ARP pour IPv4 sur Ethernet (RFC 826). */
#include "interne.h"

static const uint8_t diffusion[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};

static void message(struct pile *p, unsigned op, const uint8_t vers[6], const uint8_t mac[6], uint32_t ip)
{
    uint8_t m[28];
    pose16(m, 1); pose16(m + 2, ET_IP); m[4] = 6; m[5] = 4; pose16(m + 6, op);
    memcpy(m + 8, p->mac, 6); pose32(m + 14, p->ip);
    memcpy(m + 18, mac, 6); pose32(m + 24, ip);
    eth_envoyer(p, vers, ET_ARP, m, sizeof m);
}

static void vide_file(struct arp *a)
{
    for (int i = 0; i < a->nfile; i++) free(a->file[i].t);
    a->nfile = 0;
}

static struct arp *cherche(struct pile *p, uint32_t ip)
{
    for (int i = 0; i < ARP_CASES; i++)
        if (p->arp[i].ip == ip) return &p->arp[i];
    return NULL;
}

/* une case libre, sinon la plus ancienne */
static struct arp *nouvelle(struct pile *p, uint32_t ip)
{
    struct arp *a = &p->arp[0];
    for (int i = 0; i < ARP_CASES; i++) {
        if (!p->arp[i].ip) { a = &p->arp[i]; break; }
        if (p->arp[i].quand < a->quand) a = &p->arp[i];
    }
    vide_file(a);
    memset(a, 0, sizeof *a);
    a->ip = ip;
    a->quand = p->maintenant;
    return a;
}

void arp_recevoir(struct pile *p, const uint8_t *d, size_t n)
{
    if (n < 28 || lit16(d) != 1 || lit16(d + 2) != ET_IP || d[4] != 6 || d[5] != 4) return;
    unsigned op = lit16(d + 6);
    uint32_t src = lit32(d + 14), but = lit32(d + 24);
    if (!src) return;
    struct arp *a = cherche(p, src);
    if (!a && but == p->ip) a = nouvelle(p, src);
    if (a) {
        memcpy(a->mac, d + 8, 6);
        a->connue = 1;
        a->quand = p->maintenant;
        for (int i = 0; i < a->nfile; i++) eth_envoyer(p, a->mac, ET_IP, a->file[i].t, a->file[i].n);
        vide_file(a);
    }
    if (op == 1 && but == p->ip) message(p, 2, d + 8, d + 8, src);
}

/* envoie un paquet IP au prochain saut ; le retient tant que l'adresse MAC est inconnue */
void arp_emettre(struct pile *p, uint32_t saut, const uint8_t *ip, size_t n)
{
    if (saut == 0xffffffffu || saut == (p->ip | ~p->masque)) { eth_envoyer(p, diffusion, ET_IP, ip, n); return; }
    struct arp *a = cherche(p, saut);
    if (a && a->connue && p->maintenant - a->quand < 600000) { eth_envoyer(p, a->mac, ET_IP, ip, n); return; }
    int demander = !a || a->connue;
    if (demander) a = nouvelle(p, saut);
    if (a->nfile < ARP_ATTENTE) {
        uint8_t *c = malloc(n);
        if (c) {
            memcpy(c, ip, n);
            a->file[a->nfile].t = c;
            a->file[a->nfile++].n = n;
        }
    }
    if (demander) {
        static const uint8_t zero[6];
        a->essais = 1;
        message(p, 1, diffusion, zero, saut);
    }
}

void arp_horloge(struct pile *p)
{
    static const uint8_t zero[6];
    for (int i = 0; i < ARP_CASES; i++) {
        struct arp *a = &p->arp[i];
        if (!a->ip || a->connue || p->maintenant - a->quand < 1000) continue;
        if (a->essais >= 5) { vide_file(a); a->ip = 0; continue; }
        a->essais++;
        a->quand = p->maintenant;
        message(p, 1, diffusion, zero, a->ip);
    }
}

void arp_liberer(struct pile *p)
{
    for (int i = 0; i < ARP_CASES; i++) vide_file(&p->arp[i]);
}
