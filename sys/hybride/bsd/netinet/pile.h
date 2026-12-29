/* Pile TCP/IP en espace utilisateur : Ethernet, ARP, IPv4, ICMP, UDP, TCP.
 * La pile ne fait aucune entree-sortie : on lui donne les trames recues et l'heure,
 * elle rend les trames a emettre par la fonction `sortie`. Adresses IP en ordre hote. */
#ifndef PILE_H
#define PILE_H
#include <stddef.h>
#include <stdint.h>

#define TRAME_MAX 1514
#define MTU 1500
#define IP_MAX 65515            /* donnees d'un datagramme IPv4 */
#define TCP_TAMPON 65535
#define TCP_MSS 1460

struct pile;
struct tcp;

typedef void (*sortie_f)(void *ctx, const uint8_t *trame, size_t n);
typedef void (*udp_f)(struct pile *p, void *ctx, uint32_t src, uint16_t sport, uint16_t dport,
                      const uint8_t *d, size_t n);
typedef void (*ping_f)(void *ctx, uint32_t src, uint16_t id, uint16_t seq, size_t n);

enum tcp_evenement { TCP_CONNECTE, TCP_DONNEES, TCP_PLACE, TCP_FIN, TCP_ERREUR };
typedef void (*tcp_f)(struct tcp *c, enum tcp_evenement e, void *ctx);

enum tcp_etat {
    FERMEE, SYN_ENVOYE, SYN_RECU, ETABLIE, FIN_ATTENTE_1, FIN_ATTENTE_2,
    ATTENTE_FERMETURE, FERMETURE_SIMULTANEE, DERNIER_ACK, ATTENTE_FINALE
};

struct pile *pile_creer(const uint8_t mac[6], uint32_t ip, uint32_t masque, uint32_t passerelle,
                        sortie_f sortie, void *ctx);
void pile_detruire(struct pile *p);
void pile_recevoir(struct pile *p, const uint8_t *trame, size_t n, uint64_t maintenant_ms);
void pile_horloge(struct pile *p, uint64_t maintenant_ms);      /* a appeler souvent (10 ms) */

/* NOYAU-ESSAI : ajout, le saut suivant est demande a une table de routage (0 : pas de route) */
typedef uint32_t (*route_f)(uint32_t dst);
void pile_sur_route(struct pile *p, route_f f);

/* ICMP */
void pile_sur_ping(struct pile *p, ping_f f, void *ctx);
int ping_envoyer(struct pile *p, uint32_t dst, uint16_t id, uint16_t seq, size_t n);

/* UDP */
int udp_ecouter(struct pile *p, uint16_t port, udp_f f, void *ctx);
int udp_envoyer(struct pile *p, uint32_t dst, uint16_t sport, uint16_t dport, const void *d, size_t n);

/* TCP */
int tcp_ecouter(struct pile *p, uint16_t port, tcp_f f, void *ctx);
struct tcp *tcp_connecter(struct pile *p, uint32_t dst, uint16_t port, tcp_f f, void *ctx);
size_t tcp_ecrire(struct tcp *c, const void *d, size_t n);      /* nombre d'octets acceptes */
size_t tcp_lire(struct tcp *c, void *d, size_t n);
size_t tcp_place(const struct tcp *c);                          /* place libre a l'emission */
size_t tcp_disponible(const struct tcp *c);                     /* octets a lire */
void tcp_fermer(struct tcp *c);                                 /* plus aucun rappel ; ne plus utiliser c */
void tcp_abandonner(struct tcp *c);                             /* RST ; idem */
enum tcp_etat tcp_etat_de(const struct tcp *c);

/* compteurs, pour les essais */
struct pile_stats { unsigned retransmissions, retransmissions_rapides, fragments_emis, reassembles; };
const struct pile_stats *pile_statistiques(const struct pile *p);
#endif
