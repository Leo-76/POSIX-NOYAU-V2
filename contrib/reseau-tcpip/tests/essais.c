/* Deux piles reliees par un cable simule (pertes, doublons, desordre), a horloge virtuelle :
 * les essais sont reproductibles et ne demandent aucun droit. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pile.h"

#define IP_A 0x0a000001u
#define IP_B 0x0a000002u

static int nombre, fautes;
#define V(c) do { nombre++; if (!(c)) { fautes++; printf("ECHEC ligne %d\n", __LINE__); } } while (0)

struct trame { struct trame *suite; uint64_t quand; struct pile **vers; size_t n; uint8_t d[TRAME_MAX]; };
static struct trame *cable;
static struct pile *A, *B;
static uint64_t horloge;
static int perte, doublon, desordre;        /* en pour mille */
static int coupe;

static void sortie(void *ctx, const uint8_t *d, size_t n)
{
    int copies = 1 + (rand() % 1000 < doublon);
    if (coupe || rand() % 1000 < perte) return;
    while (copies--) {
        struct trame *t = malloc(sizeof *t), **q = &cable;
        t->quand = horloge + 5 + (rand() % 1000 < desordre ? rand() % 40 : 0);
        t->vers = ctx; t->n = n;
        memcpy(t->d, d, n);
        while (*q && (*q)->quand <= t->quand) q = &(*q)->suite;
        t->suite = *q; *q = t;
    }
}

static void avance(uint64_t ms)
{
    for (uint64_t fin = horloge + ms; horloge < fin; ) {
        horloge++;
        while (cable && cable->quand <= horloge) {
            struct trame *t = cable;
            cable = t->suite;
            pile_recevoir(*t->vers, t->d, t->n, horloge);
            free(t);
        }
        if (horloge % 10 == 0) { pile_horloge(A, horloge); pile_horloge(B, horloge); }
    }
}

static void monte(void)
{
    static const uint8_t ma[6] = {2, 0, 0, 0, 0, 1}, mb[6] = {2, 0, 0, 0, 0, 2};
    while (cable) { struct trame *t = cable; cable = t->suite; free(t); }
    pile_detruire(A); pile_detruire(B);
    A = pile_creer(ma, IP_A, 0xffffff00, 0, sortie, &B);
    B = pile_creer(mb, IP_B, 0xffffff00, 0, sortie, &A);
    perte = doublon = desordre = coupe = 0;
}

/* ---------- ping et UDP ---------- */

static int pongs;
static size_t pong_taille;
static void pong(void *ctx, uint32_t src, uint16_t id, uint16_t seq, size_t n)
{
    (void)ctx;
    if (src == IP_B && id == 7 && seq == 1) pongs++, pong_taille = n;
}

static uint8_t recu[IP_MAX];
static size_t nrecu;
static int datagrammes;
static void garde(struct pile *p, void *ctx, uint32_t src, uint16_t sport, uint16_t dport,
                  const uint8_t *d, size_t n)
{
    (void)p; (void)ctx; (void)src; (void)sport; (void)dport;
    memcpy(recu, d, n); nrecu = n; datagrammes++;
}

static void essai_ping_udp(void)
{
    monte();
    pile_sur_ping(A, pong, NULL);
    V(ping_envoyer(A, IP_B, 7, 1, 56) == 0);
    avance(100);
    V(pongs == 1 && pong_taille == 56);
    V(ping_envoyer(A, IP_B, 7, 1, 20000) == 0);         /* fragmente dans les deux sens */
    avance(100);
    V(pongs == 2 && pong_taille == 20000);
    V(pile_statistiques(B)->reassembles == 1 && pile_statistiques(B)->fragments_emis == 14);
    V(ping_envoyer(A, 0xc0a80101, 7, 1, 8) == -1);      /* hors reseau, sans passerelle */

    static uint8_t gros[30000];
    for (size_t i = 0; i < sizeof gros; i++) gros[i] = (uint8_t)(i * 31);
    udp_ecouter(B, 53, garde, NULL);
    V(udp_envoyer(A, IP_B, 1000, 53, "bonjour", 7) == 0);
    avance(100);
    V(datagrammes == 1 && nrecu == 7 && !memcmp(recu, "bonjour", 7));
    desordre = 500; doublon = 200;
    V(udp_envoyer(A, IP_B, 1000, 53, gros, sizeof gros) == 0);
    avance(200);
    V(datagrammes >= 2 && nrecu == sizeof gros && !memcmp(recu, gros, sizeof gros));
}

/* ---------- TCP : un client envoie, le serveur renvoie tout ---------- */

struct bout {
    struct tcp *c;
    const uint8_t *a_envoyer;
    size_t n, envoye, recu;
    uint8_t *dest;
    int connecte, fin, erreur, echo, fermer_apres;
};

static void pompe(struct bout *b)
{
    if (b->echo) {
        uint8_t t[4096];
        for (;;) {
            size_t k = tcp_place(b->c);
            if (k > sizeof t) k = sizeof t;
            if (!k || !(k = tcp_lire(b->c, t, k))) break;
            b->recu += k;
            tcp_ecrire(b->c, t, k);
        }
        if (tcp_etat_de(b->c) == ATTENTE_FERMETURE && !tcp_disponible(b->c)) tcp_fermer(b->c);
        return;
    }
    if (b->a_envoyer && b->envoye < b->n) b->envoye += tcp_ecrire(b->c, b->a_envoyer + b->envoye, b->n - b->envoye);
    if (b->dest) b->recu += tcp_lire(b->c, b->dest + b->recu, b->n - b->recu);
    if (b->fermer_apres && b->envoye == b->n) { b->fermer_apres = 0; tcp_fermer(b->c); }
}

static void evenement(struct tcp *c, enum tcp_evenement e, void *ctx)
{
    struct bout *b = ctx;
    b->c = c;
    if (e == TCP_ERREUR) { b->erreur = 1; return; }
    if (e == TCP_CONNECTE) b->connecte = 1;
    if (e == TCP_FIN) b->fin = 1;
    pompe(b);
}

static void essai_echo(int pertes, int doubles, int melange, size_t taille, unsigned graine)
{
    srand(graine);
    monte();
    uint8_t *envoi = malloc(taille), *retour = calloc(1, taille);
    for (size_t i = 0; i < taille; i++) envoi[i] = (uint8_t)rand();
    struct bout client = {.a_envoyer = envoi, .n = taille, .dest = retour}, serveur = {.echo = 1};
    V(tcp_ecouter(B, 7, evenement, &serveur) == 0);
    perte = pertes; doublon = doubles; desordre = melange;
    client.c = tcp_connecter(A, IP_B, 7, evenement, &client);
    V(client.c != NULL);
    for (int i = 0; i < 6000 && client.recu < taille && !client.erreur; i++) { avance(100); if (client.connecte) pompe(&client); }
    V(client.recu == taille && serveur.recu == taille && !memcmp(envoi, retour, taille));
    tcp_fermer(client.c);
    /* le serveur ne ferme qu'apres avoir recu la fin : FERMEE des deux cotes prouve l'echange complet */
    avance(150000);
    V(tcp_etat_de(client.c) == FERMEE && tcp_etat_de(serveur.c) == FERMEE && !client.erreur && !serveur.erreur);
    printf("  echo %zu octets, pertes %d/1000 : %llu ms simulees, %u+%u retransmissions, %u+%u rapides\n",
           taille, pertes, (unsigned long long)horloge,
           pile_statistiques(A)->retransmissions, pile_statistiques(B)->retransmissions,
           pile_statistiques(A)->retransmissions_rapides, pile_statistiques(B)->retransmissions_rapides);
    if (pertes >= 20)
        V(pile_statistiques(A)->retransmissions_rapides + pile_statistiques(B)->retransmissions_rapides > 0);
    free(envoi); free(retour);
}

static void essai_fenetre_nulle(void)
{
    srand(5);
    monte();
    static uint8_t envoi[200000], retour[200000];
    for (size_t i = 0; i < sizeof envoi; i++) envoi[i] = (uint8_t)(i % 251);
    struct bout client = {.a_envoyer = envoi, .n = sizeof envoi, .fermer_apres = 1}, serveur = {.n = sizeof envoi};
    tcp_ecouter(B, 9, evenement, &serveur);             /* le serveur ne lit pas d'abord */
    client.c = tcp_connecter(A, IP_B, 9, evenement, &client);
    avance(5000);
    V(serveur.connecte && tcp_disponible(serveur.c) == TCP_TAMPON);
    serveur.dest = retour;
    perte = 100;                                        /* l'annonce de reouverture peut se perdre */
    for (int i = 0; i < 3000 && serveur.recu < sizeof envoi; i++) { avance(100); pompe(&serveur); if (client.envoye < client.n) pompe(&client); }
    V(serveur.recu == sizeof envoi && !memcmp(envoi, retour, sizeof envoi));
    avance(2000);
    V(serveur.fin);
}

static void essai_erreurs(void)
{
    srand(9);
    monte();
    struct bout refuse = {0};
    refuse.c = tcp_connecter(A, IP_B, 1234, evenement, &refuse);    /* personne n'ecoute : RST */
    avance(200);
    V(refuse.erreur && !refuse.connecte && tcp_etat_de(refuse.c) == FERMEE);

    struct bout client = {0}, serveur = {0};
    tcp_ecouter(B, 80, evenement, &serveur);
    client.c = tcp_connecter(A, IP_B, 80, evenement, &client);
    avance(200);
    V(client.connecte && serveur.connecte);
    tcp_abandonner(client.c);
    avance(200);
    V(serveur.erreur);

    struct bout muet = {0}, autre = {0};                /* cable coupe : on finit par renoncer */
    muet.c = tcp_connecter(A, IP_B, 80, evenement, &muet);
    avance(200);
    V(muet.connecte);
    serveur = autre;
    coupe = 1;
    V(tcp_ecrire(muet.c, "x", 1) == 1);
    avance(900000);
    V(muet.erreur && tcp_etat_de(muet.c) == FERMEE);

    monte();                                            /* fermeture des deux cotes en meme temps */
    struct bout x = {0}, y = {0};
    tcp_ecouter(B, 80, evenement, &y);
    x.c = tcp_connecter(A, IP_B, 80, evenement, &x);
    avance(200);
    struct tcp *cx = x.c, *cy = y.c;
    tcp_fermer(cx); tcp_fermer(cy);
    avance(70000);
    V(tcp_etat_de(cx) == FERMEE && tcp_etat_de(cy) == FERMEE && !x.erreur && !y.erreur);
}

/* des trames abimees ou au hasard ne doivent rien casser */
static void essai_bruit(void)
{
    srand(11);
    monte();
    struct bout s = {.echo = 1};
    tcp_ecouter(B, 7, evenement, &s);
    udp_ecouter(B, 7, garde, NULL);
    for (int i = 0; i < 100000; i++) {
        uint8_t t[TRAME_MAX];
        size_t n = 14 + (size_t)rand() % 100;
        for (size_t k = 0; k < n; k++) t[k] = (uint8_t)rand();
        memcpy(t, "\2\0\0\0\0\2", 6);
        t[12] = 8; t[13] = i & 1 ? 6 : 0;
        if (!(i & 1)) {                                 /* en-tete IP valable, contenu au hasard */
            uint8_t *ip = t + 14;
            if (n < 34) n = 34;
            ip[0] = 0x45;
            ip[2] = 0; ip[3] = (uint8_t)(n - 14);
            if (i & 2) ip[6] = ip[7] = 0;
            ip[9] = (const uint8_t[]){1, 6, 17, 99}[rand() % 4];
            memcpy(ip + 12, "\12\0\0\1\12\0\0\2", 8);
            ip[10] = ip[11] = 0;
            uint32_t c = 0;
            for (int k = 0; k < 20; k += 2) c += (uint32_t)(ip[k] << 8 | ip[k + 1]);
            while (c >> 16) c = (c & 0xffff) + (c >> 16);
            ip[10] = (uint8_t)(~c >> 8); ip[11] = (uint8_t)~c;
        }
        pile_recevoir(B, t, n, ++horloge);
    }
    avance(40000);
    pongs = 0;
    pile_sur_ping(A, pong, NULL);
    ping_envoyer(A, IP_B, 7, 1, 56);
    avance(3000);
    V(pongs == 1);                                      /* la pile repond toujours */
}

int main(void)
{
    essai_ping_udp();
    essai_echo(0, 0, 0, 1, 1);
    essai_echo(0, 0, 0, 500000, 2);
    essai_echo(20, 0, 0, 500000, 3);
    essai_echo(100, 50, 200, 200000, 4);
    for (unsigned g = 10; g < 40; g++) essai_echo(50, 50, 300, 20000 + g * 997, g);
    essai_fenetre_nulle();
    essai_erreurs();
    essai_bruit();
    pile_detruire(A); pile_detruire(B);
    while (cable) { struct trame *t = cable; cable = t->suite; free(t); }
    printf("essais : %d/%d\n", nombre - fautes, nombre);
    return fautes != 0;
}
