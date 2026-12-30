/* <netdb.h> against the libc, and the resolver against a local fake DNS server. */
#include "px_inet.h"
#include "px_netdb.h"
#include <arpa/inet.h>
#include <netdb.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

extern const char *px_hosts_path, *px_resolv_path;
extern int px_dns_port;

static long checks, failures;

#define CHECK(cond) do { \
    checks++; \
    if (!(cond) && failures++ < 30) \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
} while (0)

/* Answers A queries: web.test is a CNAME of real.test (10.1.2.3); everything else is missing.
 * The reverse of 10.1.2.3 is real.test. A reply with a wrong identifier comes first. */
static void serve(int fd)
{
    for (;;) {
        unsigned char q[512], r[600];
        struct sockaddr_in from;
        socklen_t len = sizeof from;
        ssize_t n = recvfrom(fd, q, sizeof q, 0, (struct sockaddr *)&from, &len);
        int type, answers = 0;
        size_t at;

        if (n < 17)
            continue;
        type = q[n - 3];
        memcpy(r, q, (size_t)n);
        r[2] = 0x81;
        r[3] = 0x80;
        at = (size_t)n;
#define RECORD(t, data, size) do { \
    unsigned char head[] = {0xc0, 12, 0, t, 0, 1, 0, 0, 0, 60, 0, size}; \
    memcpy(r + at, head, sizeof head); at += sizeof head; memcpy(r + at, data, size); at += size; answers++; } while (0)
        if (memcmp(q + 12, "\3web\4test", 10) == 0 && type == 1) {
            RECORD(5, "\4real\4test", 11);
            size_t owner = at - 11;
            unsigned char head[] = {0xc0, (unsigned char)owner, 0, 1, 0, 1, 0, 0, 0, 60, 0, 4, 10, 1, 2, 3};
            memcpy(r + at, head, sizeof head);
            at += sizeof head;
            answers++;
        } else if (memcmp(q + 12, "\0013\0012\0011\00210\7in-addr\4arpa", 23) == 0) {
            RECORD(12, "\4real\4test", 11);
        } else if (memcmp(q + 12, "\4loop", 5) == 0) {
            /* a name that points to itself must be rejected */
            r[at] = 0xc0;
            r[at + 1] = (unsigned char)at;
            at += 2;
            answers = 1;
        } else if (memcmp(q + 12, "\3web", 4) != 0) {
            r[3] = 0x83;                    /* no such name */
        }
        r[7] = (unsigned char)answers;
        r[0] ^= 0xff;
        sendto(fd, r, at, 0, (struct sockaddr *)&from, len);
        r[0] ^= 0xff;
        sendto(fd, r, at, 0, (struct sockaddr *)&from, len);
    }
}

static void test_resolver(void)
{
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in me = {.sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    socklen_t len = sizeof me;
    char resolv[] = "/tmp/px-resolv-XXXXXX", hosts[] = "/tmp/px-hosts-XXXXXX";
    int r = mkstemp(resolv), h = mkstemp(hosts);
    const char *text = "nameserver 127.0.0.1\n", *table = "192.0.2.7 box.example box # comment\n2001:db8::7 box\n";

    CHECK(fd >= 0 && bind(fd, (struct sockaddr *)&me, sizeof me) == 0 && getsockname(fd, (struct sockaddr *)&me, &len) == 0);
    CHECK(write(r, text, strlen(text)) > 0 && write(h, table, strlen(table)) > 0);
    close(r);
    close(h);
    pid_t pid = fork();
    if (pid == 0) {
        serve(fd);
        _exit(0);
    }
    px_resolv_path = resolv;
    px_hosts_path = hosts;
    px_dns_port = ntohs(me.sin_port);

    struct addrinfo hint = {.ai_family = AF_INET, .ai_socktype = SOCK_STREAM, .ai_flags = AI_CANONNAME}, *ai;
    char name[256], serv[32];

    CHECK(px_getaddrinfo("web.test", "80", &hint, &ai) == 0);
    CHECK(ai != NULL && strcmp(ai->ai_canonname, "real.test") == 0 && ai->ai_next == NULL
          && ((struct sockaddr_in *)ai->ai_addr)->sin_addr.s_addr == inet_addr("10.1.2.3")
          && ((struct sockaddr_in *)ai->ai_addr)->sin_port == htons(80));
    CHECK(px_getnameinfo(ai->ai_addr, ai->ai_addrlen, name, sizeof name, serv, sizeof serv, NI_NUMERICSERV) == 0
          && strcmp(name, "real.test") == 0 && strcmp(serv, "80") == 0);
    px_freeaddrinfo(ai);
    CHECK(px_getaddrinfo("absent.test", NULL, &hint, &ai) == EAI_NONAME);
    CHECK(px_getaddrinfo("loop.test", NULL, &hint, &ai) == EAI_NONAME);
    CHECK(px_getaddrinfo("box", NULL, &hint, &ai) == 0 && strcmp(ai->ai_canonname, "box.example") == 0
          && ((struct sockaddr_in *)ai->ai_addr)->sin_addr.s_addr == inet_addr("192.0.2.7"));
    px_freeaddrinfo(ai);
    hint.ai_family = AF_INET6;
    CHECK(px_getaddrinfo("box", NULL, &hint, &ai) == 0 && ai->ai_family == AF_INET6);
    px_freeaddrinfo(ai);

    int count = 0;
    px_sethostent(1);
    for (struct hostent *e; (e = px_gethostent()) != NULL; count++)
        CHECK(count != 0 || (strcmp(e->h_name, "box.example") == 0 && strcmp(e->h_aliases[0], "box") == 0
                             && e->h_aliases[1] == NULL && e->h_length == 4));
    CHECK(count == 2);
    px_endhostent();

    kill(pid, SIGTERM);
    waitpid(pid, NULL, 0);
    close(fd);
    unlink(resolv);
    unlink(hosts);
    px_hosts_path = "/etc/hosts";
}

static void test_addrinfo(void)
{
    static const struct { const char *node, *service; int family, type, flags; } cases[] = {
        {"127.0.0.1", "80", AF_UNSPEC, 0, 0}, {"::1", "http", AF_UNSPEC, SOCK_STREAM, 0},
        {NULL, "53", AF_INET, SOCK_DGRAM, AI_PASSIVE}, {NULL, "22", AF_INET, SOCK_STREAM, 0},
        {"10.0.0.1", NULL, AF_INET, SOCK_STREAM, AI_NUMERICHOST}, {"192.168.1.1", NULL, AF_INET6, SOCK_STREAM, AI_V4MAPPED},
        {"name", NULL, AF_INET, 0, AI_NUMERICHOST}, {"1.2.3.4", "nosuchservice", AF_INET, 0, 0},
        {"1.2.3.4", "http", AF_INET, 0, AI_NUMERICSERV}, {NULL, NULL, AF_UNSPEC, 0, 0},
        {"1.2.3.4", NULL, AF_INET6, SOCK_STREAM, 0}, {"1.2.3.4", "1", 12345, 0, 0}};

    for (size_t i = 0; i < sizeof cases / sizeof *cases; i++) {
        struct addrinfo hint = {.ai_family = cases[i].family, .ai_socktype = cases[i].type, .ai_flags = cases[i].flags};
        struct addrinfo *a = NULL, *b = NULL, *x, *y;
        int ea = px_getaddrinfo(cases[i].node, cases[i].service, &hint, &a);
        int eb = getaddrinfo(cases[i].node, cases[i].service, &hint, &b);

        checks++;
        if ((ea == 0) != (eb == 0)) {
            failures++;
            printf("FAIL getaddrinfo case %zu: %d / %d\n", i, ea, eb);
        } else if (ea == 0) {
            for (x = a, y = b; x != NULL && y != NULL; x = x->ai_next, y = y->ai_next)
                CHECK(x->ai_family == y->ai_family && x->ai_socktype == y->ai_socktype && x->ai_protocol == y->ai_protocol
                      && x->ai_addrlen == y->ai_addrlen && memcmp(x->ai_addr, y->ai_addr, x->ai_addrlen) == 0);
            CHECK(x == NULL);
        }
        px_freeaddrinfo(a);
        if (eb == 0)
            freeaddrinfo(b);
    }
    CHECK(strlen(px_gai_strerror(EAI_NONAME)) > 0);
    struct addrinfo *none;          /* glibc truncates this port instead */
    CHECK(px_getaddrinfo("127.1", "70000", NULL, &none) == EAI_SERVICE);

    struct sockaddr_in6 s = {.sin6_family = AF_INET6, .sin6_port = htons(443), .sin6_addr = px_in6addr_loopback};
    char h1[256], h2[256], p1[64], p2[64];
    for (int flags = 0; flags <= NI_NUMERICHOST + NI_NUMERICSERV; flags += NI_NUMERICHOST) {
        int f = flags & (NI_NUMERICHOST | NI_NUMERICSERV);
        CHECK(px_getnameinfo((void *)&s, sizeof s, h1, sizeof h1, p1, sizeof p1, f) == 0
              && getnameinfo((void *)&s, sizeof s, h2, sizeof h2, p2, sizeof p2, f) == 0
              && strcmp(h1, h2) == 0 && strcmp(p1, p2) == 0);
    }
    CHECK(px_getnameinfo((void *)&s, sizeof s, h1, 2, NULL, 0, NI_NUMERICHOST) == EAI_OVERFLOW);
}

static void test_databases(void)
{
    static const char *const services[] = {"http", "ssh", "domain", "smtp", "nothing-here"};
    static const char *const protocols[] = {"ip", "tcp", "udp", "TCP", "nothing"};

    for (size_t i = 0; i < 5; i++) {
        struct servent *a = px_getservbyname(services[i], "tcp");
        int port = a != NULL ? a->s_port : -1;
        struct servent *b = getservbyname(services[i], "tcp");
        CHECK(port == (b != NULL ? b->s_port : -1));
        if (b != NULL) {
            a = px_getservbyport(port, "tcp");
            CHECK(a != NULL && strcmp(a->s_name, getservbyport(port, "tcp")->s_name) == 0);
        }
        struct protoent *p = px_getprotobyname(protocols[i]);
        int n = p != NULL ? p->p_proto : -1;
        struct protoent *q = getprotobyname(protocols[i]);
        CHECK(n == (q != NULL ? q->p_proto : -1) || strcmp(protocols[i], "TCP") == 0);
    }
    for (int n = 0; n < 20; n++) {
        struct protoent *p = px_getprotobynumber(n), *q = getprotobynumber(n);
        CHECK((p == NULL) == (q == NULL) && (p == NULL || strcmp(p->p_name, q->p_name) == 0));
    }
    int mine = 0, theirs = 0;
    px_setservent(1);
    while (px_getservent() != NULL)
        mine++;
    px_endservent();
    setservent(1);
    while (getservent() != NULL)
        theirs++;
    endservent();
    CHECK(mine == theirs);
    px_setnetent(1);
    struct netent *e = px_getnetent();
    if (e != NULL) {
        char name[256];
        uint32_t net = e->n_net;
        snprintf(name, sizeof name, "%s", e->n_name);
        CHECK(px_getnetbyname(name) != NULL && px_getnetbyaddr(net, AF_INET) != NULL);
    }
    px_endnetent();

    static const char *const texts[] = {"1.2.3.4", "0x7f.1", "010.0.0.1", "1.2.3", "4294967295", "255.255.255.255",
        "256.1.1.1", "1.2.3.4.5", "1.2.", "", "abc", "1.16777215", "1.16777216", " 1.2.3.4"};
    for (size_t i = 0; i < sizeof texts / sizeof *texts; i++) {
        struct in_addr v;
        CHECK(px_inet_addr(texts[i]) == inet_addr(texts[i]));
        v.s_addr = (in_addr_t)(rand() * 3u);
        CHECK(strcmp(px_inet_ntoa(v), inet_ntoa(v)) == 0);
    }
}

int main(void)
{
    test_addrinfo();
    test_databases();
    test_resolver();
    printf("%ld checks, %ld failures\n", checks, failures);
    return failures != 0;
}
