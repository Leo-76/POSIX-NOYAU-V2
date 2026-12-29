#ifndef INTERNE_H
#define INTERNE_H
#include <stdlib.h>
#include <string.h>
#include "pile.h"

#define ARP_CASES 16
#define ARP_ATTENTE 48          /* de quoi retenir tous les fragments d'un grand datagramme */
#define REASSEMBLAGES 4
#define TCP_CONNEXIONS 32
#define PORTS 8
#define TROUS 8

#define ET_IP 0x0800
#define ET_ARP 0x0806
#define P_ICMP 1
#define P_TCP 6
#define P_UDP 17

struct arp {
    uint32_t ip;
    uint8_t mac[6], connue, essais;
    uint64_t quand;
    struct { uint8_t *t; size_t n; } file[ARP_ATTENTE];
    int nfile;
};

struct reassemblage {
    int actif;
    uint32_t src, dst;
    uint16_t id;
    uint8_t proto;
    uint64_t debut;
    size_t total;                       /* 0 tant que le dernier fragment manque */
    uint8_t vu[IP_MAX / 8 / 8 + 1];     /* un bit par bloc de 8 octets */
    uint8_t d[65536];
};

struct intervalle { uint32_t debut, fin; };

struct tcp {
    struct pile *p;
    enum tcp_etat etat;
    int utilise, libere;
    uint32_t dst;
    uint16_t sport, dport;
    tcp_f f;
    void *ctx;

    /* emission : l'anneau contient les octets a partir du numero `base` */
    uint32_t iss, una, nxt, max, base, wl1, wl2;
    uint32_t fenetre;                   /* annoncee par le pair */
    uint8_t env[TCP_TAMPON];
    size_t env_debut, env_n;
    int fin_demande;
    uint16_t mss;

    /* congestion (RFC 5681 et 6582) */
    uint32_t cwnd, seuil, recover;
    int doublons, rapide;

    /* minuteries (RFC 6298) */
    uint64_t echeance, persistance, fin_attente;
    uint32_t rto, srtt, rttvar, rtt_seq;
    uint64_t rtt_debut;
    int essais;

    /* reception */
    uint32_t irs, rcv;                  /* prochain numero attendu */
    uint8_t rec[TCP_TAMPON];
    size_t rec_debut, rec_n;
    struct intervalle trous[TROUS];     /* segments arrives en avance */
    int ntrous;
    int fin_vue;
    uint32_t fin_seq;
};

struct pile {
    uint8_t mac[6];
    uint32_t ip, masque, passerelle;
    sortie_f sortie;
    void *ctx;
    uint64_t maintenant;
    uint16_t id_ip, port_suivant;
    uint32_t iss;
    struct arp arp[ARP_CASES];
    struct reassemblage *r[REASSEMBLAGES];
    struct { uint16_t port; udp_f f; void *ctx; } udp[PORTS];
    struct { uint16_t port; tcp_f f; void *ctx; } ecoute[PORTS];
    struct tcp *tcp[TCP_CONNEXIONS];
    ping_f ping;
    void *ping_ctx;
    struct pile_stats stats;
    route_f route;                      /* NOYAU-ESSAI */
};

static inline uint16_t lit16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static inline uint32_t lit32(const uint8_t *p) { return (uint32_t)lit16(p) << 16 | lit16(p + 2); }
static inline void pose16(uint8_t *p, unsigned v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static inline void pose32(uint8_t *p, uint32_t v) { pose16(p, v >> 16); pose16(p + 2, v & 0xffff); }

uint32_t somme_ajoute(uint32_t s, const uint8_t *d, size_t n);
uint16_t somme_fin(uint32_t s);
uint16_t somme_transport(uint32_t src, uint32_t dst, uint8_t proto, const uint8_t *d, size_t n);

void eth_envoyer(struct pile *p, const uint8_t dst[6], uint16_t type, const uint8_t *d, size_t n);
void arp_recevoir(struct pile *p, const uint8_t *d, size_t n);
void arp_emettre(struct pile *p, uint32_t saut, const uint8_t *ip, size_t n);
void arp_horloge(struct pile *p);
void arp_liberer(struct pile *p);

void ip_recevoir(struct pile *p, const uint8_t *d, size_t n);
int ip_envoyer(struct pile *p, uint32_t dst, uint8_t proto, const uint8_t *d, size_t n);
void ip_horloge(struct pile *p);

void icmp_recevoir(struct pile *p, uint32_t src, uint32_t dst, const uint8_t *d, size_t n);
void icmp_injoignable(struct pile *p, uint32_t dst, uint8_t code, const uint8_t *ip, size_t n);
void udp_recevoir(struct pile *p, uint32_t src, uint32_t dst, const uint8_t *d, size_t n,
                  const uint8_t *ip, size_t nip);
void tcp_recevoir(struct pile *p, uint32_t src, const uint8_t *d, size_t n);
void tcp_horloge(struct pile *p);
#endif
