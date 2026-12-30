#define _DEFAULT_SOURCE
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <net/if.h>
#include <netdb.h>
#include <netinet/in.h>
#include "p17.h"
P(getaddrinfo) P(freeaddrinfo) P(getnameinfo) P(gai_strerror) P(getservbyname) P(getservbyport) P(getservent) P(setservent) P(endservent)
P(getprotobyname) P(getprotobynumber) P(getprotoent) P(endprotoent) P(gethostent) P(sethostent) P(endhostent)
P(getnetent) P(getnetbyname) P(getnetbyaddr) P(endnetent) P(if_nametoindex) P(if_indextoname)
extern struct if_nameindex *p17_if_nameindex(void);
extern void p17_if_freenameindex(struct if_nameindex *);

static void describe(int rc, struct addrinfo *a, char *out, size_t n) {
    size_t o = (size_t)snprintf(out, n, "%d:", rc);
    if (rc) return;
    for (; a && o < n; a = a->ai_next) {
        char h[128] = "?";
        const void *ip = a->ai_family == AF_INET ? (void *)&((struct sockaddr_in *)a->ai_addr)->sin_addr : (void *)&((struct sockaddr_in6 *)a->ai_addr)->sin6_addr;
        inet_ntop(a->ai_family, ip, h, sizeof h);
        o += (size_t)snprintf(out + o, n - o, " %d/%d/%d/%s/%u", a->ai_family, a->ai_socktype, a->ai_protocol, h, ntohs(((struct sockaddr_in *)a->ai_addr)->sin_port));
    }
}
static void gai(const char *node, const char *service, int family, int type, int flags) {
    struct addrinfo hints = {0}, *a = NULL, *b = NULL;
    hints.ai_family = family; hints.ai_socktype = type; hints.ai_flags = flags;
    char x[2000], y[2000];
    int r1 = getaddrinfo(node, service, &hints, &a), r2 = p17_getaddrinfo(node, service, &hints, &b);
    describe(r1, a, x, sizeof x); describe(r2, b, y, sizeof y);
    CHECK(!strcmp(x, y), "getaddrinfo(%s,%s,%d,%d,%x): [%s] / [%s]", node ? node : "-", service ? service : "-", family, type, flags, x, y);
    if (!r1) freeaddrinfo(a);
    if (!r2) p17_freeaddrinfo(b);
}

int main(void) {
    for (int t = 0; t <= 2; t++) {
        gai("127.0.0.1", "80", AF_UNSPEC, t, 0); gai("::1", "http", AF_UNSPEC, t, 0); gai(NULL, "8080", AF_INET, t, AI_PASSIVE);
        gai(NULL, "8080", AF_INET, t, 0); gai(NULL, "53", AF_INET6, t, AI_PASSIVE); gai("10.1.2.3", NULL, AF_UNSPEC, t, AI_NUMERICHOST);
        gai("fe80::1%lo", "22", AF_INET6, t, 0); gai("127.1", "smtp", AF_INET, t, 0);
    }
    gai("localhost", "80", AF_INET, SOCK_STREAM, 0); gai("not-numeric", "80", AF_INET, SOCK_STREAM, AI_NUMERICHOST);
    gai("127.0.0.1", "no-such-service", AF_INET, SOCK_STREAM, 0);
    { struct addrinfo hn = {0}, *r; hn.ai_family = AF_INET; CHECK(p17_getaddrinfo("::1", "80", &hn, &r) == EAI_FAMILY, "IPv6 literal asked as IPv4"); }
    const char *ips[] = {"127.0.0.1", "10.255.255.254"};
    for (int i = 0; i < 2; i++) {
        struct sockaddr_in s = {0};
        s.sin_family = AF_INET; s.sin_port = htons(22); inet_pton(AF_INET, ips[i], &s.sin_addr);
        int flags[] = {0, NI_NUMERICHOST, NI_NUMERICSERV, NI_NUMERICHOST | NI_NUMERICSERV, NI_DGRAM | NI_NUMERICHOST};
        for (int f = i; f < 5; f++) {
            char h1[256] = "", h2[256] = "", p1[64] = "", p2[64] = "";
            if (i && !(flags[f] & NI_NUMERICHOST)) continue;        /* would depend on the DNS */
            int r1 = getnameinfo((void *)&s, sizeof s, h1, sizeof h1, p1, sizeof p1, flags[f]);
            int r2 = p17_getnameinfo((void *)&s, sizeof s, h2, sizeof h2, p2, sizeof p2, flags[f]);
            CHECK(r1 == r2 && !strcmp(h1, h2) && !strcmp(p1, p2), "getnameinfo %s %x: %d %s %s / %d %s %s", ips[i], flags[f], r1, h1, p1, r2, h2, p2);
        }
    }
    const char *names[] = {"http", "smtp", "ssh", "domain", "www", "nothing", "ftp", "syslog"};
    const char *protos[] = {NULL, "tcp", "udp"};
    for (int i = 0; i < 8; i++)
        for (int p = 0; p < 3; p++) {
            struct servent *a = getservbyname(names[i], protos[p]);
            int port = a ? a->s_port : -1;
            char n[64] = ""; if (a) snprintf(n, sizeof n, "%s/%s", a->s_name, a->s_proto);
            struct servent *b = p17_getservbyname(names[i], protos[p]);
            char m[64] = ""; if (b) snprintf(m, sizeof m, "%s/%s", b->s_name, b->s_proto);
            CHECK(!strcmp(n, m) && port == (b ? b->s_port : -1), "getservbyname %s: %s / %s", names[i], n, m);
        }
    for (int port = 0; port < 1024; port += 1) {
        struct servent *a = getservbyport(htons(port), "tcp");
        char n[64] = ""; if (a) snprintf(n, sizeof n, "%s", a->s_name);
        struct servent *b = p17_getservbyport(htons(port), "tcp");
        CHECK(!strcmp(n, b ? b->s_name : ""), "getservbyport %d: %s / %s", port, n, b ? b->s_name : "");
    }
    for (int i = 0; i < 145; i++) {
        struct protoent *a = getprotobynumber(i);
        char n[64] = ""; if (a) snprintf(n, sizeof n, "%s", a->p_name);
        struct protoent *b = p17_getprotobynumber(i);
        CHECK(!strcmp(n, b ? b->p_name : ""), "getprotobynumber %d", i);
        if (a) { b = p17_getprotobyname(n); CHECK(b && b->p_proto == i, "getprotobyname %s", n); }
    }
    p17_sethostent(1);
    struct hostent *h = p17_gethostent();
    CHECK(h && h->h_length >= 4, "gethostent");
    p17_endhostent();
    struct netent *ne = p17_getnetbyname("link-local");
    if (ne) CHECK(ne->n_net == 0xa9fe0000 && p17_getnetbyaddr(ne->n_net, AF_INET), "networks");
    for (unsigned i = 1; i < 12; i++) {
        char a[IF_NAMESIZE] = "", b[IF_NAMESIZE] = "";
        char *x = if_indextoname(i, a), *y = p17_if_indextoname(i, b);
        CHECK(!x == !y && !strcmp(a, b), "if_indextoname %u", i);
        if (x) CHECK(p17_if_nametoindex(a) == i, "if_nametoindex %s", a);
    }
    struct if_nameindex *l = if_nameindex(), *m = p17_if_nameindex();
    int k = 0;
    for (; l[k].if_index && m[k].if_index; k++) CHECK(l[k].if_index == m[k].if_index && !strcmp(l[k].if_name, m[k].if_name), "if_nameindex %d %s %s", k, l[k].if_name, m[k].if_name);
    CHECK(!l[k].if_index && !m[k].if_index, "if_nameindex length");
    if_freenameindex(l); p17_if_freenameindex(m);
    DONE();
}
