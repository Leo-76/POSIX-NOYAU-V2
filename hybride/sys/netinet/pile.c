/* Creation, aiguillage des trames Ethernet, horloge, somme de controle (RFC 1071). */
#include "interne.h"

uint32_t somme_ajoute(uint32_t s, const uint8_t *d, size_t n)
{
    for (; n > 1; d += 2, n -= 2) s += lit16(d);
    if (n) s += (uint32_t)d[0] << 8;
    return s;
}

uint16_t somme_fin(uint32_t s)
{
    while (s >> 16) s = (s & 0xffff) + (s >> 16);
    return (uint16_t)~s;
}

/* avec le pseudo-en-tete IPv4 de TCP et UDP */
uint16_t somme_transport(uint32_t src, uint32_t dst, uint8_t proto, const uint8_t *d, size_t n)
{
    uint32_t s = (src >> 16) + (src & 0xffff) + (dst >> 16) + (dst & 0xffff) + proto + (uint32_t)n;
    return somme_fin(somme_ajoute(s, d, n));
}

struct pile *pile_creer(const uint8_t mac[6], uint32_t ip, uint32_t masque, uint32_t passerelle,
                        sortie_f sortie, void *ctx)
{
    struct pile *p = calloc(1, sizeof *p);
    if (!p) return NULL;
    memcpy(p->mac, mac, 6);
    p->ip = ip; p->masque = masque; p->passerelle = passerelle;
    p->sortie = sortie; p->ctx = ctx;
    p->port_suivant = 49152;
    p->iss = lit32(mac + 2) * 2654435761u;
    return p;
}

void pile_detruire(struct pile *p)
{
    if (!p) return;
    arp_liberer(p);
    for (int i = 0; i < REASSEMBLAGES; i++) free(p->r[i]);
    for (int i = 0; i < TCP_CONNEXIONS; i++) free(p->tcp[i]);
    free(p);
}

void eth_envoyer(struct pile *p, const uint8_t dst[6], uint16_t type, const uint8_t *d, size_t n)
{
    uint8_t t[TRAME_MAX];
    if (n > MTU) return;
    memcpy(t, dst, 6);
    memcpy(t + 6, p->mac, 6);
    pose16(t + 12, type);
    memcpy(t + 14, d, n);
    size_t total = 14 + n;
    if (total < 60) { memset(t + total, 0, 60 - total); total = 60; }
    p->sortie(p->ctx, t, total);
}

void pile_recevoir(struct pile *p, const uint8_t *t, size_t n, uint64_t maintenant)
{
    static const uint8_t diffusion[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
    p->maintenant = maintenant;
    if (n < 14 || n > TRAME_MAX) return;
    if (memcmp(t, p->mac, 6) && memcmp(t, diffusion, 6)) return;
    if (lit16(t + 12) == ET_ARP) arp_recevoir(p, t + 14, n - 14);
    else if (lit16(t + 12) == ET_IP) ip_recevoir(p, t + 14, n - 14);
}

void pile_horloge(struct pile *p, uint64_t maintenant)
{
    p->maintenant = maintenant;
    arp_horloge(p);
    ip_horloge(p);
    tcp_horloge(p);
}

void pile_sur_route(struct pile *p, route_f f) { p->route = f; }

const struct pile_stats *pile_statistiques(const struct pile *p) { return &p->stats; }
