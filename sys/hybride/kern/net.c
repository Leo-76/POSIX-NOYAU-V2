/* Reseau : import/pile (PILE-TCPIP, sans entrees-sorties) entre le pilote e1000, l'horloge et les
 * descripteurs. Saut suivant : import/bsd43/route (prefixe le plus long).
 * Services du noyau, adaptes de PILE-TCPIP app/pile.c : echo TCP et UDP (port 7), HTTP (port 80).
 * Adresses fixes du reseau "user" de QEMU. */
#include "proc.h"
#include "e1000.h"
#include "../import/pile/pile.h"
#include "../import/bsd43/route.h"

#define IP(a, b, c, d) ((uint32_t)(a) << 24 | (b) << 16 | (c) << 8 | (d))
#define MOI        IP(10, 0, 2, 15)
#define PASSERELLE IP(10, 0, 2, 2)
#define DIRECT 0                                /* route sans passerelle */

static struct pile *pile;
static struct nrt *routes;
static int irq = -1;

static uint64_t ms(void) { return tics * (1000 / HZ); }
static void sortie(void *ctx, const uint8_t *t, size_t n) { (void)ctx; e1000_emet(t, n); }
static uint32_t saut(uint32_t dst)
{
    int p = rt_cherche(routes, dst);
    return p < 0 ? 0 : p == DIRECT ? dst : (uint32_t)p;
}

static void echo(struct tcp *c, enum tcp_evenement e, void *ctx)
{
    (void)ctx;
    if (e == TCP_ERREUR) { tcp_fermer(c); return; }
    static uint8_t t[4096];
    for (;;) {
        size_t n = tcp_place(c);
        if (n > sizeof t) n = sizeof t;
        if (!n || !(n = tcp_lire(c, t, n))) break;
        tcp_ecrire(c, t, n);
    }
    if (tcp_etat_de(c) == ATTENTE_FERMETURE && !tcp_disponible(c)) tcp_fermer(c);
}
static void echo_udp(struct pile *p, void *ctx, uint32_t src, uint16_t sport, uint16_t dport, const uint8_t *d, size_t n)
{
    (void)ctx;
    udp_envoyer(p, src, dport, sport, d, n);
}
/* la page servie est le fichier /www/index.html */
static void http(struct tcp *c, enum tcp_evenement e, void *ctx)
{
    (void)ctx;
    static uint8_t t[2048];
    if (e == TCP_ERREUR) { tcp_fermer(c); return; }
    if (e == TCP_DONNEES && tcp_lire(c, t, sizeof t)) {
        static const char ok[] = "HTTP/1.0 200 OK\r\nContent-Type: text/html; charset=utf-8\r\n\r\n";
        static const char non[] = "HTTP/1.0 404 Not Found\r\n\r\n";
        size_t n;
        uint8_t *page = fs_charge("/www/index.html", &n);
        if (page) { tcp_ecrire(c, ok, sizeof ok - 1); tcp_ecrire(c, page, n); free(page); }
        else tcp_ecrire(c, non, sizeof non - 1);
        tcp_fermer(c);
    } else if (e == TCP_FIN) tcp_fermer(c);
}

static int ping_recu;
static void sur_ping(void *ctx, uint32_t src, uint16_t id, uint16_t seq, size_t n)
{
    (void)ctx; (void)src; (void)seq; (void)n;
    if (id == 0x4E45) ping_recu = 1;
}
int net_ping(uint32_t ip, int seq)
{
    ping_recu = 0;
    return pile ? ping_envoyer(pile, ip, 0x4E45, (uint16_t)seq, 56) : -1;
}
long net_ping_reponse(void) { return ping_recu ? 0 : -2; }

/* connexions des programmes */
#define NCX 8
static struct cx { struct tcp *c; int pris, connecte, fin, erreur; struct vnode v; } cx[NCX];

static void sur_cx(struct tcp *c, enum tcp_evenement e, void *ctx)
{
    struct cx *k = ctx;
    (void)c;
    if (e == TCP_CONNECTE) k->connecte = 1;
    if (e == TCP_FIN) k->fin = 1;
    if (e == TCP_ERREUR) k->erreur = 1;
    reveiller(k);
}
static long n_lit(struct vnode *v, long pos, void *p, size_t n)
{
    (void)pos;
    struct cx *k = v->prive;
    size_t r = tcp_lire(k->c, p, n);
    if (r) return (long)r;
    return k->erreur ? -1 : k->fin ? 0 : -2;
}
static long n_ecrit(struct vnode *v, long pos, const void *p, size_t n)
{
    (void)pos;
    struct cx *k = v->prive;
    if (k->erreur) return -1;
    size_t r = tcp_ecrire(k->c, p, n);
    return r ? (long)r : -2;
}
static void n_ferme(struct fichier *f)
{
    struct cx *k = f->v->prive;
    tcp_fermer(k->c);                            /* plus de rappel apres cet appel */
    k->pris = 0;
}
static const struct vops cx_ops = { n_lit, n_ecrit, 0, 0, 0, 0, n_ferme, 0, 0 };

int net_tcp(struct fdt *f, uint32_t ip, int port)
{
    struct cx *k = cx;
    while (k < cx + NCX && k->pris) k++;
    if (!pile || k == cx + NCX || port <= 0 || port > 65535) return -1;
    *k = (struct cx){ .pris = 1, .v = { .ops = &cx_ops } };
    k->v.prive = k;
    k->c = tcp_connecter(pile, ip, (uint16_t)port, sur_cx, k);
    if (!k->c) { k->pris = 0; return -1; }
    int d = fd_ouvre(f, &k->v, F_LECTURE | F_ECRITURE);
    if (d < 0) { tcp_abandonner(k->c); k->pris = 0; }
    return d;
}
int net_tcp_etat(struct fdt *f, int d)
{
    struct cx *k = fd_de(f, d)->v->prive;
    return k->erreur ? -1 : k->connecte ? 1 : -2;
}

int net_irq(void) { return irq; }
void net_interruption(void)
{
    static uint8_t t[2048];
    int n;
    e1000_acquitte();
    while ((n = e1000_recoit(t, sizeof t)) > 0) pile_recevoir(pile, t, (size_t)n, ms());
}
void net_horloge(void)
{
    if (!pile) return;
    pile_horloge(pile, ms());
}
void net_init(void)
{
    uint8_t mac[6];
    int l = e1000_init(mac);
    if (l < 0 || l > 15) { kprintf("reseau : pas de carte e1000\n"); return; }
    routes = rt_cree();
    rt_ajoute(routes, IP(10, 0, 2, 0), 24, DIRECT);
    rt_ajoute(routes, 0, 0, (int)PASSERELLE);
    pile = pile_creer(mac, MOI, 0xffffff00, PASSERELLE, sortie, NULL);
    if (!pile) panique("pile reseau");
    pile_sur_route(pile, saut);
    pile_sur_ping(pile, sur_ping, NULL);
    tcp_ecouter(pile, 7, echo, NULL);
    udp_ecouter(pile, 7, echo_udp, NULL);
    tcp_ecouter(pile, 80, http, NULL);
    irq = l;
    trap_irq_active(irq);
    kprintf("reseau : e1000 %x:%x:%x:%x:%x:%x, 10.0.2.15, IRQ %d\n", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5], irq);
}
