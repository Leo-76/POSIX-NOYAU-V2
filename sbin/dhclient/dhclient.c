/* dhclient [-q] : demande une adresse IPv4 par DHCP (RFC 2131) sur la carte filaire et la donne au noyau.
   Les trames passent par /dev/reseau. Limites : le bail n'est pas renouvele, le serveur de noms est ignore. */
#include <libc.h>
#include <reseau_ip.h>

#define BOOTP 42                    /* Ethernet 14, IP 20, UDP 8 */
#define OPTIONS (BOOTP + 240)       /* en-tete BOOTP 236, puis le marqueur des options */
enum { DECOUVERTE = 1, OFFRE = 2, DEMANDE = 3, ACCORD = 5, REFUS = 6 };

struct bail { uint8_t adresse[4], masque[4], passerelle[4], serveur[4]; };

static long maintenant_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000 + t.tv_nsec / 1000000;
}
static void pause_ms(long ms)
{
    struct timespec t = { ms / 1000, ms % 1000 * 1000000 };
    nanosleep(&t, NULL);
}

static void envoie(struct carte *c, int type, uint32_t xid, const struct bail *b)
{
    static uint8_t t[342];
    memset(t, 0, sizeof t);
    memset(t, 0xff, 6);
    memcpy(t + 6, c->mac, 6);
    t[12] = 8;                                                  /* IPv4 */
    uint8_t *ip = t + 14, *udp = t + 34, *p = t + BOOTP;
    ip[0] = 0x45; ip[2] = (sizeof t - 14) >> 8; ip[3] = (sizeof t - 14) & 255; ip[8] = 64; ip[9] = 17;
    memset(ip + 16, 0xff, 4);
    uint16_t s = somme_internet(ip, 20);
    ip[10] = s >> 8; ip[11] = s;                                /* poids fort d'abord */
    udp[1] = 68; udp[3] = 67; udp[4] = (sizeof t - 34) >> 8; udp[5] = (sizeof t - 34) & 255;
    p[0] = 1; p[1] = 1; p[2] = 6;                               /* demande, Ethernet */
    memcpy(p + 4, &xid, 4);
    p[10] = 0x80;                                               /* reponse en diffusion */
    memcpy(p + 28, c->mac, 6);
    uint8_t *o = p + 236;
    *o++ = 99; *o++ = 130; *o++ = 83; *o++ = 99;
    *o++ = 53; *o++ = 1; *o++ = type;
    if (type == DEMANDE) {
        *o++ = 50; *o++ = 4; memcpy(o, b->adresse, 4); o += 4;
        *o++ = 54; *o++ = 4; memcpy(o, b->serveur, 4); o += 4;
    }
    *o++ = 55; *o++ = 2; *o++ = 1; *o++ = 3;                    /* masque et passerelle */
    *o = 255;
    write(c->fd, t, sizeof t);
}

/* rend le type du message s'il est pour nous et remplit b ; 0 sinon */
static int decode(const struct carte *c, const uint8_t *t, long n, uint32_t xid, struct bail *b)
{
    if (n < OPTIONS || t[12] != 8 || t[13] || (t[14] >> 4) != 4) return 0;
    long entete = (t[14] & 15) * 4, udp = 14 + entete, p = udp + 8;
    if (entete < 20 || t[23] != 17 || p + 240 > n || t[udp + 1] != 67 || t[udp + 3] != 68) return 0;
    if (t[p] != 2 || memcmp(t + p + 4, &xid, 4) || memcmp(t + p + 28, c->mac, 6)) return 0;
    if (memcmp(t + p + 236, "\x63\x82\x53\x63", 4)) return 0;
    int type = 0;
    memcpy(b->adresse, t + p + 16, 4);
    for (long i = p + 240; i < n && t[i] != 255; ) {
        if (!t[i]) { i++; continue; }
        if (i + 2 > n || i + 2 + t[i + 1] > n) break;
        int code = t[i], l = t[i + 1];
        const uint8_t *v = t + i + 2;
        if (code == 53 && l == 1) type = v[0];
        if (code == 1 && l == 4) memcpy(b->masque, v, 4);
        if (code == 3 && l >= 4) memcpy(b->passerelle, v, 4);
        if (code == 54 && l == 4) memcpy(b->serveur, v, 4);
        i += 2 + l;
    }
    return type;
}

static int attend(struct carte *c, uint32_t xid, struct bail *b, long delai)
{
    static uint8_t t[TRAME_MAX];
    long limite = maintenant_ms() + delai;
    while (maintenant_ms() < limite) {
        long n = read(c->fd, t, sizeof t);
        if (n < 0) return 0;
        if (!n) { pause_ms(1); continue; }
        struct bail recu = *b;
        int type = decode(c, t, n, xid, &recu);
        if (type) { *b = recu; return type; }
    }
    return 0;
}

int main(int ac, char **av)
{
    int discret = ac == 2 && !strcmp(av[1], "-q");
    if (ac > 1 && !discret) { dprintf(2, "usage: dhclient [-q]\n"); return 2; }
    const uint8_t aucune[4] = { 0, 0, 0, 0 };
    struct carte c;
    if (carte_ouvre(&c, aucune)) {
        if (!discret) perror("dhclient: /dev/reseau");
        return 1;
    }
    uint32_t xid = (uint32_t)maintenant_ms() * 2654435761u + c.mac[5];
    for (int essai = 0; essai < 4; essai++) {
        struct bail b = { { 0 }, { 255, 255, 255, 0 }, { 0 }, { 0 } };
        long delai = essai < 2 ? 1000 : 3000;                   /* le lien peut tarder a s'ouvrir */
        envoie(&c, DECOUVERTE, xid, &b);
        if (attend(&c, xid, &b, delai) != OFFRE) continue;
        envoie(&c, DEMANDE, xid, &b);
        if (attend(&c, xid, &b, delai) != ACCORD) continue;
        struct reseau_ip conf;
        memcpy(&conf.adresse, b.adresse, 4);
        memcpy(&conf.masque, b.masque, 4);
        memcpy(&conf.passerelle, b.passerelle, 4);
        if (syscall(SYS_ioctl, c.fd, RESEAU_POSE_IP, (long)&conf)) { perror("dhclient"); return 1; }
        printf("dhclient: eth0 adresse %d.%d.%d.%d, passerelle %d.%d.%d.%d\n",
               b.adresse[0], b.adresse[1], b.adresse[2], b.adresse[3],
               b.passerelle[0], b.passerelle[1], b.passerelle[2], b.passerelle[3]);
        return 0;
    }
    printf("dhclient: pas de reponse DHCP (cable ? box ?)\n");
    carte_ferme(&c);
    return 1;
}
