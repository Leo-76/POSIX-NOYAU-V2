/* Lance la pile sur une interface TAP ou sur le reseau d'une machine QEMU, avec des
 * services d'echo (TCP et UDP, port 7), de decharge (TCP 9) et une page HTTP (TCP 80).
 *
 *   pile tap NOM ADRESSE                       interface TAP deja creee
 *   pile udp PORT_LOCAL PORT_QEMU ADRESSE      pour "-netdev dgram" de QEMU
 * Option finale : -v affiche les trames. */
#include <arpa/inet.h>
#include <fcntl.h>
#include <linux/if.h>
#include <linux/if_tun.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
#include "pile.h"

static int fd, verbeux;

static uint64_t maintenant(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000 + (uint64_t)t.tv_nsec / 1000000;
}

static void montre(const char *sens, const uint8_t *t, size_t n)
{
    if (!verbeux || n < 14) return;
    unsigned type = (unsigned)(t[12] << 8 | t[13]);
    fprintf(stderr, "%s %4zu octets ", sens, n);
    if (type == 0x0806) fprintf(stderr, "ARP %s\n", n > 21 && t[21] == 1 ? "demande" : "reponse");
    else if (type == 0x0800 && n >= 34) {
        const uint8_t *ip = t + 14, *x = ip + (ip[0] & 15) * 4;
        fprintf(stderr, "IP %u.%u.%u.%u > %u.%u.%u.%u proto %u", ip[12], ip[13], ip[14], ip[15],
                ip[16], ip[17], ip[18], ip[19], ip[9]);
        if (ip[9] == 6 && (size_t)(x - t) + 14 <= n)
            fprintf(stderr, " TCP %u > %u drapeaux %02x", x[0] << 8 | x[1], x[2] << 8 | x[3], x[13]);
        fputc('\n', stderr);
    } else fprintf(stderr, "type %04x\n", type);
}

static void sortie(void *ctx, const uint8_t *t, size_t n)
{
    (void)ctx;
    montre(">", t, n);
    if (write(fd, t, n) < 0) perror("emission");
}

static void echo(struct tcp *c, enum tcp_evenement e, void *ctx)
{
    (void)ctx;
    if (e == TCP_ERREUR) { tcp_fermer(c); return; }
    uint8_t t[4096];
    for (;;) {
        size_t n = tcp_place(c);
        if (n > sizeof t) n = sizeof t;
        if (!n || !(n = tcp_lire(c, t, n))) break;
        tcp_ecrire(c, t, n);
    }
    /* le pair a fini et tout est recopie */
    if (tcp_etat_de(c) == ATTENTE_FERMETURE && !tcp_disponible(c)) tcp_fermer(c);
}

static void decharge(struct tcp *c, enum tcp_evenement e, void *ctx)
{
    (void)ctx;
    uint8_t t[4096];
    while (tcp_lire(c, t, sizeof t)) ;
    if (e == TCP_FIN || e == TCP_ERREUR) tcp_fermer(c);
}

static void http(struct tcp *c, enum tcp_evenement e, void *ctx)
{
    (void)ctx;
    static const char page[] = "HTTP/1.0 200 OK\r\nContent-Type: text/plain; charset=utf-8\r\n\r\nBonjour de la pile.\n";
    uint8_t t[2048];
    if (e == TCP_ERREUR) { tcp_fermer(c); return; }
    if (e == TCP_DONNEES && tcp_lire(c, t, sizeof t)) {
        tcp_ecrire(c, page, sizeof page - 1);
        tcp_fermer(c);
    } else if (e == TCP_FIN) tcp_fermer(c);
}

static void echo_udp(struct pile *p, void *ctx, uint32_t src, uint16_t sport, uint16_t dport,
                     const uint8_t *d, size_t n)
{
    (void)ctx;
    udp_envoyer(p, src, dport, sport, d, n);
}

static int ouvre_tap(const char *nom)
{
    struct ifreq r = {0};
    int f = open("/dev/net/tun", O_RDWR);
    if (f < 0) return -1;
    r.ifr_flags = IFF_TAP | IFF_NO_PI;
    strncpy(r.ifr_name, nom, IFNAMSIZ - 1);
    if (ioctl(f, TUNSETIFF, &r) < 0) { close(f); return -1; }
    return f;
}

static int ouvre_udp(int local, int distant)
{
    int f = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons((uint16_t)local)};
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (f < 0 || bind(f, (struct sockaddr *)&a, sizeof a)) return -1;
    a.sin_port = htons((uint16_t)distant);
    return connect(f, (struct sockaddr *)&a, sizeof a) ? -1 : f;
}

int main(int ac, char **av)
{
    if (ac > 1 && !strcmp(av[ac - 1], "-v")) { verbeux = 1; ac--; }
    const char *adresse;
    if (ac == 4 && !strcmp(av[1], "tap")) { fd = ouvre_tap(av[2]); adresse = av[3]; }
    else if (ac == 5 && !strcmp(av[1], "udp")) { fd = ouvre_udp(atoi(av[2]), atoi(av[3])); adresse = av[4]; }
    else {
        fprintf(stderr, "usage: pile tap NOM ADRESSE [-v]\n       pile udp PORT_LOCAL PORT_QEMU ADRESSE [-v]\n");
        return 2;
    }
    struct in_addr a;
    if (fd < 0) { perror("pile: liaison"); return 1; }
    if (inet_pton(AF_INET, adresse, &a) != 1) { fprintf(stderr, "pile: adresse invalide\n"); return 2; }
    uint32_t ip = ntohl(a.s_addr);
    const uint8_t mac[6] = {0x02, 0x00, (uint8_t)(ip >> 24), (uint8_t)(ip >> 16), (uint8_t)(ip >> 8), (uint8_t)ip};
    struct pile *p = pile_creer(mac, ip, 0xffffff00, (ip & 0xffffff00) | 1, sortie, NULL);
    if (!p) return 1;
    tcp_ecouter(p, 7, echo, NULL);
    tcp_ecouter(p, 9, decharge, NULL);
    tcp_ecouter(p, 80, http, NULL);
    udp_ecouter(p, 7, echo_udp, NULL);
    fprintf(stderr, "pile %s prete\n", adresse);
    for (;;) {
        struct pollfd f = {fd, POLLIN, 0};
        if (poll(&f, 1, 10) > 0) {
            uint8_t t[2048];
            ssize_t n = read(fd, t, sizeof t);
            if (n > 0) { montre("<", t, (size_t)n); pile_recevoir(p, t, (size_t)n, maintenant()); }
        }
        pile_horloge(p, maintenant());
    }
}
