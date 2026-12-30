/* ICMP (RFC 792) : echo, et "destination injoignable". */
#include "interne.h"

static void envoie(struct pile *p, uint32_t dst, uint8_t *m, size_t n)
{
    pose16(m + 2, 0);
    pose16(m + 2, somme_fin(somme_ajoute(0, m, n)));
    ip_envoyer(p, dst, P_ICMP, m, n);
}

void icmp_recevoir(struct pile *p, uint32_t src, uint32_t dst, const uint8_t *d, size_t n)
{
    if (n < 8 || somme_fin(somme_ajoute(0, d, n))) return;
    if (d[0] == 8 && dst == p->ip) {
        uint8_t *m = malloc(n);
        if (!m) return;
        memcpy(m, d, n);
        m[0] = 0;
        envoie(p, src, m, n);
        free(m);
    } else if (d[0] == 0 && p->ping) p->ping(p->ping_ctx, src, lit16(d + 4), lit16(d + 6), n - 8);
}

/* rappelle l'en-tete IP fautif et les 8 premiers octets de ses donnees */
void icmp_injoignable(struct pile *p, uint32_t dst, uint8_t code, const uint8_t *ip, size_t n)
{
    uint8_t m[8 + 60 + 8] = {3, code};
    size_t k = (size_t)(ip[0] & 15) * 4 + 8;
    if (k > n) k = n;
    memcpy(m + 8, ip, k);
    envoie(p, dst, m, 8 + k);
}

void pile_sur_ping(struct pile *p, ping_f f, void *ctx) { p->ping = f; p->ping_ctx = ctx; }

int ping_envoyer(struct pile *p, uint32_t dst, uint16_t id, uint16_t seq, size_t n)
{
    if (n > IP_MAX - 8) return -1;
    uint8_t *m = calloc(1, 8 + n);
    if (!m) return -1;
    m[0] = 8;
    pose16(m + 4, id); pose16(m + 6, seq);
    for (size_t i = 0; i < n; i++) m[8 + i] = (uint8_t)i;
    pose16(m + 2, somme_fin(somme_ajoute(0, m, 8 + n)));
    int r = ip_envoyer(p, dst, P_ICMP, m, 8 + n);
    free(m);
    return r;
}
