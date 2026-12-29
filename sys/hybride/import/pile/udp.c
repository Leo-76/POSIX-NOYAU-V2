/* UDP (RFC 768). */
#include "interne.h"

void udp_recevoir(struct pile *p, uint32_t src, uint32_t dst, const uint8_t *d, size_t n,
                  const uint8_t *ip, size_t nip)
{
    if (n < 8) return;
    size_t l = lit16(d + 4);
    if (l < 8 || l > n) return;
    if (lit16(d + 6) && somme_transport(src, dst, P_UDP, d, l)) return;   /* 0 : pas de somme */
    uint16_t sport = lit16(d), dport = lit16(d + 2);
    for (int i = 0; i < PORTS; i++)
        if (p->udp[i].f && p->udp[i].port == dport) {
            p->udp[i].f(p, p->udp[i].ctx, src, sport, dport, d + 8, l - 8);
            return;
        }
    if (dst == p->ip) icmp_injoignable(p, src, 3, ip, nip);
}

int udp_ecouter(struct pile *p, uint16_t port, udp_f f, void *ctx)
{
    for (int i = 0; i < PORTS; i++)
        if (!p->udp[i].f) {
            p->udp[i].port = port; p->udp[i].f = f; p->udp[i].ctx = ctx;
            return 0;
        }
    return -1;
}

int udp_envoyer(struct pile *p, uint32_t dst, uint16_t sport, uint16_t dport, const void *d, size_t n)
{
    if (n > IP_MAX - 8) return -1;
    uint8_t *m = malloc(8 + n);
    if (!m) return -1;
    pose16(m, sport); pose16(m + 2, dport); pose16(m + 4, (unsigned)(8 + n)); pose16(m + 6, 0);
    if (n) memcpy(m + 8, d, n);
    uint16_t s = somme_transport(p->ip, dst, P_UDP, m, 8 + n);
    pose16(m + 6, s ? s : 0xffff);
    int r = ip_envoyer(p, dst, P_UDP, m, 8 + n);
    free(m);
    return r;
}
