/* TCP (RFC 9293), retransmission (RFC 6298), congestion (RFC 5681 et NewReno, RFC 6582). */
#include "interne.h"

#define F_FIN 1
#define F_SYN 2
#define F_RST 4
#define F_PSH 8
#define F_ACK 16

#define RTO_INITIAL 1000
#define RTO_MIN 200             /* la RFC 6298 conseille 1 s ; 200 ms comme Linux */
#define RTO_MAX 60000
#define ESSAIS_MAX 12
#define DOUBLE_MSL 60000

/* comparaisons de numeros de sequence, modulo 2^32 */
#define AVANT(a, b) ((int32_t)((uint32_t)(a) - (uint32_t)(b)) < 0)
#define APRES(a, b) AVANT(b, a)

static uint32_t mini(uint32_t a, uint32_t b) { return a < b ? a : b; }
static uint32_t maxi(uint32_t a, uint32_t b) { return a > b ? a : b; }

/* ---------- emission ---------- */

static void segment(struct pile *p, uint32_t dst, uint16_t sport, uint16_t dport, uint32_t seq,
                    uint32_t ack, unsigned drapeaux, unsigned fenetre, const uint8_t *d, size_t n)
{
    uint8_t m[24 + TCP_MSS];
    size_t h = drapeaux & F_SYN ? 24 : 20;
    pose16(m, sport); pose16(m + 2, dport);
    pose32(m + 4, seq); pose32(m + 8, drapeaux & F_ACK ? ack : 0);
    m[12] = (uint8_t)(h / 4 << 4); m[13] = (uint8_t)drapeaux;
    pose16(m + 14, fenetre); pose16(m + 16, 0); pose16(m + 18, 0);
    if (drapeaux & F_SYN) { m[20] = 2; m[21] = 4; pose16(m + 22, TCP_MSS); }
    if (n) memcpy(m + h, d, n);
    pose16(m + 16, somme_transport(p->ip, dst, P_TCP, m, h + n));
    ip_envoyer(p, dst, P_TCP, m, h + n);
}

static unsigned fenetre_recue(const struct tcp *c) { return (unsigned)(TCP_TAMPON - c->rec_n); }

static void emet(struct tcp *c, uint32_t seq, unsigned drapeaux, size_t n)
{
    uint8_t d[TCP_MSS];
    size_t i = (c->env_debut + (seq - c->base)) % TCP_TAMPON;
    for (size_t k = 0; k < n; k++) d[k] = c->env[(i + k) % TCP_TAMPON];
    segment(c->p, c->dst, c->sport, c->dport, seq, c->rcv, drapeaux, fenetre_recue(c), d, n);
}

static void acquitte(struct tcp *c) { emet(c, c->nxt, F_ACK, 0); }

static void arme(struct tcp *c) { c->echeance = c->p->maintenant + c->rto; }

/* avance nxt apres un envoi de `long_seq` numeros ; chronometre un segment neuf (Karn) */
static void avance(struct tcp *c, uint32_t long_seq)
{
    int neuf = c->nxt == c->max;
    c->nxt += long_seq;
    if (APRES(c->nxt, c->max)) c->max = c->nxt;
    if (neuf && !c->rtt_debut) { c->rtt_seq = c->nxt; c->rtt_debut = c->p->maintenant + 1; }
    if (!c->echeance) arme(c);
}

static int fin_possible(const struct tcp *c)
{
    return c->fin_demande && (c->etat == FIN_ATTENTE_1 || c->etat == DERNIER_ACK || c->etat == FERMETURE_SIMULTANEE);
}

/* emet tout ce que permettent la fenetre du pair et la fenetre de congestion */
static void sortir(struct tcp *c)
{
    if (c->etat == SYN_ENVOYE || c->etat == SYN_RECU) {
        if (c->nxt == c->iss) {
            emet(c, c->iss, c->etat == SYN_ENVOYE ? F_SYN : F_SYN | F_ACK, 0);
            avance(c, 1);
        }
        return;
    }
    if (c->etat == FERMEE || c->etat == ATTENTE_FINALE || c->etat == FIN_ATTENTE_2) return;
    for (;;) {
        uint32_t fin_donnees = c->base + (uint32_t)c->env_n;
        if (APRES(c->nxt, fin_donnees)) break;          /* le FIN est parti */
        uint32_t envol = c->nxt - c->una, fenetre = mini(c->fenetre, c->cwnd);
        uint32_t utile = fenetre > envol ? fenetre - envol : 0;
        uint32_t reste = fin_donnees - c->nxt;
        uint32_t n = mini(mini(reste, c->mss), utile);
        int fin = fin_possible(c) && n == reste;
        if (!n && !fin) break;
        if (!n && reste) break;
        emet(c, c->nxt, F_ACK | (fin ? F_FIN : 0) | (n && n == reste ? F_PSH : 0), n);
        avance(c, n + (uint32_t)fin);
        if (fin) break;
    }
    /* fenetre nulle et rien en vol : il faudra sonder */
    if (!c->fenetre && c->una == c->nxt && c->env_n && !c->persistance) c->persistance = c->p->maintenant + c->rto;
}

/* renvoie le premier segment non acquitte */
static void renvoie(struct tcp *c)
{
    uint32_t fin_donnees = c->base + (uint32_t)c->env_n;
    uint32_t reste = AVANT(c->una, fin_donnees) ? fin_donnees - c->una : 0;
    uint32_t n = mini(reste, c->mss);
    int fin = fin_possible(c) && n == reste && APRES(c->max, fin_donnees);
    emet(c, c->una, F_ACK | (fin ? F_FIN : 0), n);
    c->rtt_debut = 0;
}

/* ---------- vie d'une connexion ---------- */

static struct tcp *alloue(struct pile *p)
{
    for (int i = 0; i < TCP_CONNEXIONS; i++) {
        struct tcp *c = p->tcp[i];
        if (c && c->utilise && !(c->libere && c->etat == FERMEE)) continue;
        if (!c && !(c = p->tcp[i] = malloc(sizeof *c))) return NULL;
        memset(c, 0, sizeof *c);
        c->p = p;
        c->utilise = 1;
        c->mss = 536;
        c->rto = RTO_INITIAL;
        p->iss += 64021;
        c->iss = p->iss + (uint32_t)(p->maintenant * 250);
        c->una = c->nxt = c->max = c->recover = c->iss;
        c->base = c->iss + 1;
        c->seuil = 0x7fffffff;
        return c;
    }
    return NULL;
}

static void ferme_net(struct tcp *c, int erreur)
{
    c->etat = FERMEE;
    c->echeance = c->persistance = c->fin_attente = 0;
    if (erreur && !c->libere && c->f) c->f(c, TCP_ERREUR, c->ctx);
}

static void attente_finale(struct tcp *c)
{
    c->etat = ATTENTE_FINALE;
    c->echeance = c->persistance = 0;
    c->fin_attente = c->p->maintenant + DOUBLE_MSL;
}

int tcp_ecouter(struct pile *p, uint16_t port, tcp_f f, void *ctx)
{
    for (int i = 0; i < PORTS; i++)
        if (!p->ecoute[i].f) {
            p->ecoute[i].port = port; p->ecoute[i].f = f; p->ecoute[i].ctx = ctx;
            return 0;
        }
    return -1;
}

struct tcp *tcp_connecter(struct pile *p, uint32_t dst, uint16_t port, tcp_f f, void *ctx)
{
    struct tcp *c = alloue(p);
    if (!c) return NULL;
    c->dst = dst; c->dport = port; c->sport = p->port_suivant++;
    if (!p->port_suivant) p->port_suivant = 49152;
    c->f = f; c->ctx = ctx;
    c->etat = SYN_ENVOYE;
    sortir(c);
    return c;
}

size_t tcp_place(const struct tcp *c)
{
    if (c->fin_demande || !(c->etat == SYN_ENVOYE || c->etat == SYN_RECU || c->etat == ETABLIE || c->etat == ATTENTE_FERMETURE))
        return 0;
    return TCP_TAMPON - c->env_n;
}

size_t tcp_disponible(const struct tcp *c) { return c->rec_n; }
enum tcp_etat tcp_etat_de(const struct tcp *c) { return c->etat; }

size_t tcp_ecrire(struct tcp *c, const void *d, size_t n)
{
    size_t place = tcp_place(c);
    if (n > place) n = place;
    const uint8_t *o = d;
    for (size_t i = 0; i < n; i++) c->env[(c->env_debut + c->env_n + i) % TCP_TAMPON] = o[i];
    c->env_n += n;
    if (n && (c->etat == ETABLIE || c->etat == ATTENTE_FERMETURE)) sortir(c);
    return n;
}

size_t tcp_lire(struct tcp *c, void *d, size_t n)
{
    if (n > c->rec_n) n = c->rec_n;
    uint8_t *o = d;
    unsigned avant = fenetre_recue(c);
    for (size_t i = 0; i < n; i++) o[i] = c->rec[(c->rec_debut + i) % TCP_TAMPON];
    c->rec_debut = (c->rec_debut + n) % TCP_TAMPON;
    c->rec_n -= n;
    /* annonce la reouverture d'une fenetre devenue petite */
    if (avant < c->mss && fenetre_recue(c) >= c->mss &&
        (c->etat == ETABLIE || c->etat == FIN_ATTENTE_1 || c->etat == FIN_ATTENTE_2)) acquitte(c);
    return n;
}

void tcp_fermer(struct tcp *c)
{
    c->libere = 1;
    if (c->etat == SYN_ENVOYE) { ferme_net(c, 0); return; }
    if (c->etat == ETABLIE || c->etat == SYN_RECU) c->etat = FIN_ATTENTE_1;
    else if (c->etat == ATTENTE_FERMETURE) c->etat = DERNIER_ACK;
    else return;
    c->fin_demande = 1;
    sortir(c);
}

void tcp_abandonner(struct tcp *c)
{
    c->libere = 1;
    if (c->etat != FERMEE && c->etat != SYN_ENVOYE && c->etat != ATTENTE_FINALE) emet(c, c->nxt, F_RST | F_ACK, 0);
    ferme_net(c, 0);
}

/* ---------- reception ---------- */

static void lit_options(struct tcp *c, const uint8_t *d, size_t h)
{
    for (size_t i = 20; i < h && d[i]; ) {
        if (d[i] == 1) { i++; continue; }
        if (i + 1 >= h || d[i + 1] < 2 || i + d[i + 1] > h) return;
        if (d[i] == 2 && d[i + 1] == 4 && lit16(d + i + 2)) c->mss = (uint16_t)mini(lit16(d + i + 2), TCP_MSS);
        i += d[i + 1];
    }
}

/* reponse a un segment qui ne correspond a aucune connexion */
static void refuse(struct pile *p, uint32_t src, const uint8_t *d, size_t longueur)
{
    unsigned f = d[13];
    if (f & F_RST) return;
    uint32_t seq = lit32(d + 4), ack = lit32(d + 8);
    if (f & F_ACK) segment(p, src, lit16(d + 2), lit16(d), ack, 0, F_RST, 0, NULL, 0);
    else segment(p, src, lit16(d + 2), lit16(d), 0, seq + (uint32_t)longueur + !!(f & F_SYN) + !!(f & F_FIN),
                 F_RST | F_ACK, 0, NULL, 0);
}

static void demarre_congestion(struct tcp *c)
{
    c->cwnd = mini(4u * c->mss, maxi(2u * c->mss, 4380));       /* RFC 5681, fenetre initiale */
}

static void mesure_rtt(struct tcp *c, uint32_t r)
{
    if (!r) r = 1;
    if (!c->srtt) { c->srtt = r; c->rttvar = r / 2; }
    else {
        uint32_t e = c->srtt > r ? c->srtt - r : r - c->srtt;
        c->rttvar = (3 * c->rttvar + e) / 4;
        c->srtt = (7 * c->srtt + r) / 8;
    }
    c->rto = mini(maxi(c->srtt + maxi(10, 4 * c->rttvar), RTO_MIN), RTO_MAX);
}

/* rend 0 si le segment doit etre abandonne ; *place passe a 1 si de la place s'est liberee */
static int traite_ack(struct tcp *c, uint32_t seq, uint32_t ack, unsigned fenetre, size_t n, int *place)
{
    if (APRES(ack, c->max)) { acquitte(c); return 0; }
    if (AVANT(ack, c->una)) return 1;                           /* vieil acquittement */

    if (ack == c->una) {
        if (!n && fenetre == c->fenetre && c->max != c->una && c->fenetre) {
            c->doublons++;
            if (c->rapide) c->cwnd += c->mss;
            else if (c->doublons == 3 && !AVANT(c->una, c->recover)) {
                c->seuil = maxi((c->max - c->una) / 2, 2u * c->mss);
                c->recover = c->max;
                c->rapide = 1;
                c->p->stats.retransmissions_rapides++;
                renvoie(c);
                c->cwnd = c->seuil + 3u * c->mss;
                arme(c);
            }
        }
    } else {
        uint32_t acq = ack - c->una;
        c->una = ack;
        if (AVANT(c->nxt, c->una)) c->nxt = c->una;
        if (APRES(ack, c->base)) {
            size_t o = mini(ack - c->base, (uint32_t)c->env_n);
            c->env_debut = (c->env_debut + o) % TCP_TAMPON;
            c->env_n -= o;
            c->base += (uint32_t)o;
            if (o) *place = 1;
        }
        c->essais = 0;
        if (c->rtt_debut && !AVANT(ack, c->rtt_seq)) {
            mesure_rtt(c, (uint32_t)(c->p->maintenant + 1 - c->rtt_debut));
            c->rtt_debut = 0;
        }
        if (c->rapide) {
            if (!AVANT(ack, c->recover)) {                      /* tout est repare */
                c->rapide = 0;
                c->cwnd = mini(c->seuil, maxi(c->max - c->una, c->mss) + c->mss);
            } else {                                            /* acquittement partiel */
                renvoie(c);
                c->cwnd = (c->cwnd > acq ? c->cwnd - acq : 0) + c->mss;
            }
        } else if (c->cwnd < c->seuil) c->cwnd += mini(acq, c->mss);    /* depart lent */
        else c->cwnd += maxi(1, (uint32_t)c->mss * c->mss / c->cwnd);   /* evitement */
        c->cwnd = mini(c->cwnd, 1u << 20);
        c->doublons = 0;
        c->echeance = 0;
        if (c->una != c->max) arme(c);
    }
    if (AVANT(c->wl1, seq) || (c->wl1 == seq && !AVANT(ack, c->wl2))) {
        c->fenetre = fenetre; c->wl1 = seq; c->wl2 = ack;
        if (fenetre) c->persistance = 0;
    }
    return 1;
}

/* range des octets, en ordre ou en avance ; rend le nombre d'octets devenus lisibles */
static size_t range(struct tcp *c, uint32_t seq, const uint8_t *d, size_t n)
{
    size_t fenetre = fenetre_recue(c);
    if (AVANT(seq, c->rcv)) {
        uint32_t deja = c->rcv - seq;
        if (deja >= n) return 0;
        d += deja; n -= deja; seq = c->rcv;
    }
    size_t dec = seq - c->rcv;
    if (dec >= fenetre) return 0;
    if (n > fenetre - dec) n = fenetre - dec;

    struct intervalle nouv = { seq, seq + (uint32_t)n };
    int i = 0;
    while (i < c->ntrous) {                             /* fusionne les intervalles qui se touchent */
        struct intervalle t = c->trous[i];
        if (APRES(t.debut, nouv.fin) || AVANT(t.fin, nouv.debut)) { i++; continue; }
        if (AVANT(t.debut, nouv.debut)) nouv.debut = t.debut;
        if (APRES(t.fin, nouv.fin)) nouv.fin = t.fin;
        c->trous[i] = c->trous[--c->ntrous];
    }
    if (nouv.debut != c->rcv && c->ntrous == TROUS) return 0;   /* trop de trous : sera renvoye */
    for (size_t k = 0; k < n; k++) c->rec[(c->rec_debut + c->rec_n + dec + k) % TCP_TAMPON] = d[k];
    if (nouv.debut != c->rcv) { c->trous[c->ntrous++] = nouv; return 0; }
    size_t lu = nouv.fin - c->rcv;
    c->rcv = nouv.fin;
    c->rec_n += lu;
    return lu;
}

void tcp_recevoir(struct pile *p, uint32_t src, const uint8_t *d, size_t n)
{
    if (n < 20) return;
    size_t h = (size_t)(d[12] >> 4) * 4;
    if (h < 20 || h > n) return;
    uint16_t sport = lit16(d), dport = lit16(d + 2);
    uint32_t seq = lit32(d + 4), ack = lit32(d + 8);
    unsigned f = d[13], fenetre = lit16(d + 14);
    const uint8_t *donnees = d + h;
    size_t longueur = n - h;

    struct tcp *c = NULL;
    for (int i = 0; i < TCP_CONNEXIONS; i++) {
        struct tcp *x = p->tcp[i];
        if (x && x->utilise && x->etat != FERMEE && x->dst == src && x->dport == sport && x->sport == dport) { c = x; break; }
    }

    if (!c) {                                           /* LISTEN, ou rien */
        for (int i = 0; i < PORTS; i++) {
            if (!p->ecoute[i].f || p->ecoute[i].port != dport) continue;
            if ((f & (F_SYN | F_ACK | F_RST)) != F_SYN || !(c = alloue(p))) break;
            c->dst = src; c->dport = sport; c->sport = dport;
            c->f = p->ecoute[i].f; c->ctx = p->ecoute[i].ctx;
            c->irs = seq; c->rcv = seq + 1; c->wl1 = seq; c->fenetre = fenetre;
            lit_options(c, d, h);
            c->etat = SYN_RECU;
            sortir(c);
            return;
        }
        refuse(p, src, d, longueur);
        return;
    }

    if (c->etat == SYN_ENVOYE) {
        int acq = f & F_ACK;
        if (acq && (!APRES(ack, c->iss) || APRES(ack, c->max))) { refuse(p, src, d, longueur); return; }
        if (f & F_RST) { if (acq) ferme_net(c, 1); return; }
        if (!(f & F_SYN)) return;
        c->irs = seq; c->rcv = seq + 1;
        lit_options(c, d, h);
        c->fenetre = fenetre; c->wl1 = seq; c->wl2 = ack;
        if (acq) {
            c->una = ack; c->echeance = 0; c->essais = 0;
            if (c->rtt_debut) { mesure_rtt(c, (uint32_t)(p->maintenant + 1 - c->rtt_debut)); c->rtt_debut = 0; }
            demarre_congestion(c);
            c->etat = ETABLIE;
            acquitte(c);
            c->f(c, TCP_CONNECTE, c->ctx);
            if (c->etat == ETABLIE || c->etat == FIN_ATTENTE_1) sortir(c);
        } else {                                        /* ouverture simultanee */
            c->etat = SYN_RECU;
            c->nxt = c->iss;
            sortir(c);
        }
        return;
    }

    /* le segment touche-t-il la fenetre de reception ? */
    uint32_t taille = (uint32_t)longueur + !!(f & F_SYN) + !!(f & F_FIN), w = fenetre_recue(c);
    int acceptable = !taille ? (w ? !AVANT(seq, c->rcv) && AVANT(seq, c->rcv + w) : seq == c->rcv)
                             : w && AVANT(seq, c->rcv + w) && APRES(seq + taille, c->rcv);
    if (c->etat == SYN_RECU && (f & F_SYN) && seq == c->irs) { c->nxt = c->iss; sortir(c); return; }
    if (!acceptable) {
        if (!(f & F_RST)) {
            if (c->etat == ATTENTE_FINALE && (f & F_FIN)) c->fin_attente = p->maintenant + DOUBLE_MSL;
            acquitte(c);
        }
        return;
    }
    if (f & F_RST) {                                    /* RFC 5961 : numero exact exige */
        if (seq == c->rcv) ferme_net(c, 1); else acquitte(c);
        return;
    }
    if (f & F_SYN) { acquitte(c); return; }
    if (!(f & F_ACK)) return;

    int connecte = 0, place = 0;
    if (c->etat == SYN_RECU) {
        if (!APRES(ack, c->una) || APRES(ack, c->max)) { refuse(p, src, d, longueur); return; }
        c->etat = ETABLIE;
        c->fenetre = fenetre; c->wl1 = seq; c->wl2 = ack;
        demarre_congestion(c);
        connecte = 1;
    }
    if (!traite_ack(c, seq, ack, fenetre, longueur, &place)) return;

    int fin_acquittee = c->fin_demande && c->una == c->base + (uint32_t)c->env_n + 1;
    if (fin_acquittee) {
        if (c->etat == FIN_ATTENTE_1) { c->etat = FIN_ATTENTE_2; c->fin_attente = p->maintenant + DOUBLE_MSL; }
        else if (c->etat == FERMETURE_SIMULTANEE) attente_finale(c);
        else if (c->etat == DERNIER_ACK) { ferme_net(c, 0); return; }
    }

    size_t lisible = 0;
    int fin_recue = 0, repondre = longueur || (f & F_FIN);
    if (c->etat == ETABLIE || c->etat == FIN_ATTENTE_1 || c->etat == FIN_ATTENTE_2) {
        if (longueur) {
            lisible = range(c, seq, donnees, longueur);
            if (c->libere) { c->rec_n = 0; c->rec_debut = 0; lisible = 0; }     /* plus personne pour lire */
        }
        if (f & F_FIN) { c->fin_vue = 1; c->fin_seq = seq + (uint32_t)longueur; }
        if (c->fin_vue && c->rcv == c->fin_seq) {
            c->rcv++;
            fin_recue = 1;
            repondre = 1;
            if (c->etat == ETABLIE) c->etat = ATTENTE_FERMETURE;
            else if (c->etat == FIN_ATTENTE_1) c->etat = FERMETURE_SIMULTANEE;
            else attente_finale(c);
        }
        if (c->etat == FIN_ATTENTE_2 && lisible) c->fin_attente = p->maintenant + DOUBLE_MSL;
    }

    uint32_t avant = c->nxt;
    sortir(c);
    if (repondre && c->nxt == avant) acquitte(c);       /* rien n'a porte l'acquittement */

    /* les rappels viennent en dernier : ils peuvent ecrire, lire ou fermer */
    if (connecte && !c->libere) c->f(c, TCP_CONNECTE, c->ctx);
    if (lisible && !c->libere) c->f(c, TCP_DONNEES, c->ctx);
    if (place && !c->libere && tcp_place(c)) c->f(c, TCP_PLACE, c->ctx);
    if (fin_recue && !c->libere) c->f(c, TCP_FIN, c->ctx);
}

/* ---------- minuteries ---------- */

void tcp_horloge(struct pile *p)
{
    for (int i = 0; i < TCP_CONNEXIONS; i++) {
        struct tcp *c = p->tcp[i];
        if (!c || !c->utilise || c->etat == FERMEE) continue;
        uint64_t t = p->maintenant;
        if (c->fin_attente && t >= c->fin_attente &&
            (c->etat == ATTENTE_FINALE || (c->etat == FIN_ATTENTE_2 && c->libere))) { ferme_net(c, 0); continue; }

        if (c->persistance && t >= c->persistance) {    /* sonde de fenetre nulle : un octet */
            c->persistance = 0;
            if (!c->fenetre && c->env_n) {
                emet(c, c->una, F_ACK, 1);
                if (c->nxt == c->una) c->nxt++;
                if (APRES(c->nxt, c->max)) c->max = c->nxt;
                c->rto = mini(c->rto * 2, RTO_MAX);
                c->persistance = t + c->rto;
                c->echeance = 0;
            }
        }

        if (!c->echeance || t < c->echeance) continue;
        if (++c->essais > ESSAIS_MAX) { ferme_net(c, 1); continue; }
        p->stats.retransmissions++;
        c->rto = mini(c->rto * 2, RTO_MAX);
        c->rtt_debut = 0;
        c->echeance = 0;
        if (c->etat != SYN_ENVOYE && c->etat != SYN_RECU) {
            c->seuil = maxi((c->max - c->una) / 2, 2u * c->mss);
            c->cwnd = c->mss;
            c->recover = c->max;
            c->rapide = 0;
            c->doublons = 0;
        }
        c->nxt = c->una;                                /* reprend au premier octet perdu */
        sortir(c);
        if (!c->echeance && c->una != c->max) arme(c);
    }
}
