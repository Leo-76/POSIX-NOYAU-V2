/* IPv4 (RFC 791) : en-tete, routage a un saut, fragmentation et reassemblage. */
#include "interne.h"

static uint32_t saut_suivant(const struct pile *p, uint32_t dst)
{
    if (p->route && dst != 0xffffffffu) return p->route(dst);     /* NOYAU-ESSAI */
    if (dst == 0xffffffffu || (dst & p->masque) == (p->ip & p->masque)) return dst;
    return p->passerelle;
}

int ip_envoyer(struct pile *p, uint32_t dst, uint8_t proto, const uint8_t *d, size_t n)
{
    uint32_t saut = saut_suivant(p, dst);
    if (n > IP_MAX || !saut) return -1;
    uint16_t id = p->id_ip++;
    size_t fait = 0;
    do {
        uint8_t t[MTU];
        size_t k = n - fait;
        if (k > MTU - 20) k = (MTU - 20) & ~7u;         /* les decalages comptent en blocs de 8 */
        unsigned suite = fait + k < n;
        t[0] = 0x45; t[1] = 0;
        pose16(t + 2, (unsigned)(20 + k));
        pose16(t + 4, id);
        pose16(t + 6, (suite ? 0x2000u : 0) | (unsigned)(fait / 8));
        t[8] = 64; t[9] = proto; pose16(t + 10, 0);
        pose32(t + 12, p->ip); pose32(t + 16, dst);
        pose16(t + 10, somme_fin(somme_ajoute(0, t, 20)));
        if (k) memcpy(t + 20, d + fait, k);
        if (suite || fait) p->stats.fragments_emis++;
        arp_emettre(p, saut, t, 20 + k);
        fait += k;
    } while (fait < n);
    return 0;
}

static void livre(struct pile *p, uint32_t src, uint32_t dst, uint8_t proto, const uint8_t *d, size_t n,
                  const uint8_t *ip, size_t nip)
{
    if (proto == P_ICMP) icmp_recevoir(p, src, dst, d, n);
    else if (proto == P_UDP) udp_recevoir(p, src, dst, d, n, ip, nip);
    else if (proto == P_TCP) {
        if (dst == p->ip && !somme_transport(src, dst, P_TCP, d, n)) tcp_recevoir(p, src, d, n);
    } else if (dst == p->ip) icmp_injoignable(p, src, 2, ip, nip);
}

static struct reassemblage *trouve(struct pile *p, uint32_t src, uint32_t dst, uint16_t id, uint8_t proto)
{
    int libre = -1, vieux = 0;
    for (int i = 0; i < REASSEMBLAGES; i++) {
        struct reassemblage *r = p->r[i];
        if (!r || !r->actif) { if (libre < 0) libre = i; continue; }
        if (r->src == src && r->dst == dst && r->id == id && r->proto == proto) return r;
        if (p->r[vieux] && r->debut < p->r[vieux]->debut) vieux = i;
    }
    if (libre < 0) libre = vieux;
    if (!p->r[libre] && !(p->r[libre] = malloc(sizeof *p->r[libre]))) return NULL;
    struct reassemblage *r = p->r[libre];
    memset(r, 0, offsetof(struct reassemblage, d));
    r->actif = 1; r->src = src; r->dst = dst; r->id = id; r->proto = proto;
    r->debut = p->maintenant;
    return r;
}

void ip_recevoir(struct pile *p, const uint8_t *d, size_t n)
{
    if (n < 20 || d[0] >> 4 != 4) return;
    size_t h = (size_t)(d[0] & 15) * 4, total = lit16(d + 2);
    if (h < 20 || total < h || total > n) return;
    if (somme_fin(somme_ajoute(0, d, h))) return;
    uint32_t src = lit32(d + 12), dst = lit32(d + 16);
    if (dst != p->ip && dst != 0xffffffffu && dst != (p->ip | ~p->masque)) return;
    unsigned f = lit16(d + 6);
    size_t dec = (size_t)(f & 0x1fff) * 8, k = total - h;
    int suite = f & 0x2000;
    if (!dec && !suite) { livre(p, src, dst, d[9], d + h, k, d, total); return; }

    if (!k || dec + k > IP_MAX || (suite && k % 8)) return;
    struct reassemblage *r = trouve(p, src, dst, lit16(d + 4), d[9]);
    if (!r) return;
    memcpy(r->d + dec, d + h, k);
    for (size_t b = dec / 8; b < (dec + k + 7) / 8; b++) r->vu[b / 8] |= (uint8_t)(1 << (b % 8));
    if (!suite) r->total = dec + k;
    if (!r->total) return;
    for (size_t b = 0; b < (r->total + 7) / 8; b++)
        if (!(r->vu[b / 8] & (1 << (b % 8)))) return;
    r->actif = 0;
    p->stats.reassembles++;
    livre(p, src, dst, r->proto, r->d, r->total, d, total);
}

void ip_horloge(struct pile *p)
{
    for (int i = 0; i < REASSEMBLAGES; i++)
        if (p->r[i] && p->r[i]->actif && p->maintenant - p->r[i]->debut > 30000) p->r[i]->actif = 0;
}
